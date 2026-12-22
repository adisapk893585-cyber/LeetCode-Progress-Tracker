#include "Library.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <tuple>

#include "Date.h"

namespace {

const std::string kHeader = "#leetcode-planner 2 goal=";

void checkText(const std::string& text, const std::string& what) {
    if (text.find_first_not_of(' ') == std::string::npos) throw std::runtime_error("The " + what + " is empty.");
    if (text.find_first_of("|\r\n") != std::string::npos)
        throw std::runtime_error("The " + what + " cannot contain | or a line break.");
}

void checkGrade(int grade) {
    if (grade < 0 || grade > 5) throw std::runtime_error("The grade must be from 0 to 5.");
}

std::vector<std::string> split(const std::string& line, char separator) {
    std::vector<std::string> fields(1);
    for (const char ch : line) {
        if (ch == separator) fields.emplace_back();
        else fields.back() += ch;
    }
    return fields;
}

int toNumber(const std::string& text) {
    if (text.empty() || text.size() > 6 || text.find_first_not_of("0123456789") != std::string::npos)
        throw std::runtime_error("'" + text + "' is not a whole number.");
    return std::stoi(text);
}

// name|difficulty|topic|favorite|DD-MM-YYYY:grade,...
Problem parseProblem(const std::vector<std::string>& f) {
    if (f.size() != 5) throw std::runtime_error("Expected 5 fields.");
    Problem p{f[0], parseDifficulty(f[1]), f[2], f[3] == "1", {}};
    if (f[4].empty()) return p;
    for (const auto& item : split(f[4], ',')) {
        const auto parts = split(item, ':');
        if (parts.size() != 2) throw std::runtime_error("Bad review '" + item + "'.");
        const Review r{parseDate(parts[0]), toNumber(parts[1])};
        checkGrade(r.grade);
        if (!p.reviews.empty() && r.day <= p.reviews.back().day) throw std::runtime_error("Reviews out of order.");
        p.reviews.push_back(r);
    }
    return p;
}

// Original format: name|difficulty|topic|solved|DD-MM-YYYY|favorite
Problem parseOriginal(const std::vector<std::string>& f) {
    if (f.size() != 6) throw std::runtime_error("Expected 6 fields.");
    Problem p{f[0], parseDifficulty(f[1]), f[2], f[5] == "1", {}};
    // It did not record how well each solution went, so assume "good"
    if (f[3] == "1") p.reviews.push_back({parseDate(f[4]), 4});
    return p;
}

}  // namespace

void Library::add(Problem problem) {
    checkText(problem.name, "name");
    checkText(problem.topic, "topic");
    for (const Problem& p : problems_) {
        if (toLower(p.name) == toLower(problem.name)) throw std::runtime_error("'" + p.name + "' already exists.");
        if (toLower(p.topic) == toLower(problem.topic)) problem.topic = p.topic;  // "graph" joins "Graph"
    }
    problems_.push_back(std::move(problem));
}

Problem& Library::find(const std::string& name) {
    const std::string wanted = toLower(name);
    std::vector<Problem*> partial;
    for (Problem& p : problems_) {
        if (toLower(p.name) == wanted) return p;
        if (toLower(p.name).find(wanted) != std::string::npos) partial.push_back(&p);
    }
    if (partial.empty()) throw std::runtime_error("No problem matches '" + name + "'.");
    if (partial.size() > 1) {
        std::string message = "'" + name + "' matches several problems:";
        for (const Problem* p : partial) message += "\n  " + p->name;
        throw std::runtime_error(message);
    }
    return *partial[0];
}

void Library::remove(const std::string& name) {
    const Problem* found = &find(name);
    problems_.erase(problems_.begin() + (found - problems_.data()));
}

void Library::review(const std::string& name, Review review, int today) {
    checkGrade(review.grade);
    if (review.day > today) throw std::runtime_error("The review date is in the future.");
    auto& reviews = find(name).reviews;
    if (!reviews.empty() && review.day < reviews.back().day)
        throw std::runtime_error("There is already a later review, on " + formatDate(reviews.back().day) + ".");
    // A second review on one day replaces the first: repeating a problem
    // straight away says nothing about long-term memory.
    if (!reviews.empty() && review.day == reviews.back().day) reviews.back() = review;
    else reviews.push_back(review);
}

std::vector<const Problem*> Library::due(int today) const {
    std::vector<std::pair<double, const Problem*>> found;
    for (const Problem& p : problems_) {
        if (!p.solved()) continue;
        const Schedule s = scheduleOf(p);
        // Three days late matters more for a 1-day interval than for a 60-day one
        if (s.due <= today) found.emplace_back(static_cast<double>(today - s.due) / s.interval, &p);
    }
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<const Problem*> result;
    for (const auto& entry : found) result.push_back(entry.second);
    return result;
}

std::vector<const Problem*> Library::plan(int today, std::size_t count) const {
    auto result = due(today);
    if (result.size() < count) {
        const auto stats = topics();
        std::vector<const Problem*> fresh;
        for (const Problem& p : problems_)
            if (!p.solved()) fresh.push_back(&p);
        auto key = [&](const Problem* p) {
            const TopicStats& t = stats.at(p->topic);
            return std::make_tuple(static_cast<double>(t.solved) / t.total, !p->favorite, p->difficulty);
        };
        std::stable_sort(fresh.begin(), fresh.end(),
                         [&](const Problem* a, const Problem* b) { return key(a) < key(b); });
        result.insert(result.end(), fresh.begin(), fresh.end());
    }
    result.resize(std::min(count, result.size()));
    return result;
}

std::map<std::string, TopicStats> Library::topics() const {
    std::map<std::string, TopicStats> result;
    for (const Problem& p : problems_) {
        TopicStats& t = result[p.topic];
        ++t.total;
        t.solved += p.solved();
        t.mastered += p.solved() && scheduleOf(p).mastered();
    }
    return result;
}

std::map<int, int> Library::reviewsPerDay() const {
    std::map<int, int> days;
    for (const Problem& p : problems_)
        for (const Review& r : p.reviews) ++days[r.day];
    return days;
}

int Library::currentStreak(int today) const {
    const auto days = reviewsPerDay();
    int day = days.count(today) ? today : today - 1;
    int streak = 0;
    for (; days.count(day); --day) ++streak;
    return streak;
}

int Library::longestStreak() const {
    int longest = 0, run = 0, previous = 0;
    for (const auto& entry : reviewsPerDay()) {
        run = run > 0 && entry.first == previous + 1 ? run + 1 : 1;
        previous = entry.first;
        longest = std::max(longest, run);
    }
    return longest;
}

Library load(const std::filesystem::path& file) {
    Library library;
    if (!std::filesystem::exists(file)) return library;
    std::ifstream in(file);
    if (!in) throw std::runtime_error("Cannot read " + file.string());

    bool original = true;
    int number = 0;
    for (std::string line; std::getline(in, line);) {
        ++number;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        try {
            if (number == 1 && line.compare(0, kHeader.size(), kHeader) == 0) {
                original = false;
                library.goal = toNumber(line.substr(kHeader.size()));
            } else if (!line.empty()) {
                const auto fields = split(line, '|');
                library.add(original ? parseOriginal(fields) : parseProblem(fields));
            }
        } catch (const std::runtime_error& error) {
            throw std::runtime_error(file.string() + ", line " + std::to_string(number) + ": " + error.what());
        }
    }
    if (original) {  // the original tracker kept its goal in a separate file
        std::ifstream goal(file.parent_path() / "goal.txt");
        if (!(goal >> library.goal) || library.goal < 0) library.goal = 0;
    }
    return library;
}

void save(const Library& library, const std::filesystem::path& file) {
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path());
    auto temporary = file;
    temporary += ".tmp";
    std::ofstream out(temporary, std::ios::trunc);
    out << kHeader << library.goal << "\n";
    for (const Problem& p : library.problems()) {
        out << p.name << '|' << toString(p.difficulty) << '|' << p.topic << '|' << p.favorite << '|';
        for (std::size_t i = 0; i < p.reviews.size(); ++i)
            out << (i ? "," : "") << formatDate(p.reviews[i].day) << ':' << p.reviews[i].grade;
        out << '\n';
    }
    out.close();
    if (!out) throw std::runtime_error("Cannot write " + temporary.string());
    std::filesystem::rename(temporary, file);
}

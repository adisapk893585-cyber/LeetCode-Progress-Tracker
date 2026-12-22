#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Date.h"
#include "Library.h"

namespace {

const char* const kHelp =
    "Usage: lc [--file PATH] [--today DD-MM-YYYY] COMMAND\n"
    "  plan [count]                      what to do today (default 5)\n"
    "  due                               every revision that is due\n"
    "  review NAME GRADE [DD-MM-YYYY]    record an attempt, 0 (no idea) to 5 (instant)\n"
    "  add NAME DIFFICULTY TOPIC         add a problem\n"
    "  show NAME                         one problem and its history\n"
    "  list [TOPIC]                      all problems, or one topic\n"
    "  stats                             progress, streaks, topics, last 12 weeks\n"
    "  favorite NAME                     mark or unmark a favorite\n"
    "  remove NAME                       delete a problem\n"
    "  goal COUNT                        set how many problems to solve\n"
    "  export FILE.csv                   save as a spreadsheet\n"
    "NAME can be part of a name if only one problem matches. Quote names with spaces.\n";

int number(const std::string& text) {
    if (text.empty() || text.size() > 6 || text.find_first_not_of("0123456789") != std::string::npos)
        throw std::runtime_error("'" + text + "' is not a whole number.");
    return std::stoi(text);
}

std::string dueText(const Problem& p, int now) {
    if (!p.solved()) return "new";
    const int days = scheduleOf(p).due - now;
    if (days < 0) return std::to_string(-days) + "d overdue";
    return days == 0 ? "due today" : "in " + std::to_string(days) + "d";
}

void print(const Problem& p, int now) {
    std::cout << std::left << std::setw(13) << dueText(p, now) << std::setw(8) << toString(p.difficulty)
              << std::setw(17) << p.topic << (p.favorite ? "* " : "  ") << p.name << "\n";
}

std::string bar(int part, int whole) {
    const int filled = whole > 0 ? std::min(20, 20 * part / whole) : 0;
    return "[" + std::string(static_cast<std::size_t>(filled), '#') +
           std::string(static_cast<std::size_t>(20 - filled), '.') + "]";
}

void stats(const Library& library, int now) {
    int solved = 0, mastered = 0;
    const auto topics = library.topics();
    for (const auto& entry : topics) solved += entry.second.solved, mastered += entry.second.mastered;
    std::cout << "Solved   " << solved << " of " << library.problems().size() << "\n"
              << "Mastered " << mastered << " (next revision is 21 or more days after the last)\n"
              << "Due now  " << library.due(now).size() << "\n";
    if (library.goal) std::cout << "Goal     " << solved << "/" << library.goal << " " << bar(solved, library.goal) << "\n";
    std::cout << "Streak   " << library.currentStreak(now) << " days (longest " << library.longestStreak() << ")\n\n";

    for (const auto& [topic, t] : topics)
        std::cout << std::left << std::setw(17) << topic << bar(t.solved, t.total) << " " << t.solved << "/" << t.total << "\n";

    // One column per week, one row per weekday. Day 0 was a Thursday.
    const auto days = library.reviewsPerDay();
    const int monday = now - (now + 3) % 7;
    std::cout << "\nLast 12 weeks (. none, + one, # more)\n";
    const char* const names[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    for (int weekday = 0; weekday < 7; ++weekday) {
        std::cout << names[weekday] << " ";
        for (int week = -11; week <= 0; ++week) {
            const int day = monday + 7 * week + weekday;
            const auto it = days.find(day);
            std::cout << ' ' << (day > now ? ' ' : it == days.end() ? '.' : it->second == 1 ? '+' : '#');
        }
        std::cout << "\n";
    }
}

std::string csvField(const std::string& text) {
    std::string field = "\"";
    for (const char ch : text) field += ch == '"' ? std::string("\"\"") : std::string(1, ch);
    return field + "\"";
}

void exportCsv(const Library& library, const std::string& file) {
    std::ofstream out(file);
    out << "Name,Difficulty,Topic,Favorite,Reviews,Last review,Next review\n";
    for (const Problem& p : library.problems()) {
        out << csvField(p.name) << ',' << toString(p.difficulty) << ',' << csvField(p.topic) << ','
            << (p.favorite ? "yes" : "no") << ',' << p.reviews.size() << ',';
        if (p.solved()) out << formatDate(p.reviews.back().day) << ',' << formatDate(scheduleOf(p).due);
        else out << ',';
        out << '\n';
    }
    out.close();
    if (!out) throw std::runtime_error("Cannot write " + file);
    std::cout << "Saved " << library.problems().size() << " problems to " << file << "\n";
}

void run(std::vector<std::string> args) {
    std::string file = "data/problems.txt";
    int now = today();
    while (args.size() >= 2 && (args[0] == "--file" || args[0] == "--today")) {
        if (args[0] == "--file") file = args[1];
        else now = parseDate(args[1]);
        args.erase(args.begin(), args.begin() + 2);
    }
    const std::string command = args.empty() ? "help" : args[0];
    const std::size_t extra = args.empty() ? 0 : args.size() - 1;
    auto is = [&](const char* name, std::size_t least, std::size_t most) {
        if (command != name) return false;
        if (extra < least || extra > most) throw std::runtime_error("Wrong number of values. Run lc help.");
        return true;
    };
    if (is("help", 0, 0)) {
        std::cout << kHelp;
        return;
    }

    Library library = load(file);
    bool changed = true;
    if (is("review", 2, 3)) {
        library.review(args[1], {extra == 3 ? parseDate(args[3]) : now, number(args[2])}, now);
        const Problem& p = library.find(args[1]);
        std::cout << p.name << ": next revision on " << formatDate(scheduleOf(p).due) << "\n";
    } else if (is("add", 3, 3)) {
        library.add({args[1], parseDifficulty(args[2]), args[3], false, {}});
        std::cout << "Added " << args[1] << "\n";
    } else if (is("remove", 1, 1)) {
        const std::string name = library.find(args[1]).name;
        library.remove(name);
        std::cout << "Removed " << name << "\n";
    } else if (is("favorite", 1, 1)) {
        Problem& p = library.find(args[1]);
        p.favorite = !p.favorite;
        std::cout << p.name << (p.favorite ? " is now a favorite\n" : " is no longer a favorite\n");
    } else if (is("goal", 1, 1)) {
        library.goal = number(args[1]);
        std::cout << "Goal: " << library.goal << " problems\n";
    } else {
        changed = false;
        if (is("plan", 0, 1)) {
            const auto plan = library.plan(now, extra ? static_cast<std::size_t>(number(args[1])) : 5);
            if (plan.empty()) std::cout << "Nothing to do. Add some problems.\n";
            for (const Problem* p : plan) print(*p, now);
        } else if (is("due", 0, 0)) {
            const auto due = library.due(now);
            if (due.empty()) std::cout << "Nothing is due.\n";
            for (const Problem* p : due) print(*p, now);
        } else if (is("list", 0, 1)) {
            for (const Problem& p : library.problems())
                if (!extra || toLower(p.topic) == toLower(args[1])) print(p, now);
        } else if (is("show", 1, 1)) {
            const Problem& p = library.find(args[1]);
            print(p, now);
            for (const Review& r : p.reviews) std::cout << "  " << formatDate(r.day) << "  grade " << r.grade << "\n";
        } else if (is("stats", 0, 0)) {
            stats(library, now);
        } else if (is("export", 1, 1)) {
            exportCsv(library, args[1]);
        } else {
            throw std::runtime_error("Unknown command '" + command + "'. Run lc help.");
        }
    }
    if (changed) save(library, file);
}

}  // namespace

int main(int argc, char** argv) {
    try {
        run({argv + 1, argv + argc});
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
}

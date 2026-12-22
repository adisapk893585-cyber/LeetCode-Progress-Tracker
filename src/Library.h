#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "Problem.h"

struct TopicStats {
    int total = 0, solved = 0, mastered = 0;
};

// All problems, with the questions a planner needs to answer.
// Every error is a std::runtime_error, thrown before anything changes.
class Library {
public:
    void add(Problem problem);
    void remove(const std::string& name);
    void review(const std::string& name, Review review, int today);
    Problem& find(const std::string& name);  // exact name, or part of exactly one name

    const std::vector<Problem>& problems() const { return problems_; }

    // Solved problems due by today, the most overdue for their interval first.
    std::vector<const Problem*> due(int today) const;

    // What to do today: due revisions, then new problems from weak topics.
    std::vector<const Problem*> plan(int today, std::size_t count) const;

    std::map<std::string, TopicStats> topics() const;

    // Days in a row with a review. Still alive if the last was yesterday.
    int currentStreak(int today) const;
    int longestStreak() const;
    std::map<int, int> reviewsPerDay() const;

    int goal = 0;

private:
    std::vector<Problem> problems_;
};

// Reads the current format or the original tracker's. A missing file is an
// empty library; a damaged one is an error naming the line.
Library load(const std::filesystem::path& file);

// Writes a new file, then renames it over the old one, so an interrupted
// save cannot destroy existing data.
void save(const Library& library, const std::filesystem::path& file);

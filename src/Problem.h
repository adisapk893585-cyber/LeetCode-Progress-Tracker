#pragma once
#include <string>
#include <vector>

enum class Difficulty { Easy, Medium, Hard };

std::string toString(Difficulty difficulty);
Difficulty parseDifficulty(const std::string& text);  // any capitals; throws if unknown
std::string toLower(std::string text);

struct Review {
    int day;
    int grade;  // 0 (no idea) to 5 (instant); below 3 counts as forgotten
};

struct Problem {
    std::string name;
    Difficulty difficulty = Difficulty::Easy;
    std::string topic;
    bool favorite = false;
    std::vector<Review> reviews;  // oldest first, at most one per day

    bool solved() const { return !reviews.empty(); }
};

// When to revise a problem next, worked out from its reviews by the SM-2
// algorithm (Wozniak, 1987). Nothing but the reviews is stored, so the
// schedule can never disagree with the history.
struct Schedule {
    int interval = 0;  // days until the next review
    double ease = 2.5; // how fast intervals grow; falls when recall is hard
    int due = 0;       // day number

    bool mastered() const { return interval >= 21; }
};

// Precondition: the problem has at least one review.
Schedule scheduleOf(const Problem& problem);

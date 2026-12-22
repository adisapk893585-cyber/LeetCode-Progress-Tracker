#include "Problem.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <stdexcept>

std::string toLower(std::string text) {
    for (char& ch : text) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return text;
}

std::string toString(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return "Easy";
        case Difficulty::Medium: return "Medium";
        default: return "Hard";
    }
}

Difficulty parseDifficulty(const std::string& text) {
    for (const auto d : {Difficulty::Easy, Difficulty::Medium, Difficulty::Hard})
        if (toLower(text) == toLower(toString(d))) return d;
    throw std::runtime_error("'" + text + "' is not a difficulty. Use easy, medium or hard.");
}

Schedule scheduleOf(const Problem& problem) {
    Schedule s;
    int streak = 0;  // successful reviews in a row
    for (const Review& review : problem.reviews) {
        if (review.grade < 3) {
            streak = 0;
            s.interval = 1;
        } else {
            ++streak;
            s.interval = streak == 1 ? 1 : streak == 2 ? 6 : static_cast<int>(std::lround(s.interval * s.ease));
            const int miss = 5 - review.grade;
            s.ease = std::max(1.3, s.ease + 0.1 - miss * (0.08 + miss * 0.02));
        }
        s.interval = std::min(s.interval, 365);  // revise at least once a year
        s.due = review.day + s.interval;
    }
    return s;
}

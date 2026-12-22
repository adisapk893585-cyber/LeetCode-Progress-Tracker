#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

#include "../src/Date.h"
#include "../src/Library.h"

#define CHECK(x)                                                              \
    do {                                                                      \
        if (!(x)) {                                                           \
            std::cout << "FAILED " << __FILE__ << ":" << __LINE__ << ": " #x "\n"; \
            std::exit(1);                                                     \
        }                                                                     \
    } while (0)

bool fails(const std::function<void()>& action) {
    try {
        action();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

Problem problem(const std::string& name, const std::string& topic = "Array", std::vector<Review> reviews = {}) {
    return {name, Difficulty::Medium, topic, false, std::move(reviews)};
}

void dates() {
    CHECK(parseDate("01-01-1970") == 0);
    CHECK(parseDate("01-03-2024") - parseDate("28-02-2024") == 2);  // leap year
    CHECK(parseDate("01-03-2100") - parseDate("28-02-2100") == 1);  // not a leap year
    CHECK(parseDate("22-12-2026") == 20809);
    int previous = parseDate("31-12-1969");
    for (int day = 0; day < 60000; ++day) {
        CHECK(parseDate(formatDate(day)) == day && day == previous + 1);
        previous = day;
    }
    CHECK(formatDate(parseDate("15-08-1947")) == "15-08-1947");
    for (const std::string bad : {"", "yesterday", "29-02-2026", "31-04-2026", "00-01-2026", "01-13-2026", "1-1-2026",
                                  "01/01/2026", "01-01-20266"})
        CHECK(fails([&] { parseDate(bad); }));
}

void schedule() {
    // Perfect recall: 1 day, 6 days, then 6 x 2.7, 16 x 2.8
    Problem p = problem("p", "t", {{0, 5}});
    CHECK(scheduleOf(p).interval == 1 && scheduleOf(p).due == 1);
    p.reviews.push_back({1, 5});
    CHECK(scheduleOf(p).interval == 6 && scheduleOf(p).due == 7);
    p.reviews.push_back({7, 5});
    CHECK(scheduleOf(p).interval == 16 && !scheduleOf(p).mastered());
    p.reviews.push_back({23, 5});
    CHECK(scheduleOf(p).interval == 45 && scheduleOf(p).mastered());
    // Forgetting starts again from one day but keeps the ease
    const double ease = scheduleOf(p).ease;
    p.reviews.push_back({68, 1});
    CHECK(scheduleOf(p).interval == 1 && scheduleOf(p).ease == ease);
    p.reviews.push_back({69, 4});
    CHECK(scheduleOf(p).interval == 1);
    // Ease never falls below 1.3, and intervals never exceed a year
    Problem hard = problem("h"), easy = problem("e");
    for (int i = 0; i < 50; ++i) hard.reviews.push_back({i, 3}), easy.reviews.push_back({i, 5});
    CHECK(scheduleOf(hard).ease == 1.3 && scheduleOf(easy).interval == 365);
}

void editing() {
    Library lib;
    lib.add(problem("Binary Search", "Search"));
    lib.add(problem("Binary Tree Paths", "Tree"));
    lib.add(problem("Two Sum"));
    CHECK(fails([&] { lib.add(problem("two sum")); }));
    CHECK(fails([&] { lib.add(problem("a|b")); }));
    CHECK(fails([&] { lib.add(problem(" ")); }));
    lib.add(problem("Path Sum", "tree"));
    CHECK(lib.find("path sum").topic == "Tree");  // topics differing only in capitals are one topic

    CHECK(lib.find("two").name == "Two Sum");
    CHECK(lib.find("binary search").name == "Binary Search");  // exact beats partial
    CHECK(fails([&] { lib.find("binary"); }));
    CHECK(fails([&] { lib.find("nothing"); }));
    lib.remove("Binary Search");
    CHECK(lib.find("binary").name == "Binary Tree Paths" && lib.problems().size() == 3);

    lib.review("two", {10, 2}, 10);
    lib.review("two", {10, 4}, 10);  // same day replaces
    CHECK(lib.find("two").reviews.size() == 1 && lib.find("two").reviews[0].grade == 4);
    CHECK(fails([&] { lib.review("two", {9, 4}, 10); }));
    CHECK(fails([&] { lib.review("two", {11, 4}, 10); }));
    CHECK(fails([&] { lib.review("two", {10, 6}, 10); }));
}

void planning() {
    Library lib;
    lib.add(problem("slightly late", "A", {{0, 5}, {1, 5}}));  // interval 6, due on day 7
    lib.add(problem("very late", "A", {{4, 5}}));               // interval 1, due on day 5
    lib.add(problem("not due", "A", {{8, 5}}));
    lib.add(problem("strong topic", "A"));
    lib.add(problem("weak topic", "B"));
    const auto due = lib.due(8);
    CHECK(due.size() == 2 && due[0]->name == "very late" && due[1]->name == "slightly late");
    const auto plan = lib.plan(8, 10);
    CHECK(plan.size() == 4 && plan[2]->name == "weak topic" && plan[3]->name == "strong topic");
    CHECK(lib.plan(8, 1).size() == 1 && lib.plan(8, 0).empty() && Library().plan(8, 5).empty());
}

void streaks() {
    Library lib;
    CHECK(lib.currentStreak(10) == 0 && lib.longestStreak() == 0);
    lib.add(problem("a", "t", {{1, 4}, {2, 4}, {3, 4}, {4, 4}, {8, 4}}));
    lib.add(problem("b", "t", {{9, 4}}));
    lib.add(problem("c", "t", {{9, 4}}));  // two on one day must not break the streak
    CHECK(lib.currentStreak(9) == 2 && lib.currentStreak(10) == 2 && lib.currentStreak(11) == 0);
    CHECK(lib.longestStreak() == 4);
}

void files() {
    const auto folder = std::filesystem::temp_directory_path() / "lc-planner-test";
    std::filesystem::remove_all(folder);
    const auto file = folder / "data" / "problems.txt";
    CHECK(load(file).problems().empty());

    Library lib;
    lib.goal = 150;
    lib.add({"Two Sum, \"quoted\"", Difficulty::Easy, "Array", true, {{100, 4}, {105, 2}}});
    lib.add(problem("Unsolved"));
    save(lib, file);
    save(load(file), file);
    const Library back = load(file);
    CHECK(back.goal == 150 && back.problems().size() == 2);
    const Problem& p = back.problems()[0];
    CHECK(p.name == "Two Sum, \"quoted\"" && p.favorite && p.difficulty == Difficulty::Easy);
    CHECK(p.reviews.size() == 2 && p.reviews[1].day == 105 && p.reviews[1].grade == 2);
    CHECK(!back.problems()[1].solved());

    std::ofstream(file) << "3Sum|Medium|Two Pointer|0||0\r\nClone Graph|medium|graph|1|19-06-2026|1\n";
    std::ofstream(folder / "data" / "goal.txt") << 99;
    const Library old = load(file);
    CHECK(old.goal == 99 && old.problems().size() == 2 && !old.problems()[0].solved());
    CHECK(old.problems()[1].favorite && old.problems()[1].reviews[0].day == parseDate("19-06-2026"));

    for (const std::string bad : {"only|three|fields\n", "a|Easy|t|1|32-01-2026|0\n",
                                  "#leetcode-planner 2 goal=5\na|Easy|t|0|01-01-2026:9\n",
                                  "#leetcode-planner 2 goal=5\na|Easy|t|0|02-01-2026:4,01-01-2026:4\n"}) {
        std::ofstream(file) << bad;
        CHECK(fails([&] { load(file); }));
    }
    std::filesystem::remove_all(folder);
}

int main() {
    dates();
    schedule();
    editing();
    planning();
    streaks();
    files();
    std::cout << "All tests passed\n";
}

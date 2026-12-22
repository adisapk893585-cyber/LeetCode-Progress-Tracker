# LeetCode Revision Planner

![tests](https://github.com/adisapk893585-cyber/LeetCode-Progress-Tracker/actions/workflows/test.yml/badge.svg)

A command-line tool in C++17 that decides which LeetCode problem to revise, and when.

Solving a problem once is not enough to remember it. This tool schedules revisions with spaced repetition (the SM-2 algorithm). Problems you recall easily come back after longer and longer gaps, and ones you forget come back the next day.

## Build and run

```bash
g++ -std=c++17 -O2 src/*.cpp -o lc
./lc plan
```

With `make` on Linux, macOS or WSL: `make test`.

## Example

```
$ ./lc plan 3
32d overdue  Medium  Stack              Car Fleet
31d overdue  Medium  Stack            * Asteroid Collision
30d overdue  Medium  Stack              Daily Temperatures

$ ./lc review "car fleet" 5
Car Fleet: next revision on 04-07-2026
```

| Command | Does |
|---|---|
| `plan [count]` | Due revisions first, then new problems from your weakest topics |
| `review NAME GRADE [date]` | Records an attempt, from 0 (no idea) to 5 (instant) |
| `due`, `list [topic]`, `show NAME` | Look things up |
| `add`, `remove`, `favorite`, `goal` | Manage problems |
| `stats` | Progress, streaks, topics and a 12-week activity map |
| `export FILE.csv` | Spreadsheet export |

Names can be shortened if only one problem matches.

## Design

- **One source of truth.** Only reviews are stored. Schedules, streaks and statistics are calculated from them, so they cannot disagree.
- **Safe saving.** Data goes to a new file, which then replaces the old one.
- **Fair priority.** Revisions are ordered by lateness relative to their interval: 3 days late matters more on a 1-day gap than on a 60-day one.
- **Old data still works.** Files from the original tracker are converted on the first change.

## Tests

`make test` covers the schedule, streaks, planning, file round trips, damaged files and every date from 1970 to 2134, under AddressSanitizer and UBSan.

## Limits

- Problems are entered by hand; it does not connect to LeetCode
- Old data has no grades, so past solutions count as grade 4

## Author

**Aditya Kumar**, IIT Kharagpur

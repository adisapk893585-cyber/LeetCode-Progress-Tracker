#pragma once
#include <string>

// Dates are day numbers (0 is 1 January 1970), so differences are subtraction.

// Reads DD-MM-YYYY. Throws std::runtime_error if there is no such day.
int parseDate(const std::string& text);
std::string formatDate(int day);
int today();  // in local time

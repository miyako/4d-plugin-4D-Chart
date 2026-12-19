// Number and date formatting used for axis labels, value labels and tips.
#pragma once

#include <cstdint>
#include <string>

namespace ct {

// Formats a number with a 4D-style numeric format such as "###,##0.00", "$###,##0",
// "0%" or "#.#". An empty format uses a compact general representation.
std::string formatNumber(double value, const std::string& format);

// Day numbers: days since 1 January 1 (proleptic Gregorian), as used for date axes.
int64_t dayNumber(int32_t year, int32_t month, int32_t day);
void dayToDate(int64_t dayNumber, int32_t& year, int32_t& month, int32_t& day);

// Formats a day number. Format "" gives MM/DD/YYYY; patterns understood:
// "##/##/##" (MM/DD/YY), "##/##/####", "ISO" (YYYY-MM-DD), "Month" (month and year).
std::string formatDate(double dayNumber, const std::string& format);

// "Nice" scale computation (Heckbert).
void niceScale(double lo, double hi, int targetTicks, double& outMin, double& outMax, double& outMajor);

}  // namespace ct

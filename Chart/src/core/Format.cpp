#include "Format.h"

#include <cmath>
#include <cstdio>

namespace ct {

static std::string general(double v) {
    if (!std::isfinite(v)) return "";
    char buf[64];
    if (std::fabs(v - std::round(v)) < 1e-9 && std::fabs(v) < 1e15) {
        std::snprintf(buf, sizeof buf, "%.0f", std::round(v));
    } else {
        std::snprintf(buf, sizeof buf, "%.6g", v);
    }
    std::string s = buf;
    if (s == "-0") s = "0";
    return s;
}

std::string formatNumber(double value, const std::string& format) {
    if (format.empty()) return general(value);
    // Split prefix / numeric pattern / suffix. Numeric pattern chars: # 0 , .
    size_t start = format.find_first_of("#0");
    if (start == std::string::npos) return format + general(value);
    size_t end = format.find_last_of("#0");
    // Include a decimal separator immediately after the last digit placeholder.
    std::string prefix = format.substr(0, start);
    std::string pattern = format.substr(start, end - start + 1);
    std::string suffix = format.substr(end + 1);
    bool percent = suffix.find('%') != std::string::npos || prefix.find('%') != std::string::npos;
    if (percent) value *= 100.0;
    bool grouping = pattern.find(',') != std::string::npos;
    size_t dot = pattern.find('.');
    int decimals = 0, minDecimals = 0, minInteger = 0;
    if (dot != std::string::npos) {
        for (size_t i = dot + 1; i < pattern.size(); ++i) {
            if (pattern[i] == '0' || pattern[i] == '#') ++decimals;
            if (pattern[i] == '0') minDecimals = decimals;
        }
    }
    for (size_t i = 0; i < (dot == std::string::npos ? pattern.size() : dot); ++i)
        if (pattern[i] == '0') ++minInteger;
    bool negative = value < 0;
    double a = std::fabs(value);
    char buf[128];
    std::snprintf(buf, sizeof buf, "%.*f", decimals, a);
    std::string digits = buf;
    std::string intPart = digits, fracPart;
    size_t p = digits.find('.');
    if (p != std::string::npos) {
        intPart = digits.substr(0, p);
        fracPart = digits.substr(p + 1);
    }
    while (int(fracPart.size()) > minDecimals && !fracPart.empty() && fracPart.back() == '0') fracPart.pop_back();
    if (intPart == "0" && minInteger == 0 && !fracPart.empty()) intPart.clear();
    while (int(intPart.size()) < minInteger) intPart = "0" + intPart;
    if (grouping && intPart.size() > 3) {
        std::string g;
        int count = 0;
        for (size_t i = intPart.size(); i-- > 0;) {
            g.insert(g.begin(), intPart[i]);
            if (++count % 3 == 0 && i > 0) g.insert(g.begin(), ',');
        }
        intPart = g;
    }
    std::string out = intPart;
    if (!fracPart.empty()) out += "." + fracPart;
    if (out.empty()) out = "0";
    if (negative && out.find_first_not_of("0.,") != std::string::npos) out = "-" + out;
    return prefix + out + suffix;
}

int64_t dayNumber(int32_t y, int32_t m, int32_t d) {
    // Days from civil (Howard Hinnant), shifted so that 0001-01-01 is day 1.
    y -= m <= 2;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const int64_t yoe = y - era * 400;
    const int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const int64_t unixDays = era * 146097 + doe - 719468;
    return unixDays + 719163;  // 1970-01-01 is day 719163 when 0001-01-01 is day 1
}

void dayToDate(int64_t n, int32_t& year, int32_t& month, int32_t& day) {
    int64_t z = n - 719163 + 719468;
    const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const int64_t doe = z - era * 146097;
    const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int64_t y = yoe + era * 400;
    const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int64_t mp = (5 * doy + 2) / 153;
    day = int32_t(doy - (153 * mp + 2) / 5 + 1);
    month = int32_t(mp < 10 ? mp + 3 : mp - 9);
    year = int32_t(y + (month <= 2));
}

std::string formatDate(double n, const std::string& format) {
    int32_t y, m, d;
    dayToDate(int64_t(std::llround(n)), y, m, d);
    char buf[64];
    if (format == "##/##/##") {
        std::snprintf(buf, sizeof buf, "%02d/%02d/%02d", m, d, y % 100);
    } else if (format == "ISO") {
        std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", y, m, d);
    } else if (format == "Month") {
        static const char* names[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        std::snprintf(buf, sizeof buf, "%s %04d", names[(m - 1) % 12], y);
    } else {
        std::snprintf(buf, sizeof buf, "%02d/%02d/%04d", m, d, y);
    }
    return buf;
}

static double niceNum(double range, bool round) {
    if (range <= 0) return 1;
    double exponent = std::floor(std::log10(range));
    double fraction = range / std::pow(10.0, exponent);
    double nice;
    if (round) nice = fraction < 1.5 ? 1 : fraction < 3 ? 2 : fraction < 7 ? 5 : 10;
    else nice = fraction <= 1 ? 1 : fraction <= 2 ? 2 : fraction <= 5 ? 5 : 10;
    return nice * std::pow(10.0, exponent);
}

void niceScale(double lo, double hi, int targetTicks, double& outMin, double& outMax, double& outMajor) {
    if (!std::isfinite(lo) || !std::isfinite(hi)) lo = 0, hi = 1;
    if (lo > hi) std::swap(lo, hi);
    if (hi == lo) {
        if (hi == 0) hi = 1;
        else if (hi > 0) lo = 0;
        else hi = 0;
    }
    double range = niceNum(hi - lo, false);
    outMajor = niceNum(range / std::max(1, targetTicks - 1), true);
    outMin = std::floor(lo / outMajor) * outMajor;
    outMax = std::ceil(hi / outMajor) * outMajor;
    if (outMax == outMin) outMax = outMin + outMajor;
}

}  // namespace ct

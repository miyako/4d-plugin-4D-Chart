// Color conversions and the 256-entry index palette (CT Utilities).
#pragma once

#include "Geometry.h"

#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace ct {

// RGB components are 16-bit (0..65535) as in the original API.
Color rgbToColor(int32_t r16, int32_t g16, int32_t b16);
void colorToRgb(Color c, int32_t& r16, int32_t& g16, int32_t& b16);

// Index palette (1..256): the classic Macintosh 8-bit system palette, which the
// 4th Dimension palette was based on. Index 1 is white and 256 is black.
bool isValidIndex(int32_t index);
Color indexToColor(int32_t index);
// Returns the nearest palette index.
int32_t colorToIndex(Color c);

// Process-wide font number table (CT Font name / CT Font number). Font numbers are
// stable for the life of the process. Number 0 is the platform default UI font.
class FontTable {
public:
    static FontTable& shared();
    std::string name(int32_t number);
    int32_t number(const std::string& name);  // registers unknown names
    std::vector<std::string> names();

private:
    FontTable();
    std::mutex mutex_;
    std::vector<std::string> names_;
    std::unordered_map<std::string, int32_t> numbers_;
};

}  // namespace ct

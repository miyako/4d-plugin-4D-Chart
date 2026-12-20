// Renderer-independent geometry and attribute types for the 4D Chart core.
// This layer must not depend on the 4D SDK, Dear ImGui or Skia.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ct {

struct Point {
    double x = 0, y = 0;
};

struct Rect {
    double l = 0, t = 0, r = 0, b = 0;
    double width() const { return r - l; }
    double height() const { return b - t; }
    bool empty() const { return !(r > l && b > t); }
    Rect normalized() const { return {std::min(l, r), std::min(t, b), std::max(l, r), std::max(t, b)}; }
    bool contains(Point p) const { return p.x >= l && p.x <= r && p.y >= t && p.y <= b; }
    Rect inset(double dx, double dy) const { return {l + dx, t + dy, r - dx, b - dy}; }
    Rect offset(double dx, double dy) const { return {l + dx, t + dy, r + dx, b + dy}; }
    Rect unite(const Rect& o) const {
        if (empty() && width() == 0 && height() == 0) return o;
        return {std::min(l, o.l), std::min(t, o.t), std::max(r, o.r), std::max(b, o.b)};
    }
    bool intersects(const Rect& o) const { return l < o.r && o.l < r && t < o.b && o.t < b; }
    bool operator==(const Rect& o) const { return l == o.l && t == o.t && r == o.r && b == o.b; }
};

// 4D Chart "color" longint. The original encoding was internal to 4D Chart and is not
// documented; this implementation uses 0x00RRGGBB (8 bits per channel).
using Color = int32_t;

constexpr Color kBlack = 0x000000;
constexpr Color kWhite = 0xFFFFFF;

inline uint8_t red(Color c) { return uint8_t((c >> 16) & 0xFF); }
inline uint8_t green(Color c) { return uint8_t((c >> 8) & 0xFF); }
inline uint8_t blue(Color c) { return uint8_t(c & 0xFF); }
inline Color makeColor(int r, int g, int b) {
    return Color(((r & 0xFF) << 16) | ((g & 0xFF) << 8) | (b & 0xFF));
}

// Pattern codes (Lang Ref p.239): 1 = none, 2 = background (white), 3 = solid,
// 4..36 = textured 8x8 patterns.
enum Pattern : int32_t {
    kPatternNone = 1,
    kPatternBackground = 2,
    kPatternSolid = 3,
    kPatternCount = 36,
    // Extension (docs/chart-extensions.md): gradient fills from a lighter tint to the colour.
    kPatternGradientVertical = 100,     // lighter at the top
    kPatternGradientHorizontal = 101,   // lighter at the left
    kPatternGradientRadial = 102,       // lighter at the centre
    kPatternGradientVerticalDark = 103, // darker at the top
};
inline bool isGradientPattern(int32_t p) { return p >= kPatternGradientVertical && p <= kPatternGradientVerticalDark; }

// Text style bits (CT SET TEXT ATTRIBUTES).
enum TextStyleBits : int32_t {
    kStylePlain = 0,
    kStyleBold = 1,
    kStyleItalic = 2,
    kStyleUnderline = 4,
    kStyleOutline = 8,
    kStyleShadow = 16,
};

enum Justification : int32_t { kJustLeft = 0, kJustCenter = 1, kJustRight = 2 };

struct TextStyle {
    int32_t font = 0;  // font number (see FontTable); 0 = default sans-serif
    int32_t size = 12;
    int32_t style = kStylePlain;
    Color color = kBlack;
    int32_t justification = kJustLeft;
    bool operator==(const TextStyle&) const = default;
};

struct LineStyle {
    int32_t pattern = kPatternSolid;
    Color color = kBlack;
    double width = 1.0;
    bool operator==(const LineStyle&) const = default;
};

struct FillStyle {
    int32_t pattern = kPatternSolid;
    Color color = kWhite;
    bool operator==(const FillStyle&) const = default;
};

// Returns the 8x8 one-bit pattern (row-major, MSB = leftmost pixel) for codes 4..36.
const uint8_t* patternBits(int32_t pattern);

}  // namespace ct

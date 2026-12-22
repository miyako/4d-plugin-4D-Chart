// Document and chart layout: converts the document model into a renderer-independent Scene.
#include "Format.h"
#include "Scene.h"
#include "Strings.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace ct {

namespace {

constexpr double kPi = 3.14159265358979323846;

// --------------------------------------------------------------------------------------------
// UTF-8 helpers

size_t nextCodepoint(const std::string& s, size_t i) {
    if (i >= s.size()) return s.size();
    unsigned char c = (unsigned char)s[i];
    size_t n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
    return std::min(s.size(), i + n);
}

Color shade(Color c, double factor) {
    auto f = [factor](int v) { return std::clamp(int(std::lround(v * factor)), 0, 255); };
    return makeColor(f(red(c)), f(green(c)), f(blue(c)));
}

Color tint(Color c, double amount) {
    auto f = [amount](int v) { return std::clamp(int(std::lround(v + (255 - v) * amount)), 0, 255); };
    return makeColor(f(red(c)), f(green(c)), f(blue(c)));
}

DrawOp textOp(const std::string& text, const TextStyle& style, Point anchor, int hAlign, int vAlign,
              double rotation, ObjectId id, int32_t partType, int32_t partSpecifics) {
    DrawOp op;
    op.kind = DrawOp::Kind::Text;
    op.text = text;
    op.textStyle = style;
    op.anchor = anchor;
    op.hAlign = hAlign;
    op.vAlign = vAlign;
    op.rotation = rotation;
    op.object = id;
    op.partType = partType;
    op.partSpecifics = partSpecifics;
    return op;
}

DrawOp rectOp(const Rect& r, const FillStyle* fill, const LineStyle* stroke, ObjectId id, int32_t pt = 0,
              int32_t ps = 0) {
    DrawOp op;
    op.kind = DrawOp::Kind::Rect;
    op.rect = r;
    if (fill && fill->pattern != kPatternNone) {
        op.hasFill = true;
        op.fill = *fill;
    }
    if (stroke && stroke->pattern != kPatternNone && stroke->width > 0) {
        op.hasStroke = true;
        op.stroke = *stroke;
    }
    op.object = id;
    op.partType = pt;
    op.partSpecifics = ps;
    return op;
}

DrawOp polyOp(const std::vector<Point>& pts, bool closed, const FillStyle* fill, const LineStyle* stroke,
              ObjectId id, int32_t pt = 0, int32_t ps = 0) {
    DrawOp op;
    op.kind = DrawOp::Kind::Path;
    for (size_t i = 0; i < pts.size(); ++i)
        op.path.push_back({i == 0 ? PathCommand::Move : PathCommand::Line, pts[i]});
    if (closed) op.path.push_back({PathCommand::Close, {}});
    if (fill && fill->pattern != kPatternNone) {
        op.hasFill = true;
        op.fill = *fill;
    }
    if (stroke && stroke->pattern != kPatternNone && stroke->width > 0) {
        op.hasStroke = true;
        op.stroke = *stroke;
    }
    op.object = id;
    op.partType = pt;
    op.partSpecifics = ps;
    return op;
}

DrawOp lineOp(Point a, Point b, const LineStyle& s, ObjectId id, int32_t pt = 0, int32_t ps = 0) {
    DrawOp op;
    op.kind = DrawOp::Kind::Line;
    op.a = a;
    op.b = b;
    op.hasStroke = s.pattern != kPatternNone && s.width > 0;
    op.stroke = s;
    op.object = id;
    op.partType = pt;
    op.partSpecifics = ps;
    return op;
}

// --------------------------------------------------------------------------------------------
// Chart context

struct Axis {
    double min = 0, max = 1, major = 1, minor = 0;
    bool reverse = false;
    bool isDate = false;
    // Logarithmic (option 21): min and max are positive; major ticks are powers of ten (major is
    // 10), minor ticks 2-9 times each power (minor is 1, or 0 for none). Values <= 0 map to min.
    bool log = false;
    double map(double v, double from, double to) const {
        double t;
        if (log) {
            double lo = std::log10(min), hi = std::log10(max);
            double lv = v > 0 ? std::log10(v) : lo;
            t = (hi == lo) ? 0 : (lv - lo) / (hi - lo);
        } else {
            t = (max == min) ? 0 : (v - min) / (max - min);
        }
        if (reverse) t = 1 - t;
        return from + (to - from) * t;
    }
    // Whether a value can be drawn on this axis.
    bool plottable(double v) const { return !log || v > 0; }
};

std::vector<double> ticks(const Axis& a, double step) {
    std::vector<double> out;
    if (a.log) {
        if (!(step > 0) || a.min <= 0) return out;
        double first = std::pow(10.0, std::ceil(std::log10(a.min) - 1e-9));
        bool minor = step < a.major;
        for (double d = minor ? first / 10 : first; d <= a.max * (1 + 1e-9) && out.size() < 500; d *= 10) {
            if (!minor) {
                out.push_back(d);
                continue;
            }
            for (int k = 2; k <= 9; ++k)
                if (d * k >= a.min * (1 - 1e-9) && d * k <= a.max * (1 + 1e-9)) out.push_back(d * k);
        }
        return out;
    }
    if (!(step > 0) || !std::isfinite(step)) return out;
    double first = std::ceil(a.min / step - 1e-9) * step;
    for (double v = first; v <= a.max + step * 1e-9 && out.size() < 500; v += step) out.push_back(v);
    return out;
}

struct Ctx {
    const Object& obj;
    const ChartSpec& c;
    Scene& scene;
    TextMeasurer& m;
    Rect bounds;
    Rect plot;
    ObjectId id;
    int nc, ns;
};

std::string seriesName(const ChartSpec& c, int s) {
    if (s >= 0 && s < c.data.seriesCount()) return c.data.series[size_t(s)];
    return "";
}

std::string categoryName(const ChartSpec& c, int i) {
    if (i < 0 || i >= c.data.categoryCount()) return "";
    const auto& axis = c.axes[0];
    if (c.data.categoryKind == ChartData::Kind::Date && size_t(i) < c.data.categoryValues.size())
        return formatDate(c.data.categoryValues[size_t(i)], axis.labelFormat);
    if (c.data.categoryKind == ChartData::Kind::Number && size_t(i) < c.data.categoryValues.size() &&
        !axis.labelFormat.empty())
        return formatNumber(c.data.categoryValues[size_t(i)], axis.labelFormat);
    return c.data.categories[size_t(i)];
}

const SeriesStyle& seriesStyle(const ChartSpec& c, int i) {
    static const SeriesStyle fallback;
    if (c.series.empty()) return fallback;
    return c.series[size_t(i) % c.series.size()];
}

// Heat map (type 14) colours. Option 1 = 0, sequential: from a pale tint of series 1's fill colour
// at the smallest value to the colour itself at the largest. 1, diverging: white at 0, series 1's
// colour at the largest |value| above 0, series 2's below.
void heatRange(const ChartSpec& c, double& lo, double& hi) {
    lo = 0, hi = 0;
    bool any = false;
    for (int s = 0; s < c.data.seriesCount(); ++s)
        for (int i = 0; i < c.data.categoryCount(); ++i)
            if (c.data.has(s, i)) {
                double v = c.data.value(s, i);
                lo = any ? std::min(lo, v) : v, hi = any ? std::max(hi, v) : v, any = true;
            }
    if (c.option(1, 0) == 1) {
        double m = std::max(std::fabs(lo), std::fabs(hi));
        lo = -m, hi = m;
    }
}

Color heatColor(const ChartSpec& c, double v, double lo, double hi) {
    auto fillOf = [&](size_t s) { return s < c.series.size() ? c.series[s].fill.color : ChartSpec::paletteColor(0, s); };
    if (c.option(1, 0) == 1) {
        double m = std::max(std::fabs(lo), std::fabs(hi));
        double t = m > 0 ? std::clamp(std::fabs(v) / m, 0.0, 1.0) : 0;
        return tint(fillOf(v >= 0 ? 0 : 1), 1 - t);
    }
    double t = hi > lo ? std::clamp((v - lo) / (hi - lo), 0.0, 1.0) : 1;
    return tint(fillOf(0), 0.92 * (1 - t));
}

// The heat map legend: five steps of the scale, smallest first.
std::vector<double> heatLegendValues(const ChartSpec& c) {
    double lo, hi;
    heatRange(c, lo, hi);
    std::vector<double> out;
    for (int k = 0; k < 5; ++k) out.push_back(lo + (hi - lo) * k / 4);
    return out;
}

// The language of the texts below: `language` if set, otherwise 4D's.
int32_t textLanguage(int32_t language) { return language == i18n::kFollow4D ? i18n::language4D() : language; }

// The legend's default text for item i (0-based), and the number of items. Pie slices are
// categories; waterfall and stock items name the meaning of their colours (series styles 1-3,
// 1-2); bubble items are the series pairs, named by their Y series.
std::vector<std::string> defaultLegendItems(const ChartSpec& c, int32_t language) {
    std::vector<std::string> out;
    int32_t lang = textLanguage(language);
    switch (c.type) {
        case kPie:
            for (int i = 0; i < c.data.categoryCount(); ++i) out.push_back(categoryName(c, i));
            return out;
        case kWaterfall:
            out = {i18n::tr("chart.increase", lang), i18n::tr("chart.decrease", lang)};
            if (c.option(2, 1) == 1) out.push_back(i18n::tr("chart.total", lang));
            return out;
        case kStock: return {i18n::tr("chart.up", lang), i18n::tr("chart.down", lang)};
        case kBubble:
            for (int k = 0; k < c.data.seriesCount() / 2; ++k) out.push_back(seriesName(c, 2 * k));
            return out;
        case kHeatMap:
            for (double v : heatLegendValues(c)) out.push_back(formatNumber(v, c.values.format));
            return out;
        default:
            for (int s = 0; s < c.data.seriesCount(); ++s) out.push_back(seriesName(c, s));
            return out;
    }
}

std::vector<std::string> legendItems(const ChartSpec& c, int32_t language) {
    std::vector<std::string> items = defaultLegendItems(c, language);
    for (size_t i = 0; i < items.size(); ++i) {
        auto it = c.legend.texts.find(int32_t(i) + 1);
        if (it != c.legend.texts.end()) items[i] = it->second;
    }
    if (c.legend.reverseOrder) std::reverse(items.begin(), items.end());
    return items;
}

// Text drawn with an orientation code: 0 normal, 1 vertical (stacked), 2 rotated right, 3 rotated left.
void orientedText(Ctx& x, const std::string& text, const TextStyle& st, Point at, int orientation, int pt,
                  int ps, int hAlign = 1, int vAlign = 1) {
    if (text.empty()) return;
    if (orientation == 1) {
        std::vector<std::string> chars;
        for (size_t i = 0; i < text.size();) {
            size_t j = nextCodepoint(text, i);
            chars.push_back(text.substr(i, j - i));
            i = j;
        }
        double lh = x.m.lineHeight(st);
        double y = at.y - lh * (double(chars.size()) - 1) / 2;
        for (const auto& ch : chars) {
            x.scene.add(textOp(ch, st, {at.x, y}, 1, 1, 0, x.id, pt, ps));
            y += lh;
        }
        return;
    }
    double rot = orientation == 2 ? -90 : orientation == 3 ? 90 : 0;
    x.scene.add(textOp(text, st, at, hAlign, vAlign, rot, x.id, pt, ps));
}

double orientedExtent(Ctx& x, const std::string& text, const TextStyle& st, int orientation, bool horizontal) {
    if (text.empty()) return 0;
    double w = x.m.width(text, st), h = x.m.lineHeight(st);
    if (orientation == 1) {
        double n = double(utf8Length(text));
        return horizontal ? h * n : w / std::max(1.0, n) * 1.4;
    }
    bool rotated = orientation == 2 || orientation == 3;
    return horizontal ? (rotated ? w : h) : (rotated ? h : w);
}

// --------------------------------------------------------------------------------------------
// Legend

Rect layoutLegend(Ctx& x, Rect& avail, bool draw) {
    const auto& L = x.c.legend;
    if (!L.display) return {};
    auto items = legendItems(x.c, x.scene.language);
    if (items.empty()) return {};
    double lh = x.m.lineHeight(L.text), key = std::max(8.0, L.text.size * 0.9), pad = 4;
    double itemW = 0;
    for (const auto& s : items) itemW = std::max(itemW, x.m.width(s, L.text));
    itemW += key + pad * 2;
    bool vertical = L.orientation == 1;
    double w = vertical ? itemW + pad * 2 : (itemW + pad) * double(items.size()) + pad;
    double h = vertical ? lh * double(items.size()) + pad * 2 : lh + pad * 2;
    w = std::min(w, std::max(20.0, avail.width()));
    h = std::min(h, std::max(12.0, avail.height()));
    Rect r;
    double gap = 6;
    switch (L.location) {
        case 0: r = {x.bounds.l + L.hOffset, x.bounds.t + L.vOffset, x.bounds.l + L.hOffset + w, x.bounds.t + L.vOffset + h}; break;
        case 1: r = {avail.l, avail.t, avail.l + w, avail.t + h}; avail.l += w + gap; break;
        case 2: r = {avail.l, avail.b - h, avail.l + w, avail.b}; avail.l += w + gap; break;
        case 3: r = {avail.r - w, avail.t, avail.r, avail.t + h}; avail.r -= w + gap; break;
        case 4: r = {avail.r - w, avail.b - h, avail.r, avail.b}; avail.r -= w + gap; break;
        case 5: r = {avail.l, (avail.t + avail.b - h) / 2, avail.l + w, (avail.t + avail.b + h) / 2}; avail.l += w + gap; break;
        case 7: r = {(avail.l + avail.r - w) / 2, avail.t, (avail.l + avail.r + w) / 2, avail.t + h}; avail.t += h + gap; break;
        case 8: r = {(avail.l + avail.r - w) / 2, avail.b - h, (avail.l + avail.r + w) / 2, avail.b}; avail.b -= h + gap; break;
        default: r = {avail.r - w, (avail.t + avail.b - h) / 2, avail.r, (avail.t + avail.b + h) / 2}; avail.r -= w + gap; break;
    }
    if (!draw) return r;
    x.scene.add(rectOp(r, &L.fill, &L.line, x.id, kPartLegend, 0));
    bool pie = x.c.type == kPie;
    bool lineKey = x.c.type == kLine || x.c.type == kXY || x.c.type == kPolar || x.c.type == k3DLine;
    for (size_t i = 0; i < items.size(); ++i) {
        size_t index = L.reverseOrder ? items.size() - 1 - i : i;
        const SeriesStyle& st = seriesStyle(x.c, int(index));
        double cx = vertical ? r.l + pad : r.l + pad + double(i) * (itemW + pad);
        double cy = vertical ? r.t + pad + double(i) * lh : r.t + pad;
        double keyX = L.reverseKey ? cx + itemW - pad - key : cx;
        double textX = L.reverseKey ? cx : cx + key + pad;
        Rect k{keyX, cy + (lh - key) / 2, keyX + key, cy + (lh + key) / 2};
        int32_t spec = int32_t(index + 1) * 100;
        if (x.c.type == kHeatMap) {  // a step of the colour scale
            double lo, hi;
            heatRange(x.c, lo, hi);
            auto steps = heatLegendValues(x.c);
            FillStyle f{kPatternSolid, heatColor(x.c, steps[std::min(index, steps.size() - 1)], lo, hi)};
            LineStyle border{kPatternSolid, makeColor(0x99, 0x99, 0x99), 0.5};
            x.scene.add(rectOp(k, &f, &border, x.id, kPartLegend, 0));
        } else if (lineKey && !pie) {
            LineStyle ls = st.line;
            x.scene.add(lineOp({k.l, (k.t + k.b) / 2}, {k.r, (k.t + k.b) / 2}, ls, x.id, kPartSeries, spec));
        } else {
            LineStyle border{kPatternSolid, shade(st.fill.color, 0.6), 0.5};
            x.scene.add(rectOp(k, &st.fill, &border, x.id, kPartSeries, spec));
        }
        x.scene.add(textOp(items[i], L.text, {textX, cy + lh / 2}, 0, 1, 0, x.id, kPartLegend, 0));
    }
    return r;
}

// --------------------------------------------------------------------------------------------
// Axis titles reserve space and are drawn around the plot.

struct TitleBox {
    int axis;
    int position;
    double extent;
};

void reserveTitles(Ctx& x, Rect& avail, std::vector<TitleBox>& boxes) {
    for (int a = 0; a < 4; ++a) {  // 3: the second values axis
        const auto& ax = x.c.axes[size_t(a)];
        if (ax.titlePosition <= 0 || ax.title.empty()) continue;
        bool vertical = ax.titlePosition == 2 || ax.titlePosition == 4;
        double e = orientedExtent(x, ax.title, ax.titleText, ax.titleOrientation, !vertical) + 4;
        if (vertical) e = orientedExtent(x, ax.title, ax.titleText, ax.titleOrientation, false) + 4;
        switch (ax.titlePosition) {
            case 1: avail.t += e; break;
            case 2: avail.l += e; break;
            case 3: avail.b -= e; break;
            case 4: avail.r -= e; break;
        }
        boxes.push_back({a, ax.titlePosition, e});
    }
}

void drawTitles(Ctx& x, const Rect& outer, const std::vector<TitleBox>& boxes) {
    double top = outer.t, left = outer.l, bottom = outer.b, right = outer.r;
    for (const auto& b : boxes) {
        const auto& ax = x.c.axes[size_t(b.axis)];
        Point at;
        switch (b.position) {
            case 1: at = {(x.plot.l + x.plot.r) / 2, top + b.extent / 2}; top += b.extent; break;
            case 2: at = {left + b.extent / 2, (x.plot.t + x.plot.b) / 2}; left += b.extent; break;
            case 3: at = {(x.plot.l + x.plot.r) / 2, bottom - b.extent / 2}; bottom -= b.extent; break;
            default: at = {right - b.extent / 2, (x.plot.t + x.plot.b) / 2}; right -= b.extent; break;
        }
        orientedText(x, ax.title, ax.titleText, at, ax.titleOrientation, kPartTitle, b.axis);
    }
}

// --------------------------------------------------------------------------------------------
// Scales

// Option 30 (bit n-1 for series n, 1-31) puts series on the second values axis, axis 3; option
// 31 draws column chart series as lines (combination chart). Both for 2D area, column, line and
// scatter charts. Such series are never stacked.
bool secondAxisSupported(const ChartSpec& c) {
    return c.type == kArea || c.type == kColumn || c.type == kLine || c.type == kScatter;
}
bool onSecondAxis(const ChartSpec& c, int s) {
    return secondAxisSupported(c) && s >= 0 && s < 31 && ((uint32_t(c.option(30, 0)) >> s) & 1u);
}
bool anyOnSecondAxis(const ChartSpec& c) {
    for (int s = 0; s < c.data.seriesCount(); ++s)
        if (onSecondAxis(c, s)) return true;
    return false;
}
bool drawnAsLine(const ChartSpec& c, int s) {
    return c.type == kColumn && s >= 0 && s < 31 && ((uint32_t(c.option(31, 0)) >> s) & 1u);
}
bool stacks(const ChartSpec& c, int stacked, int s) { return stacked && !onSecondAxis(c, s) && !drawnAsLine(c, s); }

// Value range of the series on an axis set: -1 all series, 0 the main values axis, 1 the second.
void dataRange(const ChartSpec& c, int stacked, double& lo, double& hi, int axisSet = -1) {
    lo = 0;
    hi = 0;
    bool any = false;
    int nc = c.data.categoryCount(), ns = c.data.seriesCount();
    auto included = [&](int s) { return axisSet < 0 || onSecondAxis(c, s) == (axisSet == 1); };
    auto take = [&](double v) {
        if (!any) lo = hi = v;
        lo = std::min(lo, v);
        hi = std::max(hi, v);
        any = true;
    };
    // Whether any series of the set stacks (then every category counts, empty ones as 0).
    bool setStacks = false;
    for (int s = 0; s < ns; ++s) setStacks = setStacks || (included(s) && stacks(c, stacked, s));
    for (int i = 0; i < nc; ++i) {
        double pos = 0, neg = 0;
        for (int s = 0; s < ns; ++s) {
            if (!included(s) || !c.data.has(s, i)) continue;
            double v = c.data.value(s, i);
            if (stacks(c, stacked, s)) {
                (v >= 0 ? pos : neg) += v;
            } else {
                take(v);
            }
        }
        if (stacked == 1 && setStacks) take(neg), take(pos);
    }
    if (stacked == 2 && (setStacks || !any)) {
        // Stacked proportional: 0-100 percent, widened by any series drawn on their own.
        lo = any ? std::min(lo, 0.0) : 0;
        hi = any ? std::max(hi, 100.0) : 100;
    }
}

// Option 21: a logarithmic values axis, for the 2D charts that have one.
bool logValues(const ChartSpec& c) {
    if (c.option(21, 0) != 1) return false;
    return c.type == kArea || c.type == kColumn || c.type == kLine || c.type == kScatter || c.type == kPictureChart ||
           c.type == kXY;
}

Axis logAxis(const ChartSpec& c, int stacked, int axisIndex, int axisSet = -1) {
    Axis a;
    const auto& spec = c.axes[size_t(axisIndex)];
    double lo = 0, hi = 0, dlo, dhi;
    for (int s = 0; s < c.data.seriesCount(); ++s)
        for (int i = 0; i < c.data.categoryCount(); ++i)
            if ((axisSet < 0 || onSecondAxis(c, s) == (axisSet == 1)) && c.data.has(s, i) && c.data.value(s, i) > 0) {
                double v = c.data.value(s, i);
                lo = lo > 0 ? std::min(lo, v) : v;
                hi = std::max(hi, v);
            }
    dataRange(c, stacked, dlo, dhi, axisSet);
    if (stacked) hi = std::max(hi, dhi);
    if (!(lo > 0)) lo = 1, hi = 10;
    a.log = true;
    a.min = (spec.scale.minAuto || spec.scale.minimum <= 0) ? std::pow(10.0, std::floor(std::log10(lo))) : spec.scale.minimum;
    a.max = (spec.scale.maxAuto || spec.scale.maximum <= a.min) ? std::pow(10.0, std::ceil(std::log10(hi))) : spec.scale.maximum;
    if (a.max <= a.min) a.max = a.min * 10;
    a.major = 10;
    a.minor = spec.scale.minorAuto ? 1 : 0;
    a.reverse = spec.reverse != 0;
    return a;
}

// A linear axis over [lo, hi], with the axis' scale settings (CT SET REAL SCALE) where not automatic.
Axis scaledAxis(const AxisSpec& spec, double lo, double hi) {
    Axis a;
    double nmin, nmax, nmajor;
    niceScale(lo, hi, 6, nmin, nmax, nmajor);
    a.min = spec.scale.minAuto ? nmin : spec.scale.minimum;
    a.max = spec.scale.maxAuto ? nmax : spec.scale.maximum;
    if (a.max <= a.min) a.max = a.min + 1;
    a.major = spec.scale.majorAuto ? nmajor : spec.scale.major;
    if (!(a.major > 0) || (a.max - a.min) / a.major > 200) a.major = nmajor;
    a.minor = spec.scale.minorAuto ? a.major / 5 : spec.scale.minor;
    if (!(a.minor > 0) || (a.max - a.min) / a.minor > 1000) a.minor = 0;
    a.reverse = spec.reverse != 0;
    return a;
}

// axisIndex 2: the values axis, from the series not on the second axis; 3: the second values axis
// (option 30), from its own series, never stacked, logarithmic with option 22.
Axis valueAxis(const ChartSpec& c, int stacked, bool includeZero, int axisIndex = 2) {
    int axisSet = axisIndex == 3 ? 1 : (anyOnSecondAxis(c) ? 0 : -1);
    if (axisIndex == 3) stacked = 0;
    bool log = axisIndex == 3 ? c.option(22, 0) == 1 : (axisIndex == 2 && logValues(c));
    if (log) return logAxis(c, stacked, axisIndex, axisSet);
    Axis a;
    const auto& spec = c.axes[size_t(axisIndex)];
    double lo, hi;
    dataRange(c, stacked, lo, hi, axisSet);
    if (includeZero) {
        lo = std::min(lo, 0.0);
        hi = std::max(hi, 0.0);
    }
    a = scaledAxis(spec, lo, hi);
    a.isDate = c.data.valuesAreDates;
    return a;
}

Axis xAxisNumeric(const ChartSpec& c) {
    Axis a;
    const auto& spec = c.axes[0];
    double lo = 0, hi = 1;
    bool any = false;
    for (size_t i = 0; i < c.data.categoryValues.size(); ++i) {
        double v = c.data.categoryValues[i];
        if (!any) lo = hi = v;
        lo = std::min(lo, v);
        hi = std::max(hi, v);
        any = true;
    }
    if (!any) {
        lo = 1;
        hi = std::max(1, c.data.categoryCount());
    }
    a.isDate = c.data.categoryKind == ChartData::Kind::Date;
    if (a.isDate) {
        const auto& d = spec.dateScale;
        a.min = d.minAuto ? lo : d.minimum;
        a.max = d.maxAuto ? hi : d.maximum;
        if (a.max <= a.min) a.max = a.min + 1;
        double nmin, nmax, nmajor;
        niceScale(a.min, a.max, 6, nmin, nmax, nmajor);
        double unit = d.majorType == 2 ? 30.4375 : d.majorType == 3 ? 365.25 : d.majorType == 4 ? 7 : 1;
        a.major = d.majorAuto ? std::max(1.0, nmajor) : std::max(1.0, d.majorIncrement * unit);
        a.minor = 0;
    } else {
        double nmin, nmax, nmajor;
        niceScale(lo, hi, 6, nmin, nmax, nmajor);
        a.min = spec.scale.minAuto ? nmin : spec.scale.minimum;
        a.max = spec.scale.maxAuto ? nmax : spec.scale.maximum;
        if (a.max <= a.min) a.max = a.min + 1;
        a.major = spec.scale.majorAuto ? nmajor : spec.scale.major;
        if (!(a.major > 0) || (a.max - a.min) / a.major > 200) a.major = nmajor;
        a.minor = spec.scale.minorAuto ? a.major / 5 : spec.scale.minor;
        if (!(a.minor > 0) || (a.max - a.min) / a.minor > 1000) a.minor = 0;
    }
    a.reverse = spec.reverse != 0;
    return a;
}

double categoryX(const ChartSpec& c, int i) {
    if (size_t(i) < c.data.categoryValues.size() && c.data.categoryKind != ChartData::Kind::Text)
        return c.data.categoryValues[size_t(i)];
    return double(i + 1);
}

void tickMark(Ctx& x, Point p, bool horizontalAxis, int kind, double len, const LineStyle& ls, int axis) {
    if (kind <= 0) return;
    double in = (kind == 1 || kind == 3) ? len : 0, out = (kind == 2 || kind == 3) ? len : 0;
    if (horizontalAxis) x.scene.add(lineOp({p.x, p.y - in}, {p.x, p.y + out}, ls, x.id, kPartAxis, axis));
    else x.scene.add(lineOp({p.x - out, p.y}, {p.x + in, p.y}, ls, x.id, kPartAxis, axis));
}

void axisLabel(Ctx& x, const std::string& text, const AxisSpec& s, bool axisHorizontal, double edge, double along,
               int index, double slot, int axis);
double labelEdge(const Rect& plot, const AxisSpec& s, bool axisHorizontal, bool second = false);

// Value (numeric) axis along the plot edge. `vertical` means the axis runs vertically.
void drawValueAxis(Ctx& x, const Axis& a, bool vertical, int axisIndex, double crossAt, bool grid = true) {
    const auto& spec = x.c.axes[size_t(axisIndex)];
    const Rect& p = x.plot;
    if (grid && spec.minorGrid && a.minor > 0)
        for (double v : ticks(a, a.minor)) {
            if (vertical) { double y = a.map(v, p.b, p.t); x.scene.add(lineOp({p.l, y}, {p.r, y}, spec.minorGridLine, x.id, kPartMinorGrid, axisIndex)); }
            else { double xx = a.map(v, p.l, p.r); x.scene.add(lineOp({xx, p.t}, {xx, p.b}, spec.minorGridLine, x.id, kPartMinorGrid, axisIndex)); }
        }
    if (grid && spec.majorGrid)
        for (double v : ticks(a, a.major)) {
            if (vertical) { double y = a.map(v, p.b, p.t); x.scene.add(lineOp({p.l, y}, {p.r, y}, spec.majorGridLine, x.id, kPartMajorGrid, axisIndex)); }
            else { double xx = a.map(v, p.l, p.r); x.scene.add(lineOp({xx, p.t}, {xx, p.b}, spec.majorGridLine, x.id, kPartMajorGrid, axisIndex)); }
        }
    // Axis line
    if (vertical) x.scene.add(lineOp({crossAt, p.t}, {crossAt, p.b}, spec.line, x.id, kPartAxis, axisIndex));
    else x.scene.add(lineOp({p.l, crossAt}, {p.r, crossAt}, spec.line, x.id, kPartAxis, axisIndex));
    // On the far side (the second axis) outside is the other way: swap inside and outside ticks.
    auto side = [&](int kind) { return axisIndex == 3 && (kind == 1 || kind == 2) ? 3 - kind : kind; };
    if (a.minor > 0)
        for (double v : ticks(a, a.minor)) {
            Point pt = vertical ? Point{crossAt, a.map(v, p.b, p.t)} : Point{a.map(v, p.l, p.r), crossAt};
            tickMark(x, pt, !vertical, side(spec.minorTick), 2.5, spec.line, axisIndex);
        }
    // Room along the axis between two labels (for Wrap around).
    double next = a.log ? a.min * 10 : a.min + a.major;  // one major step further
    double slot = a.major > 0 ? std::fabs(vertical ? a.map(next, p.b, p.t) - a.map(a.min, p.b, p.t)
                                                   : a.map(next, p.l, p.r) - a.map(a.min, p.l, p.r))
                              : 0;
    double edge = labelEdge(p, spec, !vertical, axisIndex == 3);
    int index = 0;
    for (double v : ticks(a, a.major)) {
        Point pt = vertical ? Point{crossAt, a.map(v, p.b, p.t)} : Point{a.map(v, p.l, p.r), crossAt};
        tickMark(x, pt, !vertical, side(spec.majorTick), 4, spec.line, axisIndex);
        if (spec.labelPosition == 0) continue;
        std::string label = a.isDate ? formatDate(v, spec.labelFormat) : formatNumber(v, spec.labelFormat);
        axisLabel(x, label, spec, !vertical, edge, vertical ? pt.y : pt.x, index++, slot, axisIndex);
    }
}

double maxLabelExtent(Ctx& x, const std::vector<std::string>& labels, const TextStyle& st, int orientation, bool horizontal) {
    double e = 0;
    for (const auto& s : labels) e = std::max(e, orientedExtent(x, s, st, orientation, horizontal));
    return e;
}

std::vector<std::string> valueTickLabels(const Axis& a, const AxisSpec& spec) {
    std::vector<std::string> out;
    for (double v : ticks(a, a.major))
        out.push_back(a.isDate ? formatDate(v, spec.labelFormat) : formatNumber(v, spec.labelFormat));
    return out;
}

// --------------------------------------------------------------------------------------------
// Axis labels (CT SET LABEL ATTRIBUTES): side, orientation and display frequency

constexpr int kLabelStaggered = 4, kLabelWrap = 5;

// Top and Bottom apply to a horizontal axis, Left and Right to a vertical one (the legacy Axis
// dialog disables the other pair); otherwise labels keep the default side, below or left.
// The second values axis (3) sits on the far side: its labels stay there unless placed near.
bool labelsFar(const AxisSpec& s, bool axisHorizontal, bool second = false) {
    if (second) return !(axisHorizontal ? s.labelPosition == 3 : s.labelPosition == 2);
    return axisHorizontal ? s.labelPosition == 1 : s.labelPosition == 4;
}

// Staggered and Wrap around lay labels out along a horizontal axis; elsewhere they draw Normal.
int labelOrientation(const AxisSpec& s, bool axisHorizontal) {
    int o = s.labelOrientation;
    if (o < 0 || o > kLabelWrap) return 0;
    if ((o == kLabelStaggered || o == kLabelWrap) && !axisHorizontal) return 0;
    return o;
}

std::vector<std::string> labelLines(Ctx& x, const std::string& text, const AxisSpec& s, double slot) {
    return wrapText(text, std::max(8.0, slot - 4), s.labelText, x.m);
}

// The room labels take across their axis: height below or above a horizontal axis, width beside
// a vertical one. `slot` is the room along the axis for one label (Wrap around).
double labelDepth(Ctx& x, const std::vector<std::string>& labels, const AxisSpec& s, bool axisHorizontal, double slot) {
    if (labels.empty()) return 0;
    int o = labelOrientation(s, axisHorizontal);
    double lh = x.m.lineHeight(s.labelText);
    if (o == kLabelStaggered) return lh * (labels.size() > 1 ? 2 : 1);
    if (o == kLabelWrap) {
        size_t lines = 1;
        for (const auto& t : labels) lines = std::max(lines, labelLines(x, t, s, slot).size());
        return lh * double(lines);
    }
    return maxLabelExtent(x, labels, s.labelText, o, axisHorizontal);
}

// Category and series axes show one label in `labelFrequency` (1-255; 0 means 1). -1 picks the
// smallest step at which the labels along the axis do not overlap.
int labelStep(Ctx& x, const std::vector<std::string>& labels, const AxisSpec& s, bool axisHorizontal, double slot) {
    int f = s.labelFrequency;
    if (f >= 1) return std::min(f, 255);
    if (f != -1 || slot <= 0) return 1;
    int o = labelOrientation(s, axisHorizontal);
    double lh = x.m.lineHeight(s.labelText), need = 0;
    for (const auto& t : labels) {
        double along;
        if (o == kLabelWrap) along = slot;
        else if (axisHorizontal) along = (o == 1 || o == 2 || o == 3) ? lh : x.m.width(t, s.labelText);
        else along = (o == 2 || o == 3) ? x.m.width(t, s.labelText) : lh * (o == 1 ? double(utf8Length(t)) : 1.0);
        need = std::max(need, along + 4);
    }
    if (o == kLabelStaggered) need /= 2;  // neighbours alternate rows
    return std::clamp(int(std::ceil(need / slot)), 1, 255);
}

// The last label is always shown.
bool showLabel(int i, int count, int step) { return step <= 1 || i % step == 0 || i == count - 1; }

// Draws label `index` of an axis at `along` (x for a horizontal axis, y for a vertical one),
// against the plot edge `edge` on the labels' side.
void axisLabel(Ctx& x, const std::string& text, const AxisSpec& s, bool axisHorizontal, double edge, double along,
               int index, double slot, int axis) {
    bool far = labelsFar(s, axisHorizontal, axis == 3);
    int o = labelOrientation(s, axisHorizontal);
    if (!axisHorizontal) {
        orientedText(x, text, s.labelText, {far ? edge + 6 : edge - 6, along}, o, kPartLabel, axis, far ? 0 : 2, 1);
        return;
    }
    double lh = x.m.lineHeight(s.labelText);
    double y = far ? edge - 4 : edge + 4, dir = far ? -1 : 1;
    int va = far ? 2 : 0;
    if (o == kLabelStaggered) {
        orientedText(x, text, s.labelText, {along, y + dir * lh * double(index % 2)}, 0, kPartLabel, axis, 1, va);
    } else if (o == kLabelWrap) {
        auto lines = labelLines(x, text, s, slot);
        // Lines read top to bottom on either side; above the axis the last line is nearest it.
        for (size_t k = 0; k < lines.size(); ++k) {
            double row = far ? -double(lines.size() - 1 - k) : double(k);
            orientedText(x, lines[k], s.labelText, {along, y + row * lh}, 0, kPartLabel, axis, 1, va);
        }
    } else {
        orientedText(x, text, s.labelText, {along, y}, o, kPartLabel, axis, 1, va);
    }
}

// Space reserved on the label side of the plot.
void reserveLabels(Rect& plot, const AxisSpec& s, bool axisHorizontal, double depth, bool second = false) {
    if (depth <= 0) return;
    bool far = labelsFar(s, axisHorizontal, second);
    if (axisHorizontal) (far ? plot.t += depth : plot.b -= depth);
    else (far ? plot.r -= depth : plot.l += depth);
}

double labelEdge(const Rect& plot, const AxisSpec& s, bool axisHorizontal, bool second) {
    bool far = labelsFar(s, axisHorizontal, second);
    return axisHorizontal ? (far ? plot.t : plot.b) : (far ? plot.r : plot.l);
}

// --------------------------------------------------------------------------------------------
// Value labels for data points

std::string dataLabel(const ChartSpec& c, int s, int i) {
    double v = c.data.value(s, i);
    double total = 0;
    if (c.type == kPie) {
        for (int k = 0; k < c.data.categoryCount(); ++k)
            if (c.data.has(s, k)) total += std::fabs(c.data.value(s, k));
    } else {
        for (int k = 0; k < c.data.seriesCount(); ++k)
            if (c.data.has(k, i)) total += std::fabs(c.data.value(k, i));
    }
    std::string value = c.data.valuesAreDates ? formatDate(v, c.values.format) : formatNumber(v, c.values.format);
    std::string pct = formatNumber(total != 0 ? std::fabs(v) / total : 0, "0%");
    std::string cat = categoryName(c, i);
    switch (c.values.display) {
        case 2: return pct;
        case 3: return cat;
        case 4: return value + " (" + pct + ")";
        case 5: return cat + " (" + pct + ")";
        default: return value;
    }
}

void pointLabel(Ctx& x, int s, int i, const Rect& bar, bool vertical) {
    int pos = x.c.values.position;
    if (pos <= 0) return;
    const TextStyle& st = seriesStyle(x.c, s).valueText;
    std::string text = dataLabel(x.c, s, i);
    double lh = x.m.lineHeight(st);
    Point at{(bar.l + bar.r) / 2, (bar.t + bar.b) / 2};
    int va = 1;
    if (vertical) {
        switch (pos) {
            case 1: at.y = bar.t - 2; va = 2; break;
            case 2: at.y = bar.b + 2; va = 0; break;
            case 3: at.y = bar.t + 2; va = 0; break;
            case 5: at.y = bar.b - 2; va = 2; break;
            case 8: at.x = bar.l - 2; break;
            case 9: at.x = bar.r + 2; break;
            case 10: at.y = bar.b + lh; break;
            default: break;
        }
    } else {
        switch (pos) {
            case 1: at.x = bar.r + 2 + x.m.width(text, st) / 2; break;
            case 2: at.x = bar.l - 2 - x.m.width(text, st) / 2; break;
            case 3: at.x = bar.r - 2 - x.m.width(text, st) / 2; break;
            case 5: at.x = bar.l + 2 + x.m.width(text, st) / 2; break;
            default: break;
        }
    }
    orientedText(x, text, st, at, x.c.values.orientation, kPartValueLabels, (s + 1) * 100, 1, va);
}

// --------------------------------------------------------------------------------------------
// Extension options shared by the 2D charts (docs/chart-extensions.md)

// Option 23: 0 straight, 1 smooth, 2 step. Points run along x (or along y when alongY). Smooth is
// a monotone cubic (Fritsch-Carlson): it passes through every point and never overshoots them.
// Step changes value halfway between neighbours. Points that do not run one way stay straight.
std::vector<Point> shapedLine(const std::vector<Point>& pts, int shape, bool alongY) {
    if ((shape != 1 && shape != 2) || pts.size() < 2) return pts;
    auto A = [&](Point p) { return alongY ? p.y : p.x; };
    auto B = [&](Point p) { return alongY ? p.x : p.y; };
    auto P = [&](double a, double b) { return alongY ? Point{b, a} : Point{a, b}; };
    std::vector<Point> out;
    if (shape == 2) {
        out.push_back(pts[0]);
        for (size_t k = 0; k + 1 < pts.size(); ++k) {
            double mid = (A(pts[k]) + A(pts[k + 1])) / 2;
            out.push_back(P(mid, B(pts[k])));
            out.push_back(P(mid, B(pts[k + 1])));
        }
        out.push_back(pts.back());
        return out;
    }
    size_t n = pts.size();
    bool increasing = A(pts[1]) > A(pts[0]);
    for (size_t k = 0; k + 1 < n; ++k)
        if ((A(pts[k + 1]) > A(pts[k])) != increasing || A(pts[k + 1]) == A(pts[k])) return pts;
    std::vector<double> a(n), b(n), d(n - 1), m(n);
    for (size_t k = 0; k < n; ++k) a[k] = A(pts[k]), b[k] = B(pts[k]);
    for (size_t k = 0; k + 1 < n; ++k) d[k] = (b[k + 1] - b[k]) / (a[k + 1] - a[k]);
    m[0] = d[0];
    m[n - 1] = d[n - 2];
    for (size_t k = 1; k + 1 < n; ++k) m[k] = (d[k - 1] * d[k] <= 0) ? 0 : (d[k - 1] + d[k]) / 2;
    for (size_t k = 0; k + 1 < n; ++k) {
        if (d[k] == 0) {
            m[k] = m[k + 1] = 0;
            continue;
        }
        double alpha = m[k] / d[k], beta = m[k + 1] / d[k], sq = alpha * alpha + beta * beta;
        if (sq > 9) {
            double tau = 3 / std::sqrt(sq);
            m[k] = tau * alpha * d[k];
            m[k + 1] = tau * beta * d[k];
        }
    }
    for (size_t k = 0; k + 1 < n; ++k) {
        double h = a[k + 1] - a[k];
        for (int j = 0; j < 16; ++j) {
            double t = j / 16.0, t2 = t * t, t3 = t2 * t;
            double v = (2 * t3 - 3 * t2 + 1) * b[k] + (t3 - 2 * t2 + t) * h * m[k] + (-2 * t3 + 3 * t2) * b[k + 1] +
                       (t3 - t2) * h * m[k + 1];
            out.push_back(P(a[k] + h * t, v));
        }
    }
    out.push_back(pts.back());
    return out;
}

// Option 24: 2 circle, 3 square, 4 diamond, 5 triangle.
void marker(Ctx& x, Point p, double r, int style, Color color, int32_t spec) {
    FillStyle mf{kPatternSolid, color};
    switch (style) {
        case 2: {
            DrawOp o = rectOp({p.x - r, p.y - r, p.x + r, p.y + r}, &mf, nullptr, x.id, kPartSeries, spec);
            o.kind = DrawOp::Kind::Oval;
            x.scene.add(o);
            break;
        }
        case 4: x.scene.add(polyOp({{p.x, p.y - r * 1.3}, {p.x + r * 1.3, p.y}, {p.x, p.y + r * 1.3}, {p.x - r * 1.3, p.y}}, true, &mf, nullptr, x.id, kPartSeries, spec)); break;
        case 5: x.scene.add(polyOp({{p.x, p.y - r * 1.3}, {p.x + r * 1.2, p.y + r * 0.9}, {p.x - r * 1.2, p.y + r * 0.9}}, true, &mf, nullptr, x.id, kPartSeries, spec)); break;
        default: x.scene.add(rectOp({p.x - r, p.y - r, p.x + r, p.y + r}, &mf, nullptr, x.id, kPartSeries, spec)); break;
    }
}

// Options 25 and 26: a trend line per series (part 10), 1 linear regression or 2 moving average
// over `period` categories, from the series' own values (not stacked sums). `at` gives the point
// of a value at a category position (fractional for the regression's ends).
template <class AxisOf, class At>
void trendLines(Ctx& x, AxisOf axisOf, At at) {
    const ChartSpec& c = x.c;
    int kind = c.option(25, 0);
    if (kind != 1 && kind != 2) return;
    int period = c.option(26, 0) == 0 ? 3 : std::clamp(c.option(26, 0), 2, 100);  // 0: the default, 3
    for (int s = 0; s < x.ns; ++s) {
        const Axis& va = axisOf(s);
        const LineStyle& style = seriesStyle(c, s).trend;
        std::vector<Point> line;
        if (kind == 1) {
            double sx = 0, sy = 0, sxx = 0, sxy = 0;
            int n = 0, first = -1, last = -1;
            for (int i = 0; i < x.nc; ++i) {
                if (!c.data.has(s, i) || !va.plottable(c.data.value(s, i))) continue;
                double v = va.log ? std::log10(c.data.value(s, i)) : c.data.value(s, i);
                sx += i, sy += v, sxx += double(i) * i, sxy += i * v, ++n;
                if (first < 0) first = i;
                last = i;
            }
            double denom = n * sxx - sx * sx;
            if (n < 2 || std::fabs(denom) < 1e-12) continue;
            double slope = (n * sxy - sx * sy) / denom, icpt = (sy - slope * sx) / n;
            for (int k = 0; k <= 24; ++k) {
                double i = first + (last - first) * k / 24.0, v = icpt + slope * i;
                line.push_back(at(s, i, va.log ? std::pow(10.0, v) : v));
            }
        } else {
            for (int i = period - 1; i < x.nc; ++i) {
                double sum = 0;
                bool complete = true;
                for (int j = i - period + 1; j <= i; ++j) {
                    if (!c.data.has(s, j)) complete = false;
                    else sum += c.data.value(s, j);
                }
                if (!complete) {
                    if (line.size() >= 2) x.scene.add(polyOp(line, false, nullptr, &style, x.id, kPartTrend, (s + 1) * 100));
                    line.clear();
                    continue;
                }
                double avg = sum / period;
                if (va.plottable(avg)) line.push_back(at(s, double(i), avg));
            }
        }
        if (line.size() >= 2) x.scene.add(polyOp(line, false, nullptr, &style, x.id, kPartTrend, (s + 1) * 100));
    }
}

// --------------------------------------------------------------------------------------------
// 2D category charts: area, column, picture, line, scatter

void layoutCategoryChart(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    bool horizontal = c.option(1, 0) == 1;
    int stacked = c.option(2, 0);
    if (c.type == kXY || c.type == kPolar || c.type == kPie) stacked = 0;
    bool includeZero = c.type == kColumn || c.type == kArea || c.type == kPictureChart;
    Axis va = valueAxis(c, stacked, includeZero);
    // Option 30: the series on the second values axis (axis 3) are measured on their own scale.
    bool second = anyOnSecondAxis(c);
    Axis va2 = second ? valueAxis(c, stacked, includeZero, 3) : va;
    const auto& catSpec = c.axes[0];
    const auto& valSpec = c.axes[2];
    const auto& secSpec = c.axes[3];

    std::vector<std::string> catLabels;
    for (int i = 0; i < x.nc; ++i) catLabels.push_back(categoryName(c, i));
    auto valLabels = valueTickLabels(va, valSpec);
    // The category axis runs horizontally unless the chart is horizontal; values run across it.
    bool catAlongX = !horizontal, valAlongX = horizontal;
    int n0 = std::max(1, x.nc);
    double catSlotEstimate = (catAlongX ? avail.width() : avail.height()) / n0;
    double valSlotEstimate = (valAlongX ? avail.width() : avail.height()) / std::max<size_t>(1, valLabels.size());
    double catExtent = catSpec.labelPosition ? labelDepth(x, catLabels, catSpec, catAlongX, catSlotEstimate) + 6 : 0;
    double valExtent = valSpec.labelPosition ? labelDepth(x, valLabels, valSpec, valAlongX, valSlotEstimate) + 8 : 0;
    double secExtent = 0;
    if (second && secSpec.labelPosition) {
        auto secLabels = valueTickLabels(va2, secSpec);
        double secSlot = (valAlongX ? avail.width() : avail.height()) / std::max<size_t>(1, secLabels.size());
        secExtent = labelDepth(x, secLabels, secSpec, valAlongX, secSlot) + 8;
    }
    double depthH = c.depthH, depthV = c.depthV;
    Rect plot = avail;
    reserveLabels(plot, catSpec, catAlongX, catExtent);
    reserveLabels(plot, valSpec, valAlongX, valExtent);
    reserveLabels(plot, secSpec, valAlongX, secExtent, true);
    plot.r -= std::max(0.0, depthH);
    plot.t += std::max(0.0, depthV);
    plot.r = std::max(plot.r, plot.l + 10);
    plot.b = std::max(plot.b, plot.t + 10);
    if (c.customPlot) plot = c.plotRect.offset(x.bounds.l, x.bounds.t);
    x.plot = plot;

    x.scene.add(rectOp(plot, &c.plotFill, &c.plotLine, x.id, kPartPlot, 0));

    // Value axis (with grid). In horizontal orientation values run along x.
    double zeroPos = horizontal ? va.map(std::clamp(0.0, va.min, va.max), plot.l, plot.r)
                                : va.map(std::clamp(0.0, va.min, va.max), plot.b, plot.t);
    if (horizontal) drawValueAxis(x, va, false, 2, plot.b);
    else drawValueAxis(x, va, true, 2, plot.l);
    // The second values axis on the far side: right, or top for a horizontal chart.
    if (second) drawValueAxis(x, va2, !horizontal, 3, horizontal ? plot.t : plot.r);

    // Category axis
    int n = std::max(1, x.nc);
    double slot = (horizontal ? plot.height() : plot.width()) / n;
    auto slotStart = [&](int i) {
        int k = catSpec.reverse ? n - 1 - i : i;
        return horizontal ? plot.b - slot * (k + 1) : plot.l + slot * k;
    };
    double catLine = includeZero ? zeroPos : (horizontal ? plot.l : plot.b);
    if (catSpec.location != 0) {
        Axis ca = va;
        catLine = horizontal ? ca.map(catSpec.location, plot.l, plot.r) : ca.map(catSpec.location, plot.b, plot.t);
    }
    if (catSpec.majorGrid)
        for (int i = 0; i <= n; ++i) {
            double p = horizontal ? plot.b - slot * i : plot.l + slot * i;
            if (horizontal) x.scene.add(lineOp({plot.l, p}, {plot.r, p}, catSpec.majorGridLine, x.id, kPartMajorGrid, 0));
            else x.scene.add(lineOp({p, plot.t}, {p, plot.b}, catSpec.majorGridLine, x.id, kPartMajorGrid, 0));
        }
    if (horizontal) x.scene.add(lineOp({catLine, plot.t}, {catLine, plot.b}, catSpec.line, x.id, kPartAxis, 0));
    else x.scene.add(lineOp({plot.l, catLine}, {plot.r, catLine}, catSpec.line, x.id, kPartAxis, 0));
    int catStep = labelStep(x, catLabels, catSpec, catAlongX, slot);
    double catEdge = labelEdge(plot, catSpec, catAlongX);
    for (int i = 0; i < n; ++i) {
        double s0 = slotStart(i);
        double mid = s0 + slot / 2;
        Point tick = horizontal ? Point{catLine, s0} : Point{s0, catLine};
        tickMark(x, tick, !horizontal, catSpec.majorTick, 4, catSpec.line, 0);
        if (catSpec.labelPosition && i < x.nc && showLabel(i, x.nc, catStep))
            axisLabel(x, catLabels[size_t(i)], catSpec, catAlongX, catEdge, mid, i / catStep, slot, 0);
    }

    const Axis* cur = &va;  // the axis of the series being drawn
    auto axisOf = [&](int s) -> const Axis& { return onSecondAxis(c, s) ? va2 : va; };
    auto valPos = [&](double v) { return horizontal ? cur->map(v, plot.l, plot.r) : cur->map(v, plot.b, plot.t); };
    auto catMid = [&](int i) { return slotStart(i) + slot / 2; };
    auto pt = [&](int i, double v) { return horizontal ? Point{valPos(v), catMid(i)} : Point{catMid(i), valPos(v)}; };

    // Stacking helpers
    std::vector<double> posBase(size_t(x.nc), 0), negBase(size_t(x.nc), 0), totals(size_t(x.nc), 0);
    for (int i = 0; i < x.nc; ++i)
        for (int s = 0; s < x.ns; ++s)
            if (stacks(c, stacked, s) && c.data.has(s, i)) totals[size_t(i)] += std::fabs(c.data.value(s, i));
    auto stackedValue = [&](int s, int i, double& base) {
        double v = c.data.has(s, i) ? c.data.value(s, i) : 0;
        if (stacked == 2 && totals[size_t(i)] != 0) v = v / totals[size_t(i)] * 100;
        double& b = v >= 0 ? posBase[size_t(i)] : negBase[size_t(i)];
        base = b;
        b += v;
        return base + v;
    };

    // Lines and points of one series (line and scatter charts, and the line series of a
    // combination chart, option 31). Option 23 shapes the line, option 24 chooses markers.
    int shape = c.option(23, 0);
    auto lineSeries = [&](int s, bool lines, bool markers, int markerShape) {
        cur = &axisOf(s);
        const SeriesStyle& st = seriesStyle(c, s);
        std::vector<Point> run, points;
        auto flush = [&]() {
            if (run.size() >= 2 && lines)
                x.scene.add(polyOp(shapedLine(run, shape, horizontal), false, nullptr, &st.line, x.id, kPartSeries, (s + 1) * 100 + 1));
            run.clear();
        };
        for (int i = 0; i < x.nc; ++i) {
            if (!c.data.has(s, i) || !cur->plottable(c.data.value(s, i))) {
                flush();
                continue;
            }
            double base = 0;
            double v = stacks(c, stacked, s) ? stackedValue(s, i, base) : c.data.value(s, i);
            Point p = pt(i, v);
            run.push_back(p);
            points.push_back(p);
        }
        flush();
        if (markers) {
            double r = std::max(2.5, st.line.width * 1.8);
            for (auto p : points) marker(x, p, r, markerShape, st.line.color, (s + 1) * 100 + 1);
        }
        for (int i = 0, k = 0; i < x.nc; ++i)
            if (c.data.has(s, i) && cur->plottable(c.data.value(s, i))) {
                Point p = points[size_t(k++)];
                pointLabel(x, s, i, Rect{p.x, p.y, p.x, p.y}, !horizontal);
            }
    };
    int markerStyle = c.option(24, 0);

    if (c.type == kColumn || c.type == kPictureChart) {
        double overlap = std::clamp(c.option(3, 0), 0, 100) / 100.0;
        double gap = std::clamp(c.option(4, 30), 0, 100) / 100.0;
        double groupWidth = slot / (1 + gap);
        // Bar positions: stacked series share one; series drawn on their own (second axis) get
        // one each; series drawn as lines (option 31) get none.
        std::vector<int> barIndex(size_t(std::max(0, x.ns)), -1);
        int bars = 0;
        bool stackSlot = false;
        for (int s = 0; s < x.ns; ++s) {
            if (drawnAsLine(c, s)) continue;
            if (stacks(c, stacked, s)) {
                if (!stackSlot) stackSlot = true, ++bars;
                barIndex[size_t(s)] = 0;
            } else {
                barIndex[size_t(s)] = bars++;
            }
        }
        if (stackSlot)  // the stacked slot comes first
            for (int s = 0, k = 1; s < x.ns; ++s)
                if (barIndex[size_t(s)] >= 0 && !stacks(c, stacked, s)) barIndex[size_t(s)] = k++;
        bars = std::max(1, bars);
        double barWidth = groupWidth / (bars - (bars - 1) * overlap);
        for (int s = 0; s < x.ns; ++s) {
            if (barIndex[size_t(s)] < 0) continue;
            cur = &axisOf(s);
            const SeriesStyle& st = seriesStyle(c, s);
            for (int i = 0; i < x.nc; ++i) {
                if (!c.data.has(s, i)) continue;
                double lo, hi;
                if (stacks(c, stacked, s)) {
                    double base;
                    hi = stackedValue(s, i, base);
                    lo = base;
                } else {
                    lo = std::clamp(0.0, cur->min, cur->max);
                    hi = c.data.value(s, i);
                    if (!cur->plottable(hi)) continue;  // logarithmic axis
                }
                double offset = barIndex[size_t(s)] * barWidth * (1 - overlap);
                double a0 = slotStart(i) + (slot - groupWidth) / 2 + offset;
                Rect bar;
                if (horizontal) bar = Rect{valPos(lo), a0, valPos(hi), a0 + barWidth}.normalized();
                else bar = Rect{a0, valPos(hi), a0 + barWidth, valPos(lo)}.normalized();
                int32_t spec = (s + 1) * 100;
                if (depthH > 0 || depthV > 0) {
                    FillStyle side{st.fill.pattern, shade(st.fill.color, 0.7)};
                    FillStyle top{st.fill.pattern, tint(st.fill.color, 0.25)};
                    x.scene.add(polyOp({{bar.r, bar.t}, {bar.r + depthH, bar.t - depthV}, {bar.r + depthH, bar.b - depthV}, {bar.r, bar.b}}, true, &side, &st.line, x.id, kPartSeries, spec + 3));
                    x.scene.add(polyOp({{bar.l, bar.t}, {bar.l + depthH, bar.t - depthV}, {bar.r + depthH, bar.t - depthV}, {bar.r, bar.t}}, true, &top, &st.line, x.id, kPartSeries, spec + 4));
                }
                LineStyle border = st.line;
                border.width = std::min(border.width, 1.0);
                if (c.type == kPictureChart && !st.picture.empty()) {
                    DrawOp img;
                    img.kind = DrawOp::Kind::Image;
                    img.rect = bar;
                    img.image = std::make_shared<std::vector<uint8_t>>(st.picture);
                    img.imageMode = c.option(8, 2) == 2 || c.option(7, 1) == 2 ? 1 : 0;
                    img.object = x.id;
                    img.partType = kPartSeries;
                    img.partSpecifics = spec;
                    x.scene.add(std::move(img));
                    x.scene.add(rectOp(bar, nullptr, &border, x.id, kPartSeries, spec));
                } else {
                    DrawOp op = rectOp(bar, &st.fill, &border, x.id, kPartSeries, spec + 1);
                    double radius = std::clamp(c.option(28, 0), 0, 20);  // option 28: corner radius
                    if (radius > 0 && c.type == kColumn) {
                        op.kind = DrawOp::Kind::RoundRect;
                        op.radius = std::min({radius, bar.width() / 2, bar.height() / 2});
                    }
                    x.scene.add(op);
                }
                pointLabel(x, s, i, bar, !horizontal);
            }
        }
        // Combination chart: the series drawn as lines, over the bars (markers unless 24 = 1).
        for (int s = 0; s < x.ns; ++s)
            if (drawnAsLine(c, s)) lineSeries(s, true, markerStyle != 1, markerStyle >= 2 ? markerStyle : 3);
    } else if (c.type == kArea) {
        for (int s = 0; s < x.ns; ++s) {
            cur = &axisOf(s);
            const SeriesStyle& st = seriesStyle(c, s);
            std::vector<Point> top, bottom;
            for (int i = 0; i < x.nc; ++i) {
                double base = 0, v;
                if (stacks(c, stacked, s)) v = stackedValue(s, i, base);
                else { v = c.data.has(s, i) ? c.data.value(s, i) : 0; base = std::clamp(0.0, cur->min, cur->max); }
                top.push_back(pt(i, v));
                bottom.push_back(pt(i, base));
            }
            std::vector<Point> topEdge = shapedLine(top, shape, horizontal), bottomEdge = shapedLine(bottom, shape, horizontal);
            std::vector<Point> poly = topEdge;
            for (size_t k = bottomEdge.size(); k-- > 0;) poly.push_back(bottomEdge[k]);
            LineStyle border = st.line;
            border.width = 1;
            border.color = shade(st.fill.color, 0.7);
            if (depthH > 0 || depthV > 0) {
                FillStyle topFill{st.fill.pattern, tint(st.fill.color, 0.25)};
                for (size_t k = 0; k + 1 < top.size(); ++k)
                    x.scene.add(polyOp({top[k], top[k + 1], {top[k + 1].x + depthH, top[k + 1].y - depthV}, {top[k].x + depthH, top[k].y - depthV}}, true, &topFill, &border, x.id, kPartSeries, (s + 1) * 100 + 4));
            }
            x.scene.add(polyOp(poly, true, &st.fill, &border, x.id, kPartSeries, (s + 1) * 100 + 1));
            if (markerStyle >= 2)  // areas show markers only when asked
                for (int i = 0; i < x.nc; ++i)
                    if (c.data.has(s, i))
                        marker(x, top[size_t(i)], std::max(2.5, st.line.width * 1.8), markerStyle, shade(st.fill.color, 0.7), (s + 1) * 100 + 1);
            for (int i = 0; i < x.nc; ++i) pointLabel(x, s, i, Rect{top[size_t(i)].x, top[size_t(i)].y, top[size_t(i)].x, top[size_t(i)].y}, !horizontal);
        }
    } else {  // line, scatter
        // Option 24: 0 as legacy (scatter always, line per its option 3, squares), 1 none, 2-5 shapes.
        bool markers = markerStyle == 0 ? (c.type == kScatter || c.option(3, 1) == 1) : markerStyle >= 2;
        for (int s = 0; s < x.ns; ++s) lineSeries(s, c.type == kLine, markers, markerStyle == 0 ? 3 : markerStyle);
    }
    if (c.type != kPictureChart) {
        trendLines(x, axisOf, [&](int s, double i, double v) {
            cur = &axisOf(s);
            double k = catSpec.reverse ? (n - 1) - i : i;
            double along = horizontal ? plot.b - slot * (k + 0.5) : plot.l + slot * (k + 0.5);
            return horizontal ? Point{valPos(v), along} : Point{along, valPos(v)};
        });
    }
    (void)depthV;
}

// --------------------------------------------------------------------------------------------
// XY chart

void star(std::vector<Point>& pts, Point c, double r) {
    for (int k = 0; k < 10; ++k) {
        double a = -kPi / 2 + k * kPi / 5;
        double rr = (k % 2) ? r * 0.45 : r;
        pts.push_back({c.x + rr * std::cos(a), c.y + rr * std::sin(a)});
    }
}

void layoutXY(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    Axis xa = xAxisNumeric(c);
    Axis ya = valueAxis(c, 0, false);
    const auto& xs = c.axes[0];
    const auto& ys = c.axes[2];
    auto yLabels = valueTickLabels(ya, ys), xLabels = valueTickLabels(xa, xs);
    double ySlot = avail.height() / std::max<size_t>(1, yLabels.size());
    double xSlot = avail.width() / std::max<size_t>(1, xLabels.size());
    double valExtent = ys.labelPosition ? labelDepth(x, yLabels, ys, false, ySlot) + 8 : 0;
    double catExtent = xs.labelPosition ? labelDepth(x, xLabels, xs, true, xSlot) + 8 : 0;
    Rect plot = avail;
    reserveLabels(plot, ys, false, valExtent);
    reserveLabels(plot, xs, true, catExtent);
    plot.r -= 8;
    if (c.customPlot) plot = c.plotRect.offset(x.bounds.l, x.bounds.t);
    x.plot = plot;
    x.scene.add(rectOp(plot, &c.plotFill, &c.plotLine, x.id, kPartPlot, 0));
    double xCross = xa.map(std::clamp(0.0, xa.min, xa.max), plot.l, plot.r);
    double yCross = ya.map(std::clamp(0.0, ya.min, ya.max), plot.b, plot.t);
    if (xa.isDate || xa.min > 0 || xa.max < 0) xCross = plot.l;
    if (ya.min > 0 || ya.max < 0) yCross = plot.b;
    drawValueAxis(x, ya, true, 2, xCross);
    // X axis drawn with axis spec 0 but labels at plot bottom
    Ctx& cx = x;
    drawValueAxis(cx, xa, false, 0, yCross);
    int form = c.option(1, 1), lineType = c.option(2, 1), regression = c.option(3, 0);
    for (int s = 0; s < x.ns; ++s) {
        const SeriesStyle& st = seriesStyle(c, s);
        std::vector<Point> pts;
        double sx = 0, sy = 0, sxx = 0, sxy = 0;
        int count = 0;
        for (int i = 0; i < x.nc; ++i) {
            if (!c.data.has(s, i) || !ya.plottable(c.data.value(s, i))) continue;
            double xv = categoryX(c, i), yv = c.data.value(s, i);
            pts.push_back({xa.map(xv, plot.l, plot.r), ya.map(yv, plot.b, plot.t)});
            if (ya.log) yv = std::log10(yv);  // the regression is fitted in the axis' space
            sx += xv; sy += yv; sxx += xv * xv; sxy += xv * yv; ++count;
        }
        int32_t spec = (s + 1) * 100 + 1;
        if (lineType >= 1 && pts.size() >= 2) {
            // Option 23 shapes straight lines; arrow lines stay straight.
            DrawOp op = polyOp(lineType == 1 ? shapedLine(pts, c.option(23, 0), false) : pts, false, nullptr, &st.line, x.id,
                               kPartSeries, spec);
            x.scene.add(op);
            if (lineType == 2)
                for (size_t k = 1; k < pts.size(); ++k) {
                    DrawOp seg = lineOp(pts[k - 1], pts[k], st.line, x.id, kPartSeries, spec);
                    seg.arrow = 2;
                    x.scene.add(seg);
                }
        }
        double r = std::max(2.5, st.line.width * 1.8);
        FillStyle mf{kPatternSolid, st.line.color};
        for (auto p : pts) {
            if (form == 1) {
                DrawOp o = rectOp({p.x - r, p.y - r, p.x + r, p.y + r}, &mf, nullptr, x.id, kPartSeries, spec);
                o.kind = DrawOp::Kind::Oval;
                x.scene.add(o);
            } else if (form == 2) {
                x.scene.add(rectOp({p.x - r, p.y - r, p.x + r, p.y + r}, &mf, nullptr, x.id, kPartSeries, spec));
            } else if (form == 3) {
                std::vector<Point> sp;
                star(sp, p, r * 1.6);
                x.scene.add(polyOp(sp, true, &mf, nullptr, x.id, kPartSeries, spec));
            }
        }
        if (regression && count >= 2) {
            double denom = count * sxx - sx * sx;
            if (std::fabs(denom) > 1e-12) {
                double slope = (count * sxy - sx * sy) / denom, icpt = (sy - slope * sx) / count;
                LineStyle rl = st.line;
                rl.pattern = 7;
                rl.width = std::max(1.0, rl.width * 0.75);
                std::vector<Point> fit;
                for (int k = 0; k <= 24; ++k) {
                    double xv = xa.min + (xa.max - xa.min) * k / 24, yv = icpt + slope * xv;
                    fit.push_back({xa.map(xv, plot.l, plot.r), ya.map(ya.log ? std::pow(10.0, yv) : yv, plot.b, plot.t)});
                }
                x.scene.add(polyOp(fit, false, nullptr, &rl, x.id, kPartSeries, spec));
            }
        }
    }
}

// --------------------------------------------------------------------------------------------
// Extension types drawn over categories (waterfall, stock): one label per slot along one axis,
// values across it. The frame draws the plot, both axes, grid lines and category labels.

struct CategoryFrame {
    Axis va;
    bool horizontal = false, reverse = false;
    int n = 1;
    double slot = 0;
    Rect plot;
    double start(int i) const {
        int k = reverse ? n - 1 - i : i;
        return horizontal ? plot.b - slot * (k + 1) : plot.l + slot * k;
    }
    double mid(int i) const { return start(i) + slot / 2; }
    double pos(double v) const { return horizontal ? va.map(v, plot.l, plot.r) : va.map(v, plot.b, plot.t); }
    Point at(double along, double v) const { return horizontal ? Point{pos(v), along} : Point{along, pos(v)}; }
    // The rectangle across [a0, a1] along the category axis, from value lo to hi.
    Rect bar(double a0, double a1, double lo, double hi) const {
        return horizontal ? Rect{pos(lo), a0, pos(hi), a1}.normalized() : Rect{a0, pos(hi), a1, pos(lo)}.normalized();
    }
};

CategoryFrame categoryFrame(Ctx& x, Rect avail, const std::vector<std::string>& labels, const Axis& va, bool horizontal) {
    const ChartSpec& c = x.c;
    const auto& catSpec = c.axes[0];
    const auto& valSpec = c.axes[2];
    CategoryFrame f;
    f.va = va;
    f.horizontal = horizontal;
    f.reverse = catSpec.reverse != 0;
    f.n = std::max<int>(1, int(labels.size()));
    auto valLabels = valueTickLabels(va, valSpec);
    bool catAlongX = !horizontal, valAlongX = horizontal;
    double catSlot = (catAlongX ? avail.width() : avail.height()) / f.n;
    double valSlot = (valAlongX ? avail.width() : avail.height()) / std::max<size_t>(1, valLabels.size());
    double catExtent = catSpec.labelPosition ? labelDepth(x, labels, catSpec, catAlongX, catSlot) + 6 : 0;
    double valExtent = valSpec.labelPosition ? labelDepth(x, valLabels, valSpec, valAlongX, valSlot) + 8 : 0;
    Rect plot = avail;
    reserveLabels(plot, catSpec, catAlongX, catExtent);
    reserveLabels(plot, valSpec, valAlongX, valExtent);
    plot.r = std::max(plot.r, plot.l + 10);
    plot.b = std::max(plot.b, plot.t + 10);
    if (c.customPlot) plot = c.plotRect.offset(x.bounds.l, x.bounds.t);
    x.plot = f.plot = plot;
    f.slot = (horizontal ? plot.height() : plot.width()) / f.n;
    x.scene.add(rectOp(plot, &c.plotFill, &c.plotLine, x.id, kPartPlot, 0));
    if (horizontal) drawValueAxis(x, va, false, 2, plot.b);
    else drawValueAxis(x, va, true, 2, plot.l);
    // The category axis crosses the values at 0 when 0 is on the scale, else along the plot edge.
    double catLine = (va.min <= 0 && va.max >= 0) ? f.pos(0) : (horizontal ? plot.l : plot.b);
    if (catSpec.majorGrid)
        for (int i = 0; i <= f.n; ++i) {
            double p = horizontal ? plot.b - f.slot * i : plot.l + f.slot * i;
            if (horizontal) x.scene.add(lineOp({plot.l, p}, {plot.r, p}, catSpec.majorGridLine, x.id, kPartMajorGrid, 0));
            else x.scene.add(lineOp({p, plot.t}, {p, plot.b}, catSpec.majorGridLine, x.id, kPartMajorGrid, 0));
        }
    if (horizontal) x.scene.add(lineOp({catLine, plot.t}, {catLine, plot.b}, catSpec.line, x.id, kPartAxis, 0));
    else x.scene.add(lineOp({plot.l, catLine}, {plot.r, catLine}, catSpec.line, x.id, kPartAxis, 0));
    int step = labelStep(x, labels, catSpec, catAlongX, f.slot);
    double edge = labelEdge(plot, catSpec, catAlongX);
    for (int i = 0; i < f.n; ++i) {
        double s0 = f.start(i);
        tickMark(x, horizontal ? Point{catLine, s0} : Point{s0, catLine}, !horizontal, catSpec.majorTick, 4, catSpec.line, 0);
        if (catSpec.labelPosition && i < int(labels.size()) && showLabel(i, int(labels.size()), step))
            axisLabel(x, labels[size_t(i)], catSpec, catAlongX, edge, f.mid(i), i / step, f.slot, 0);
    }
    return f;
}

// A bar, with option 28's rounded corners.
void barOp(Ctx& x, const Rect& r, const SeriesStyle& st, int32_t spec) {
    LineStyle border = st.line;
    border.width = std::min(border.width, 1.0);
    border.color = shade(st.fill.color, 0.7);
    DrawOp op = rectOp(r, &st.fill, &border, x.id, kPartSeries, spec);
    double radius = std::clamp(x.c.option(28, 0), 0, 20);
    if (radius > 0) {
        op.kind = DrawOp::Kind::RoundRect;
        op.radius = std::min({radius, r.width() / 2, r.height() / 2});
    }
    x.scene.add(op);
}

// --------------------------------------------------------------------------------------------
// Waterfall (type 10): one series of changes. Each bar starts where the previous one ended;
// connector lines (part 11) join them. Series styles 1, 2 and 3 colour increases, decreases and
// the total bar (option 2). Options: 1 orientation, 2 total bar, 3 gap (% of the bar width).

void layoutWaterfall(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    bool horizontal = c.option(1, 0) == 1, total = c.option(2, 1) == 1;
    double gap = std::clamp(c.option(3, 30), 0, 100) / 100.0;
    std::vector<std::string> labels;
    for (int i = 0; i < x.nc; ++i) labels.push_back(categoryName(c, i));
    if (total) labels.push_back(i18n::tr("chart.total", textLanguage(x.scene.language)));
    std::vector<double> from(size_t(x.nc)), to(size_t(x.nc));
    double level = 0, lo = 0, hi = 0;
    for (int i = 0; i < x.nc; ++i) {
        from[size_t(i)] = level;
        if (x.ns > 0 && c.data.has(0, i)) level += c.data.value(0, i);
        to[size_t(i)] = level;
        lo = std::min(lo, level), hi = std::max(hi, level);
    }
    CategoryFrame f = categoryFrame(x, avail, labels, scaledAxis(c.axes[2], lo, hi), horizontal);
    double width = f.slot / (1 + gap);
    // Connectors from the previous bar's near edge to this bar's, at the level between them.
    bool havePrev = false;
    double prevMid = 0;
    auto connect = [&](double mid, double at) {
        if (havePrev) {
            double dir = mid > prevMid ? 1 : -1;
            x.scene.add(lineOp(f.at(prevMid + dir * width / 2, at), f.at(mid - dir * width / 2, at), c.connectorLine, x.id,
                               kPartConnector, 0));
        }
        havePrev = true;
        prevMid = mid;
    };
    for (int i = 0; i < x.nc; ++i) {
        if (x.ns < 1 || !c.data.has(0, i)) continue;
        int style = c.data.value(0, i) >= 0 ? 0 : 1;
        double mid = f.mid(i);
        connect(mid, from[size_t(i)]);
        Rect r = f.bar(mid - width / 2, mid + width / 2, from[size_t(i)], to[size_t(i)]);
        barOp(x, r, seriesStyle(c, style), (style + 1) * 100 + 1);
        pointLabel(x, 0, i, r, !horizontal);
    }
    if (total) {
        double mid = f.mid(x.nc);
        connect(mid, level);
        Rect r = f.bar(mid - width / 2, mid + width / 2, 0, level);
        barOp(x, r, seriesStyle(c, 2), 301);
        if (c.values.position > 0) {
            const TextStyle& st = seriesStyle(c, 0).valueText;
            Point at = horizontal ? Point{r.r + 2 + x.m.width(formatNumber(level, c.values.format), st) / 2, (r.t + r.b) / 2}
                                  : Point{(r.l + r.r) / 2, r.t - 2};
            x.scene.add(textOp(formatNumber(level, c.values.format), st, at, 1, horizontal ? 1 : 2, 0, x.id,
                               kPartValueLabels, 300));
        }
    }
}

// --------------------------------------------------------------------------------------------
// Stock (type 11): series by count, 2 high and low, 3 high, low and close, 4 open, high, low and
// close. Option 1: 0 candlestick (4 series; fewer draw as 1), 1 open-high-low-close bars, 2 high-low
// lines. Series styles 1 and 2 colour up and down days: close above open, or above the previous
// close without an open; with high and low only every day is up.

void layoutStock(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    int ns = x.ns, style = std::clamp(c.option(1, 0), 0, 2);
    if (style == 0 && ns < 4) style = 1;
    int open = ns >= 4 ? 0 : -1, high = ns >= 4 ? 1 : 0, low = ns >= 4 ? 2 : 1, close = ns >= 4 ? 3 : ns == 3 ? 2 : -1;
    std::vector<std::string> labels;
    for (int i = 0; i < x.nc; ++i) labels.push_back(categoryName(c, i));
    double lo = 0, hi = 0;
    bool any = false;
    for (int s = 0; s < std::min(ns, 4); ++s)
        for (int i = 0; i < x.nc; ++i)
            if (c.data.has(s, i)) {
                double v = c.data.value(s, i);
                lo = any ? std::min(lo, v) : v, hi = any ? std::max(hi, v) : v, any = true;
            }
    CategoryFrame f = categoryFrame(x, avail, labels, scaledAxis(c.axes[2], lo, hi), false);
    double w = std::max(3.0, f.slot * 0.6);
    bool havePrev = false;
    double prevClose = 0;
    for (int i = 0; i < x.nc; ++i) {
        if (!c.data.has(high, i) || !c.data.has(low, i)) continue;
        bool hasOpen = open >= 0 && c.data.has(open, i), hasClose = close >= 0 && c.data.has(close, i);
        double o = hasOpen ? c.data.value(open, i) : 0, cl = hasClose ? c.data.value(close, i) : 0;
        bool up = true;
        if (hasOpen && hasClose) up = cl >= o;
        else if (hasClose && havePrev) up = cl >= prevClose;
        if (hasClose) havePrev = true, prevClose = cl;
        const SeriesStyle& st = seriesStyle(c, up ? 0 : 1);
        int32_t spec = (up ? 100 : 200) + 1;
        double mid = f.mid(i);
        LineStyle ls{kPatternSolid, st.fill.color, std::clamp(st.line.width, 1.0, 2.0)};
        if (style == 0) ls.color = shade(st.fill.color, 0.7), ls.width = 1;
        x.scene.add(lineOp(f.at(mid, c.data.value(high, i)), f.at(mid, c.data.value(low, i)), ls, x.id, kPartSeries, spec));
        if (style == 0 && hasOpen && hasClose) {
            Rect body = f.bar(mid - w / 2, mid + w / 2, o, cl);
            if (body.height() < 1) body.t -= 0.5, body.b += 0.5;
            LineStyle border{kPatternSolid, shade(st.fill.color, 0.7), 1};
            x.scene.add(rectOp(body, &st.fill, &border, x.id, kPartSeries, spec));
        } else if (style == 1) {
            if (hasOpen) x.scene.add(lineOp(f.at(mid - w / 2, o), f.at(mid, o), ls, x.id, kPartSeries, spec));
            if (hasClose) x.scene.add(lineOp(f.at(mid, cl), f.at(mid + w / 2, cl), ls, x.id, kPartSeries, spec));
        }
        int labelSeries = hasClose ? close : high;
        Point top = f.at(mid, c.data.value(high, i));
        if (c.values.position > 0) pointLabel(x, labelSeries, i, Rect{top.x, top.y, top.x, top.y}, true);
    }
}

// --------------------------------------------------------------------------------------------
// Bubble (type 9): an XY chart whose series come in pairs, Y then bubble size. Bubble areas are
// proportional to |size|; the largest takes option 1 percent of the plot's smaller side. Option 2
// shows negative sizes as hollow bubbles (0 hides them). Pair k takes series style k.

void layoutBubble(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    int pairs = x.ns / 2;
    // Automatic scales leave room for the largest bubble's radius (about option 1 / 2 of the range).
    double grow = std::clamp(c.option(1, 15), 1, 100) / 100.0 * 0.6;
    auto padded = [&](double& lo, double& hi) {
        double pad = (hi > lo ? hi - lo : std::max(1.0, std::fabs(hi))) * grow;
        lo -= pad, hi += pad;
    };
    Axis xa = xAxisNumeric(c);
    if (!xa.isDate && c.axes[0].scale.minAuto && c.axes[0].scale.maxAuto) {
        double xlo = categoryX(c, 0), xhi = xlo;
        for (int i = 0; i < x.nc; ++i) xlo = std::min(xlo, categoryX(c, i)), xhi = std::max(xhi, categoryX(c, i));
        padded(xlo, xhi);
        xa = scaledAxis(c.axes[0], xlo, xhi);
    }
    double lo = 0, hi = 1;
    bool any = false;
    for (int k = 0; k < pairs; ++k)
        for (int i = 0; i < x.nc; ++i)
            if (c.data.has(2 * k, i)) {
                double v = c.data.value(2 * k, i);
                lo = any ? std::min(lo, v) : v, hi = any ? std::max(hi, v) : v, any = true;
            }
    if (c.axes[2].scale.minAuto && c.axes[2].scale.maxAuto) padded(lo, hi);
    Axis ya = scaledAxis(c.axes[2], lo, hi);
    const auto& xs = c.axes[0];
    const auto& ys = c.axes[2];
    auto yLabels = valueTickLabels(ya, ys), xLabels = valueTickLabels(xa, xs);
    double valExtent = ys.labelPosition ? labelDepth(x, yLabels, ys, false, avail.height() / std::max<size_t>(1, yLabels.size())) + 8 : 0;
    double catExtent = xs.labelPosition ? labelDepth(x, xLabels, xs, true, avail.width() / std::max<size_t>(1, xLabels.size())) + 8 : 0;
    Rect plot = avail;
    reserveLabels(plot, ys, false, valExtent);
    reserveLabels(plot, xs, true, catExtent);
    plot.r -= 8;
    if (c.customPlot) plot = c.plotRect.offset(x.bounds.l, x.bounds.t);
    x.plot = plot;
    x.scene.add(rectOp(plot, &c.plotFill, &c.plotLine, x.id, kPartPlot, 0));
    double xCross = (xa.isDate || xa.min > 0 || xa.max < 0) ? plot.l : xa.map(0, plot.l, plot.r);
    double yCross = (ya.min > 0 || ya.max < 0) ? plot.b : ya.map(0, plot.b, plot.t);
    drawValueAxis(x, ya, true, 2, xCross);
    drawValueAxis(x, xa, false, 0, yCross);
    bool showNegative = c.option(2, 0) == 1;
    double maxD = std::clamp(c.option(1, 15), 1, 100) / 100.0 * std::min(plot.width(), plot.height());
    double maxSize = 0;
    for (int k = 0; k < pairs; ++k)
        for (int i = 0; i < x.nc; ++i)
            if (c.data.has(2 * k, i) && c.data.has(2 * k + 1, i)) {
                double z = c.data.value(2 * k + 1, i);
                if (z > 0 || (z < 0 && showNegative)) maxSize = std::max(maxSize, std::fabs(z));
            }
    struct Bubble {
        double d;
        Point p;
        int k, i;
        bool hollow;
    };
    std::vector<Bubble> bubbles;
    for (int k = 0; k < pairs && maxSize > 0; ++k)
        for (int i = 0; i < x.nc; ++i) {
            if (!c.data.has(2 * k, i) || !c.data.has(2 * k + 1, i)) continue;
            double z = c.data.value(2 * k + 1, i);
            if (z == 0 || (z < 0 && !showNegative)) continue;
            Point p{xa.map(categoryX(c, i), plot.l, plot.r), ya.map(c.data.value(2 * k, i), plot.b, plot.t)};
            bubbles.push_back({maxD * std::sqrt(std::fabs(z) / maxSize), p, k, i, z < 0});
        }
    // Largest first, so that smaller bubbles stay visible on top.
    std::stable_sort(bubbles.begin(), bubbles.end(), [](const Bubble& a, const Bubble& b) { return a.d > b.d; });
    for (const auto& b : bubbles) {
        const SeriesStyle& st = seriesStyle(c, b.k);
        double r = b.d / 2;
        LineStyle border{kPatternSolid, shade(st.fill.color, 0.7), b.hollow ? 1.5 : 0.75};
        DrawOp o = rectOp({b.p.x - r, b.p.y - r, b.p.x + r, b.p.y + r}, b.hollow ? nullptr : &st.fill, &border, x.id,
                          kPartSeries, (b.k + 1) * 100 + 1);
        o.kind = DrawOp::Kind::Oval;
        o.opacity = 0.85;
        x.scene.add(o);
    }
    if (c.values.position > 0)
        for (const auto& b : bubbles)
            x.scene.add(textOp(formatNumber(c.data.value(2 * b.k + 1, b.i), c.values.format), seriesStyle(c, b.k).valueText,
                               b.p, 1, 1, 0, x.id, kPartValueLabels, (b.k + 1) * 100));
}

// --------------------------------------------------------------------------------------------
// Histogram (type 12): each series' values are observations, counted in bins shared by every
// series (from the smallest observation to the largest). Option 1: bin count, 0 automatic
// (Sturges: ceil(log2 n) + 1 for the largest series' n); 2 cumulative; 3 percent of the series'
// observations instead of counts. Each bin holds one bar per series, side by side.

void layoutHistogram(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    std::vector<std::vector<double>> obs(size_t(std::max(0, x.ns)));
    for (int s = 0; s < x.ns; ++s)
        for (int i = 0; i < x.nc; ++i)
            if (c.data.has(s, i)) obs[size_t(s)].push_back(c.data.value(s, i));
    std::vector<double> all;
    size_t largest = 0;
    for (const auto& o : obs) all.insert(all.end(), o.begin(), o.end()), largest = std::max(largest, o.size());
    int bins = c.option(1, 0) > 0 ? c.option(1, 0) : sturgesBins(largest);
    double lo = 0, width = 1;
    histogramBins(all, bins, lo, width);  // the shared edges
    bool cumulative = c.option(2, 0) == 1, percent = c.option(3, 0) == 1;
    std::vector<std::vector<double>> heights;
    double top = 0;
    for (const auto& o : obs) {
        std::vector<double> h(size_t(bins), 0);
        for (double v : o) h[size_t(binIndex(v, lo, width, bins))] += 1;
        for (int b = 1; cumulative && b < bins; ++b) h[size_t(b)] += h[size_t(b - 1)];
        for (auto& v : h) {
            if (percent && !o.empty()) v = v / double(o.size()) * 100;
            top = std::max(top, v);
        }
        heights.push_back(h);
    }
    // Axes: the observations along x, ticks where the nice scale puts them; counts up the y axis.
    Axis xa;
    double nmin, nmax, nmajor;
    xa.min = lo, xa.max = lo + width * bins;
    niceScale(xa.min, xa.max, 6, nmin, nmax, nmajor);
    xa.major = nmajor, xa.minor = 0, xa.reverse = c.axes[0].reverse != 0;
    Axis ya = scaledAxis(c.axes[2], 0, std::max(top, 1.0));
    const auto& xs = c.axes[0];
    const auto& ys = c.axes[2];
    auto yLabels = valueTickLabels(ya, ys), xLabels = valueTickLabels(xa, xs);
    double valExtent = ys.labelPosition ? labelDepth(x, yLabels, ys, false, avail.height() / std::max<size_t>(1, yLabels.size())) + 8 : 0;
    double catExtent = xs.labelPosition ? labelDepth(x, xLabels, xs, true, avail.width() / std::max<size_t>(1, xLabels.size())) + 8 : 0;
    Rect plot = avail;
    reserveLabels(plot, ys, false, valExtent);
    reserveLabels(plot, xs, true, catExtent);
    plot.r -= 8;
    if (c.customPlot) plot = c.plotRect.offset(x.bounds.l, x.bounds.t);
    x.plot = plot;
    x.scene.add(rectOp(plot, &c.plotFill, &c.plotLine, x.id, kPartPlot, 0));
    drawValueAxis(x, ya, true, 2, plot.l);
    drawValueAxis(x, xa, false, 0, plot.b);
    int ns = std::max(1, x.ns);
    for (int s = 0; s < x.ns; ++s) {
        const SeriesStyle& st = seriesStyle(c, s);
        for (int b = 0; b < bins; ++b) {
            double v = heights[size_t(s)][size_t(b)];
            if (v <= 0) continue;
            double x0 = xa.map(lo + width * b, plot.l, plot.r), x1 = xa.map(lo + width * (b + 1), plot.l, plot.r);
            if (x1 < x0) std::swap(x0, x1);
            double w = (x1 - x0) / ns;
            Rect r{x0 + w * s, ya.map(v, plot.b, plot.t), x0 + w * (s + 1), ya.map(0, plot.b, plot.t)};
            barOp(x, r.normalized(), st, (s + 1) * 100 + 1);
            if (c.values.position > 0)
                x.scene.add(textOp(formatNumber(v, c.values.format.empty() ? (percent ? "0.#" : "0") : c.values.format),
                                   st.valueText, {(r.l + r.r) / 2, r.t - 2}, 1, 2, 0, x.id, kPartValueLabels, (s + 1) * 100));
        }
    }
}

// --------------------------------------------------------------------------------------------
// Box plot (type 13): one box per series along the category axis, from its values. The box runs
// from the first to the third quartile, with a line at the median; whiskers reach the extremes
// (option 1 = 0) or the farthest values within 1.5 x IQR of the box (1). Option 2 marks the values
// beyond the whiskers, option 3 the mean (a diamond). Box fill: the series' fill (part 8); median,
// whiskers and mean: part 12.

void layoutBoxPlot(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    int whiskers = c.option(1, 1);
    bool outliers = c.option(2, 1) == 1, mean = c.option(3, 0) == 1;
    std::vector<BoxStats> boxes;
    std::vector<std::string> labels;
    double lo = 0, hi = 0;
    bool any = false;
    for (int s = 0; s < x.ns; ++s) {
        std::vector<double> v;
        for (int i = 0; i < x.nc; ++i)
            if (c.data.has(s, i)) v.push_back(c.data.value(s, i));
        boxes.push_back(boxStats(v, whiskers));
        labels.push_back(seriesName(c, s));
        const BoxStats& b = boxes.back();
        if (b.count == 0) continue;
        double l = b.low, h = b.high;
        if (outliers)
            for (double o : b.outliers) l = std::min(l, o), h = std::max(h, o);
        lo = any ? std::min(lo, l) : l, hi = any ? std::max(hi, h) : h, any = true;
    }
    CategoryFrame f = categoryFrame(x, avail, labels, scaledAxis(c.axes[2], lo, hi), false);
    double w = f.slot * 0.5;
    for (int s = 0; s < x.ns; ++s) {
        const BoxStats& b = boxes[size_t(s)];
        if (b.count == 0) continue;
        const SeriesStyle& st = seriesStyle(c, s);
        int32_t spec = (s + 1) * 100;
        double mid = f.mid(s);
        // Whiskers and caps, then the box over them, then the median.
        x.scene.add(lineOp(f.at(mid, b.q3), f.at(mid, b.high), st.box, x.id, kPartBox, spec));
        x.scene.add(lineOp(f.at(mid, b.q1), f.at(mid, b.low), st.box, x.id, kPartBox, spec));
        x.scene.add(lineOp(f.at(mid - w / 4, b.high), f.at(mid + w / 4, b.high), st.box, x.id, kPartBox, spec));
        x.scene.add(lineOp(f.at(mid - w / 4, b.low), f.at(mid + w / 4, b.low), st.box, x.id, kPartBox, spec));
        LineStyle border{kPatternSolid, st.box.color, std::min(st.box.width, 1.0)};
        x.scene.add(rectOp(f.bar(mid - w / 2, mid + w / 2, b.q1, b.q3), &st.fill, &border, x.id, kPartSeries, spec + 1));
        LineStyle median = st.box;
        median.width = std::max(1.5, st.box.width * 1.5);
        x.scene.add(lineOp(f.at(mid - w / 2, b.median), f.at(mid + w / 2, b.median), median, x.id, kPartBox, spec));
        if (mean) {
            Point p = f.at(mid, b.mean);
            double r = std::max(3.0, w * 0.08);
            FillStyle mf{kPatternSolid, kWhite};
            x.scene.add(polyOp({{p.x, p.y - r}, {p.x + r, p.y}, {p.x, p.y + r}, {p.x - r, p.y}}, true, &mf, &st.box, x.id, kPartBox, spec));
        }
        if (outliers)
            for (double o : b.outliers) {
                Point p = f.at(mid, o);
                LineStyle ring{kPatternSolid, shade(st.fill.color, 0.7), 1};
                DrawOp op = rectOp({p.x - 2.5, p.y - 2.5, p.x + 2.5, p.y + 2.5}, nullptr, &ring, x.id, kPartSeries, spec + 1);
                op.kind = DrawOp::Kind::Oval;
                x.scene.add(op);
            }
        if (c.values.position > 0)
            x.scene.add(textOp(formatNumber(b.median, c.values.format), st.valueText, f.at(mid + w / 2 + 3, b.median), 0, 1, 0,
                               x.id, kPartValueLabels, spec));
    }
}

// --------------------------------------------------------------------------------------------
// Heat map (type 14): a grid of categories (columns) by series (rows, the first at the top),
// each cell coloured by its value (heatColor). Option 2 writes the values in the cells. The
// legend shows the scale.

void layoutHeatMap(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    const auto& catSpec = c.axes[0];
    const auto& serSpec = c.axes[1];
    std::vector<std::string> cats, rows;
    for (int i = 0; i < x.nc; ++i) cats.push_back(categoryName(c, i));
    for (int s = 0; s < x.ns; ++s) rows.push_back(seriesName(c, s));
    int nc = std::max(1, x.nc), nr = std::max(1, x.ns);
    double catExtent = catSpec.labelPosition ? labelDepth(x, cats, catSpec, true, avail.width() / nc) + 6 : 0;
    // Row labels beside the grid: the series axis' labels, on the left unless placed right (4).
    AxisSpec rowSpec = serSpec;
    if (rowSpec.labelPosition != 4 && rowSpec.labelPosition != 0) rowSpec.labelPosition = 2;
    double rowExtent = rowSpec.labelPosition ? labelDepth(x, rows, rowSpec, false, avail.height() / nr) + 6 : 0;
    Rect plot = avail;
    reserveLabels(plot, catSpec, true, catExtent);
    reserveLabels(plot, rowSpec, false, rowExtent);
    plot.r = std::max(plot.r, plot.l + 10);
    plot.b = std::max(plot.b, plot.t + 10);
    if (c.customPlot) plot = c.plotRect.offset(x.bounds.l, x.bounds.t);
    x.plot = plot;
    x.scene.add(rectOp(plot, &c.plotFill, &c.plotLine, x.id, kPartPlot, 0));
    double cw = plot.width() / nc, rh = plot.height() / nr;
    double lo, hi;
    heatRange(c, lo, hi);
    bool showValues = c.option(2, 0) == 1;
    for (int s = 0; s < x.ns; ++s)
        for (int i = 0; i < x.nc; ++i) {
            if (!c.data.has(s, i)) continue;
            int col = catSpec.reverse ? nc - 1 - i : i, row = serSpec.reverse ? nr - 1 - s : s;
            Rect r{plot.l + cw * col, plot.t + rh * row, plot.l + cw * (col + 1), plot.t + rh * (row + 1)};
            double v = c.data.value(s, i);
            FillStyle fill{kPatternSolid, heatColor(c, v, lo, hi)};
            LineStyle grid{kPatternSolid, kWhite, 1};
            x.scene.add(rectOp(r, &fill, &grid, x.id, kPartSeries, (s + 1) * 100 + 1));
            if (showValues) {
                TextStyle ts = seriesStyle(c, 0).valueText;
                Color f = fill.color;
                ts.color = (red(f) * 299 + green(f) * 587 + blue(f) * 114) / 1000 < 128 ? kWhite : kBlack;
                x.scene.add(textOp(formatNumber(v, c.values.format), ts, {(r.l + r.r) / 2, (r.t + r.b) / 2}, 1, 1, 0, x.id,
                                   kPartValueLabels, (s + 1) * 100));
            }
        }
    int step = labelStep(x, cats, catSpec, true, cw);
    double edge = labelEdge(plot, catSpec, true);
    for (int i = 0; i < x.nc; ++i)
        if (catSpec.labelPosition && showLabel(i, x.nc, step)) {
            int col = catSpec.reverse ? nc - 1 - i : i;
            axisLabel(x, cats[size_t(i)], catSpec, true, edge, plot.l + cw * (col + 0.5), i / step, cw, 0);
        }
    double rowEdge = labelEdge(plot, rowSpec, false);
    for (int s = 0; s < x.ns; ++s)
        if (rowSpec.labelPosition) {
            int row = serSpec.reverse ? nr - 1 - s : s;
            axisLabel(x, rows[size_t(s)], rowSpec, false, rowEdge, plot.t + rh * (row + 0.5), s, rh, 1);
        }
}

// --------------------------------------------------------------------------------------------
// Pie

// A pie wedge, or with `inner` > 0 a ring segment (donut, option 27).
void wedge(std::vector<Point>& pts, Point c, double r, double a0, double a1, double inner = 0) {
    if (inner > 0) {
        int steps = std::max(2, int(std::ceil(std::fabs(a1 - a0) / (kPi / 90))));
        for (int k = 0; k <= steps; ++k) {
            double a = a0 + (a1 - a0) * k / steps;
            pts.push_back({c.x + r * std::cos(a), c.y + r * std::sin(a)});
        }
        for (int k = steps; k >= 0; --k) {
            double a = a0 + (a1 - a0) * k / steps;
            pts.push_back({c.x + inner * std::cos(a), c.y + inner * std::sin(a)});
        }
        return;
    }
    pts.push_back(c);
    int steps = std::max(2, int(std::ceil(std::fabs(a1 - a0) / (kPi / 90))));
    for (int k = 0; k <= steps; ++k) {
        double a = a0 + (a1 - a0) * k / steps;
        pts.push_back({c.x + r * std::cos(a), c.y + r * std::sin(a)});
    }
}

void layoutPie(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    int pies = std::max(1, x.ns);
    x.plot = c.customPlot ? c.plotRect.offset(x.bounds.l, x.bounds.t) : avail;
    double cell = x.plot.width() / pies;
    double start = c.option(1, 0) * kPi / 180.0;
    bool labels = c.values.position != 0;
    for (int s = 0; s < pies; ++s) {
        Rect cellR{x.plot.l + cell * s, x.plot.t, x.plot.l + cell * (s + 1), x.plot.b};
        bool inside = c.values.position >= 3 && c.values.position <= 5;
        bool leaders = labels && !inside && c.option(29, 0) == 1;  // option 29: leader lines
        double labelSpace = labels ? x.m.lineHeight(c.legend.text) * 1.6 + (leaders ? 14 : 0) : 4;
        double r = std::max(4.0, std::min(cellR.width(), cellR.height()) / 2 - labelSpace - 4);
        Point center{(cellR.l + cellR.r) / 2, (cellR.t + cellR.b) / 2};
        double total = 0;
        for (int i = 0; i < x.nc; ++i)
            if (c.data.has(s, i)) total += std::fabs(c.data.value(s, i));
        if (total <= 0) {
            LineStyle ls{kPatternSolid, makeColor(0x99, 0x99, 0x99), 1};
            DrawOp o = rectOp({center.x - r, center.y - r, center.x + r, center.y + r}, nullptr, &ls, x.id, kPartPlot, 0);
            o.kind = DrawOp::Kind::Oval;
            x.scene.add(o);
            continue;
        }
        double a = -kPi / 2 + start;
        for (int i = 0; i < x.nc; ++i) {
            if (!c.data.has(s, i)) continue;
            double sweep = std::fabs(c.data.value(s, i)) / total * 2 * kPi;
            double mid = a + sweep / 2;
            auto ex = c.explode.find(i + 1);
            double off = ex != c.explode.end() ? r * std::clamp(ex->second, 0, 100) / 100.0 : 0;
            Point cc{center.x + off * std::cos(mid), center.y + off * std::sin(mid)};
            std::vector<Point> pts;
            double hole = r * std::clamp(c.option(27, 0), 0, 90) / 100.0;  // option 27: donut
            wedge(pts, cc, r, a, a + sweep, hole);
            const SeriesStyle& st = seriesStyle(c, i);
            LineStyle border{kPatternSolid, kWhite, 1};
            if (st.line.pattern != kPatternNone) border = st.line, border.width = std::min(border.width, 1.0);
            if (c.depthV > 0) {
                FillStyle side{st.fill.pattern, shade(st.fill.color, 0.7)};
                std::vector<Point> rim;
                double lo = std::max(a, 0.0 - 0.0), hi = a + sweep;
                (void)lo;
                for (int k = 0; k <= 24; ++k) {
                    double t = a + sweep * k / 24;
                    if (std::sin(t) < 0) continue;
                    rim.push_back({cc.x + r * std::cos(t), cc.y + r * std::sin(t)});
                }
                if (rim.size() >= 2) {
                    std::vector<Point> band = rim;
                    for (size_t k = rim.size(); k-- > 0;) band.push_back({rim[k].x, rim[k].y + c.depthV});
                    x.scene.add(polyOp(band, true, &side, &border, x.id, kPartSeries, (i + 1) * 100 + 1));
                }
                (void)hi;
            }
            x.scene.add(polyOp(pts, true, &st.fill, &border, x.id, kPartSeries, (i + 1) * 100));
            if (labels) {
                std::string text = dataLabel(c, s, i);
                const TextStyle& ts = st.valueText;
                double lr = inside ? (hole > 0 ? (r + hole) / 2 : r * 0.62) : r + 6;
                Point lp{cc.x + lr * std::cos(mid), cc.y + lr * std::sin(mid)};
                int ha = inside ? 1 : (std::cos(mid) >= 0 ? 0 : 2);
                if (leaders) {
                    // From the rim out, then level to the label (part 13).
                    Point rim{cc.x + r * std::cos(mid), cc.y + r * std::sin(mid)};
                    Point elbow{cc.x + (r + 12) * std::cos(mid), cc.y + (r + 12) * std::sin(mid)};
                    Point end{elbow.x + (std::cos(mid) >= 0 ? 8 : -8), elbow.y};
                    x.scene.add(polyOp({rim, elbow, end}, false, nullptr, &c.leaderLine, x.id, kPartLeader, (i + 1) * 100));
                    lp = {end.x + (std::cos(mid) >= 0 ? 2 : -2), end.y};
                }
                x.scene.add(textOp(text, ts, lp, ha, 1, 0, x.id, kPartValueLabels, (i + 1) * 100));
            }
            a += sweep;
        }
        if (pies > 1 && s < x.ns) {
            x.scene.add(textOp(seriesName(c, s), c.axes[1].labelText, {center.x, cellR.b - 2}, 1, 2, 0, x.id, kPartLabel, 1));
        }
    }
}

// --------------------------------------------------------------------------------------------
// Polar (radar)

void layoutPolar(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    Axis va = valueAxis(c, 0, true);
    const auto& cat = c.axes[0];
    double lh = x.m.lineHeight(cat.labelText);
    Rect plot = c.customPlot ? c.plotRect.offset(x.bounds.l, x.bounds.t) : avail.inset(lh * 3, lh * 1.5);
    x.plot = plot;
    Point center{(plot.l + plot.r) / 2, (plot.t + plot.b) / 2};
    double r = std::max(4.0, std::min(plot.width(), plot.height()) / 2);
    int n = std::max(1, x.nc);
    auto at = [&](int i, double v) {
        double ang = -kPi / 2 + 2 * kPi * i / n;
        double rr = va.map(v, 0, r);
        return Point{center.x + rr * std::cos(ang), center.y + rr * std::sin(ang)};
    };
    const auto& vs = c.axes[2];
    for (double v : ticks(va, va.major)) {
        std::vector<Point> ring;
        for (int i = 0; i < n; ++i) ring.push_back(at(i, v));
        x.scene.add(polyOp(ring, true, nullptr, &vs.majorGridLine, x.id, kPartMajorGrid, 2));
        if (vs.labelPosition)
            x.scene.add(textOp(formatNumber(v, vs.labelFormat), vs.labelText, {center.x + 3, at(0, v).y}, 0, 1, 0, x.id, kPartLabel, 2));
    }
    for (int i = 0; i < n; ++i) {
        Point e = at(i, va.max);
        x.scene.add(lineOp(center, e, cat.line, x.id, kPartAxis, 0));
        if (cat.labelPosition && i < x.nc) {
            double ang = -kPi / 2 + 2 * kPi * i / n;
            Point lp{center.x + (r + 6) * std::cos(ang), center.y + (r + 6) * std::sin(ang)};
            int ha = std::fabs(std::cos(ang)) < 0.2 ? 1 : (std::cos(ang) > 0 ? 0 : 2);
            x.scene.add(textOp(categoryName(c, i), cat.labelText, lp, ha, 1, 0, x.id, kPartLabel, 0));
        }
    }
    for (int s = 0; s < x.ns; ++s) {
        const SeriesStyle& st = seriesStyle(c, s);
        std::vector<Point> poly;
        for (int i = 0; i < x.nc; ++i) poly.push_back(at(i, c.data.has(s, i) ? c.data.value(s, i) : va.min));
        DrawOp op = polyOp(poly, true, &st.fill, &st.line, x.id, kPartSeries, (s + 1) * 100 + 1);
        op.opacity = 1.0;
        op.hasFill = true;
        op.fill = st.fill;
        op.opacity = 0.35;
        x.scene.add(op);
        x.scene.add(polyOp(poly, true, nullptr, &st.line, x.id, kPartSeries, (s + 1) * 100 + 1));
    }
}

// --------------------------------------------------------------------------------------------
// Pseudo-3D charts: rotation (0-360) and elevation (0-90), orthographic by default or in
// perspective (option 34).
//
// World units: x in [0, nc] (categories), z in [0, ns] (series), y in [0, H] (values). The
// viewer looks along (-sin r, -tan e, cos r): at rotation 0 the series axis runs away from the
// viewer, at 90 the category axis does.
//
// Drawing order (painter's algorithm): every column, ribbon segment or surface cell is a unit
// with the same footprint on a regular grid, so sorting the units back to front by the depth of
// their footprint centres is exact: two units that overlap on screen are separated by a vertical
// plane, and the one on the viewer's side of it is also nearer by footprint centre (in
// perspective, by horizontal distance from the eye). Each unit then draws only the faces that
// turn towards the viewer, in their own depth order, and its lines last.

struct P3 {
    double x, y, z;
};

P3 operator-(P3 a, P3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
P3 operator+(P3 a, P3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
P3 operator*(P3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
double dot(P3 a, P3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
P3 normalized(P3 a) {
    double n = std::sqrt(dot(a, a));
    return n > 0 ? P3{a.x / n, a.y / n, a.z / n} : P3{0, 0, 0};
}

// Rotation in [0, 360), as CT SET 3D VIEW and the drag store it; any value is accepted here.
double normalizedRotation(double degrees) {
    double r = std::fmod(degrees, 360.0);
    return r < 0 ? r + 360 : r;
}

struct Projector {
    double cr, sr, ce, se;
    P3 right, up, toward;  // camera basis; toward points from the chart to the viewer
    bool persp = false;    // option 34
    P3 center{0, 0, 0}, eye{0, 0, 0};
    double dist = 1;
    double scaleX = 1, scaleY = 1, offX = 0, offY = 0;
    Projector(double rotationDeg, double elevationDeg) {
        double r = normalizedRotation(rotationDeg) * kPi / 180, e = std::clamp(elevationDeg, 0.0, 90.0) * kPi / 180;
        cr = std::cos(r); sr = std::sin(r); ce = std::cos(e); se = std::sin(e);
        // Exact zeros at the right angles, so faces seen edge-on pick the legacy side.
        auto snap = [](double& v) { if (std::fabs(v) < 1e-12) v = 0; };
        snap(cr); snap(sr); snap(ce); snap(se);
        right = {cr, 0, sr};
        up = {-sr * se, ce, cr * se};
        toward = {sr * ce, se, -cr * ce};
    }
    // A mild perspective: the eye on the view axis, 2.5 times the box diagonal from its centre.
    void perspective(P3 boxCenter, double diagonal) {
        persp = true;
        center = boxCenter;
        dist = 2.5 * diagonal;
        eye = center + toward * dist;
    }
    Point raw(P3 p) const {
        if (!persp) return {dot(p, right), -dot(p, up)};
        P3 q = p - center;
        double f = dist / std::max(dist - dot(q, toward), dist * 0.05);
        return {dot(q, right) * f, -dot(q, up) * f};
    }
    // Depth of a footprint point on the floor (larger is farther); units are sorted by it.
    double groundDepth(double x, double z) const {
        return persp ? std::hypot(x - eye.x, z - eye.z) : -x * sr + z * cr;
    }
    // Depth of a point, for the order of one unit's faces.
    double depth(P3 p) const {
        if (persp) return std::sqrt(dot(p - eye, p - eye));
        return groundDepth(p.x, p.z) - p.y * 1e-6;
    }
    // Which face of a box spanning [a, b] along x (axis 0) or z (axis 2) faces the viewer: +1 the
    // face at b, -1 the one at a, 0 neither (in perspective, with the eye between them). Seen
    // edge-on, the legacy side: x = b, z = a.
    int side(int axis, double a, double b) const {
        if (persp) {
            double e = axis == 0 ? eye.x : eye.z;
            return e > b ? 1 : e < a ? -1 : 0;
        }
        return axis == 0 ? (toward.x >= 0 ? 1 : -1) : (toward.z <= 0 ? -1 : 1);
    }
    // Whether a face through `point` with outward `normal` turns towards the viewer.
    bool sees(P3 point, P3 normal) const {
        return dot(normal, persp ? eye - point : toward) > 1e-9;
    }
    Point operator()(P3 p) const {
        Point q = raw(p);
        return {offX + q.x * scaleX, offY + q.y * scaleY};
    }
    void fit(const std::vector<P3>& corners, const Rect& r) {
        double minX = 1e300, maxX = -1e300, minY = 1e300, maxY = -1e300;
        for (auto c : corners) {
            Point q = raw(c);
            minX = std::min(minX, q.x); maxX = std::max(maxX, q.x);
            minY = std::min(minY, q.y); maxY = std::max(maxY, q.y);
        }
        scaleX = r.width() / std::max(1e-9, maxX - minX);
        scaleY = r.height() / std::max(1e-9, maxY - minY);
        offX = r.l - minX * scaleX;
        offY = r.t - minY * scaleY;
    }
};

struct Face {
    enum Kind { Polygon, Spike, Line } kind = Polygon;
    std::vector<P3> pts;
    FillStyle fill;
    LineStyle line;
    int32_t partType = 0, partSpecifics = 0;
    double depth = 0;
    int32_t category = -1;
    double opacity = 1;
};

// A value label (CT SET VALUES): placed by the screen box of these points.
struct ValueLabel {
    int s, i;
    std::vector<P3> pts;
};

// One column, ribbon segment or surface cell: its faces, its value label (drawn with it, so that
// nearer columns cover it) and the depth of its footprint centre.
struct Unit {
    double depth = 0;
    std::vector<Face> faces;
    std::vector<ValueLabel> labels;
};

// Outward normal of a planar polygon (Newell's method); zero for a degenerate one.
P3 faceNormal(const std::vector<P3>& pts) {
    P3 n{0, 0, 0};
    for (size_t i = 0; i < pts.size(); ++i) {
        const P3& a = pts[i];
        const P3& b = pts[(i + 1) % pts.size()];
        n.x += (a.y - b.y) * (a.z + b.z);
        n.y += (a.z - b.z) * (a.x + b.x);
        n.z += (a.x - b.x) * (a.y + b.y);
    }
    return normalized(n);
}

P3 centroid(const std::vector<P3>& pts) {
    P3 c{0, 0, 0};
    for (auto p : pts) c = c + p;
    return c * (1.0 / double(std::max<size_t>(1, pts.size())));
}

Color lit(Color c, double factor) { return factor <= 1 ? shade(c, factor) : tint(c, factor - 1); }

// The light: above, to the left of and in front of the viewer (fixed to the view).
P3 lightDirection(const Projector& pr) {
    return normalized(pr.right * -0.35 + pr.up * 0.55 + pr.toward * 0.75);
}

// Option 33 = 1 (and the curved sides of column shapes): Lambert shading. A face turned straight
// to the light is a little lighter than its colour; one turned away keeps 55% of it.
double lightFactor(const Projector& pr, P3 normal, P3 point) {
    if (!pr.sees(point, normal)) normal = normal * -1;  // two-sided sheets
    return 0.55 + 0.6 * std::max(0.0, dot(normal, lightDirection(pr)));
}

// Clips a polygon to lo <= y <= hi (Sutherland-Hodgman, twice).
std::vector<P3> clipY(const std::vector<P3>& poly, double lo, double hi) {
    auto clip = [](const std::vector<P3>& in, double level, bool keepAbove) {
        std::vector<P3> out;
        for (size_t i = 0; i < in.size(); ++i) {
            P3 a = in[i], b = in[(i + 1) % in.size()];
            bool ina = keepAbove ? a.y >= level : a.y <= level, inb = keepAbove ? b.y >= level : b.y <= level;
            if (ina) out.push_back(a);
            if (ina != inb) {
                double t = (level - a.y) / (b.y - a.y);
                out.push_back({a.x + (b.x - a.x) * t, level, a.z + (b.z - a.z) * t});
            }
        }
        return out;
    };
    std::vector<P3> r = clip(poly, lo, true);
    if (r.size() >= 3) r = clip(r, hi, false);
    return r.size() >= 3 ? r : std::vector<P3>{};
}

// Catmull-Rom through four samples, at t in [0, 1] between the middle two.
double catmullRom(double p0, double p1, double p2, double p3, double t) {
    return 0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t * t * t);
}

// Convex hull of points on the floor (x, z), for shadows.
std::vector<P3> floorHull(std::vector<P3> pts) {
    std::sort(pts.begin(), pts.end(), [](P3 a, P3 b) { return a.x < b.x || (a.x == b.x && a.z < b.z); });
    auto cross = [](P3 o, P3 a, P3 b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); };
    std::vector<P3> h(pts.size() * 2);
    size_t k = 0;
    for (size_t i = 0; i < pts.size(); ++i) {
        while (k >= 2 && cross(h[k - 2], h[k - 1], pts[i]) <= 0) --k;
        h[k++] = pts[i];
    }
    for (size_t i = pts.size() - 1, t = k + 1; i-- > 0;) {
        while (k >= t && cross(h[k - 2], h[k - 1], pts[i]) <= 0) --k;
        h[k++] = pts[i];
    }
    h.resize(k > 1 ? k - 1 : k);
    return h;
}

void layout3D(Ctx& x, Rect avail) {
    const ChartSpec& c = x.c;
    int nc = std::max(1, x.nc), ns = std::max(1, x.ns);
    Axis va = valueAxis(c, 0, true);
    const auto& cs = c.axes[0];
    const auto& ss = c.axes[1];
    const auto& vs = c.axes[2];
    double lh = x.m.lineHeight(vs.labelText);
    // World units: x in [0,nc], z in [0, ns * zscale], y in [0, H]
    double zScale = 1.0, H = std::max(1.0, nc * 0.75);
    Projector pr(c.rotation, c.elevation);
    double W = nc, D = ns * zScale;
    if (c.option(ChartSpec::kOption3DProjection, 0) == 1) pr.perspective({W / 2, H / 2, D / 2}, std::sqrt(W * W + H * H + D * D));
    // The walls stand on the far sides for this rotation: the back wall at z = zb, the side wall
    // at x = xs. Value labels go up the open edge of the side wall (corner A), series labels along
    // the near edge x = xo (from corner B, the back wall's open end), category labels along the
    // near edge z = zn. A and B are always on opposite sides of the far corner on screen.
    double zb = pr.cr >= 0 ? D : 0, zn = D - zb;
    double xs = pr.sr >= 0 ? 0 : W, xo = W - xs;
    bool valuesLeft = pr.raw({xs, 0, zn}).x <= pr.raw({xo, 0, zb}).x;

    // Surface options (36-38): colour bands from the palette, smoothing, contours, a floor map
    // and a colour-scale legend. Bands follow the values axis' major ticks.
    bool surface = c.type == k3DSurface;
    int surfaceColors = surface ? c.option(ChartSpec::kOption3DSurfaceColors, 0) : 0;
    int smoothing = surface ? std::clamp(c.option(ChartSpec::kOption3DSmoothing, 0), 0, 3) : 0;
    int extras = surface ? c.option(ChartSpec::kOption3DSurfaceExtras, 0) : 0;
    bool contours = (extras & 1) != 0, floorMap = (extras & 2) != 0, scaleLegend = (extras & 4) != 0 && surfaceColors == 1;
    std::vector<double> levels = ticks(va, va.major);
    int32_t palette = c.option(ChartSpec::kOptionPalette, 0);

    Rect plot = c.customPlot ? c.plotRect.offset(x.bounds.l, x.bounds.t) : avail;
    double valW = vs.labelPosition ? maxLabelExtent(x, valueTickLabels(va, vs), vs.labelText, 0, false) + 8 : 0;
    double serW = ss.labelPosition ? 0 : 0;
    for (int s = 0; ss.labelPosition && s < x.ns; ++s) serW = std::max(serW, x.m.width(seriesName(c, s), ss.labelText));
    Rect scaleBox;
    if (scaleLegend && levels.size() >= 2) {
        double w = maxLabelExtent(x, valueTickLabels(va, vs), vs.labelText, 0, false) + 12 + 6;
        scaleBox = {plot.r - w, plot.t + plot.height() * 0.15, plot.r, plot.b - plot.height() * 0.15};
        plot.r -= w + 6;
    }
    if (valuesLeft) {
        plot.l += valW;
        plot.r -= serW + 8;
    } else {
        plot.l += serW + 8;
        plot.r -= valW;
    }
    plot.b -= cs.labelPosition ? lh * 2 : 4;
    plot.t += 4;
    x.plot = plot;
    pr.fit({{0, 0, 0}, {W, 0, 0}, {0, H, 0}, {W, H, 0}, {0, 0, D}, {W, 0, D}, {0, H, D}, {W, H, D}}, plot);
    auto yOf = [&](double v) { return std::clamp(va.map(v, 0, H), 0.0, H); };
    double y0 = yOf(std::clamp(0.0, va.min, va.max));
    auto project = [&](const std::vector<P3>& pts) {
        std::vector<Point> q;
        for (auto p : pts) q.push_back(pr(p));
        return q;
    };

    size_t firstOp = x.scene.ops.size();
    // Walls: back, side, floor (parts 1-3 of the plot)
    LineStyle wallLine{kPatternSolid, makeColor(0x88, 0x88, 0x88), 0.5};
    auto face2D = [&](const std::vector<P3>& pts, const FillStyle& f, const LineStyle& l, int32_t pt, int32_t ps) {
        x.scene.add(polyOp(project(pts), true, &f, &l, x.id, pt, ps));
    };
    face2D({{0, 0, zb}, {W, 0, zb}, {W, H, zb}, {0, H, zb}}, c.wallFills[0], wallLine, kPartPlot, 1);
    face2D({{xs, 0, 0}, {xs, 0, D}, {xs, H, D}, {xs, H, 0}}, c.wallFills[1], wallLine, kPartPlot, 2);
    face2D({{0, 0, 0}, {W, 0, 0}, {W, 0, D}, {0, 0, D}}, c.wallFills[2], wallLine, kPartPlot, 3);
    // Value grid lines on the back and side walls, and the value labels
    for (double v : levels) {
        double y = yOf(v);
        x.scene.add(lineOp(pr({0, y, zb}), pr({W, y, zb}), vs.majorGridLine, x.id, kPartMajorGrid, 2));
        x.scene.add(lineOp(pr({xs, y, 0}), pr({xs, y, D}), vs.majorGridLine, x.id, kPartMajorGrid, 2));
        if (vs.labelPosition) {
            Point p = pr({xs, y, zn});
            x.scene.add(textOp(formatNumber(v, vs.labelFormat), vs.labelText, {valuesLeft ? p.x - 4 : p.x + 4, p.y},
                               valuesLeft ? 2 : 0, 1, 0, x.id, kPartLabel, 2));
        }
    }
    // 3D axes use the label frequency; the projected spacing stands in for the slot.
    if (cs.labelPosition) {
        std::vector<std::string> names;
        for (int i = 0; i < x.nc; ++i) names.push_back(categoryName(c, i));
        Point a = pr({0.5, 0, zn}), b = pr({1.5, 0, zn});
        int step = labelStep(x, names, cs, true, std::hypot(b.x - a.x, b.y - a.y));
        for (int i = 0; i < x.nc; ++i) {
            if (!showLabel(i, x.nc, step)) continue;
            Point p = pr({i + 0.5, 0, zn});
            x.scene.add(textOp(names[size_t(i)], cs.labelText, {p.x, p.y + 3}, 1, 0, 0, x.id, kPartLabel, 0));
        }
    }
    int seriesStep = 1;
    if (ss.labelPosition) {
        std::vector<std::string> names;
        for (int s = 0; s < x.ns; ++s) names.push_back(seriesName(c, s));
        Point a = pr({xo, 0, 0.5 * zScale}), b = pr({xo, 0, 1.5 * zScale});
        seriesStep = labelStep(x, names, ss, false, std::hypot(b.x - a.x, b.y - a.y));
    }
    if (ss.labelPosition)
        for (int s = 0; s < x.ns; ++s) {
            if (!showLabel(s, x.ns, seriesStep)) continue;
            Point p = pr({xo, 0, (s + 0.5) * zScale});
            x.scene.add(textOp(seriesName(c, s), ss.labelText, {valuesLeft ? p.x + 4 : p.x - 4, p.y}, valuesLeft ? 0 : 2, 1, 0,
                               x.id, kPartLabel, 1));
        }

    bool lighting = c.option(ChartSpec::kOption3DLighting, 0) == 1;
    bool shadows = c.option(ChartSpec::kOption3DShadow, 0) == 1;
    int shape = c.type == k3DColumn ? std::clamp(c.option(ChartSpec::kOption3DShape, 0), 0, 3) : 0;
    std::vector<Unit> units;
    Unit* unit = nullptr;
    int32_t category = -1;  // of the faces being added, for tips
    auto beginUnit = [&](double cx, double cz, int32_t cat) {
        units.push_back({pr.groundDepth(cx, cz), {}});
        unit = &units.back();
        category = cat;
    };
    // Lit: 0 by option 33, 1 always (curved sides of column shapes). Seam: the outline in the
    // face's own colour, so neighbouring faces of one surface show no hairline gap between them.
    auto addFace = [&](std::vector<P3> pts, FillStyle f, LineStyle l, int32_t pt, int32_t ps, bool alwaysLit = false,
                       bool seam = false) {
        if (pts.size() < 3) return;
        if (lighting || alwaysLit) f.color = lit(f.color, lightFactor(pr, faceNormal(pts), centroid(pts)));
        if (seam) l = {kPatternSolid, f.color, 0.75};
        double d = 0;
        for (auto p : pts) d += pr.depth(p);
        d /= double(pts.size());
        Face face;
        face.pts = std::move(pts);
        face.fill = f;
        face.line = l;
        face.partType = pt;
        face.partSpecifics = ps;
        face.depth = d;
        face.category = category;
        unit->faces.push_back(std::move(face));
    };
    auto addLine = [&](P3 a, P3 b, const LineStyle& l, int32_t pt, int32_t ps) {
        Face face;
        face.kind = Face::Line;
        face.pts = {a, b};
        face.line = l;
        face.partType = pt;
        face.partSpecifics = ps;
        face.category = category;
        unit->faces.push_back(std::move(face));
    };
    // Faces drawn on the floor, after the walls and before everything standing on it.
    std::vector<Face> floorFaces;
    auto addShadow = [&](const std::vector<P3>& base, double height) {
        if (!shadows || height <= 0) return;
        // Cast onto the floor by a light high above, behind the viewer's left shoulder: to the
        // right on screen and a little towards the viewer, so that it shows; clipped to the floor.
        P3 th = normalized({pr.toward.x, 0, pr.toward.z});
        P3 off = (P3{pr.right.x, 0, pr.right.z} * 0.35 + th * 0.2) * height;
        std::vector<P3> pts;
        for (auto p : base) {
            pts.push_back({p.x, 0, p.z});
            pts.push_back({p.x + off.x, 0, p.z + off.z});
        }
        std::vector<P3> poly = floorHull(pts);
        // Clip to the floor rectangle [0, W] x [0, D].
        auto clip = [](const std::vector<P3>& in, bool alongX, double level, bool keepAbove) {
            std::vector<P3> out;
            auto v = [&](P3 p) { return alongX ? p.x : p.z; };
            for (size_t i = 0; i < in.size(); ++i) {
                P3 a = in[i], b = in[(i + 1) % in.size()];
                bool ina = keepAbove ? v(a) >= level : v(a) <= level, inb = keepAbove ? v(b) >= level : v(b) <= level;
                if (ina) out.push_back(a);
                if (ina != inb) {
                    double t = (level - v(a)) / (v(b) - v(a));
                    out.push_back({a.x + (b.x - a.x) * t, 0, a.z + (b.z - a.z) * t});
                }
            }
            return out;
        };
        poly = clip(clip(clip(clip(poly, true, 0, true), true, W, false), false, 0, true), false, D, false);
        if (poly.size() < 3) return;
        Face f;
        f.pts = poly;
        f.fill = {kPatternSolid, kBlack};
        f.line = {kPatternNone, kBlack, 0};
        f.opacity = 0.18;
        floorFaces.push_back(std::move(f));
    };
    // Value labels of lines and areas, drawn over everything (the others go with their unit).
    std::vector<ValueLabel> valueLabels;
    bool wantLabels = c.values.position > 0 && !surface;

    double catPct = std::clamp(c.option(3, 70), 1, 100) / 100.0;
    double serPct = c.type == k3DColumn ? std::clamp(c.option(4, 70), 1, 100) / 100.0
                    : c.type == k3DTriangle ? std::clamp(c.option(4, 70), 1, 100) / 100.0
                    : std::clamp(c.option(2, 70), 1, 100) / 100.0;
    bool topsOnly = (c.type == k3DColumn && c.option(5, 0) == 1) || (surface && c.option(1, 0) == 1);
    bool fancySurface = surface && (surfaceColors != 0 || smoothing != 0 || extras != 0);
    for (int s = x.ns - 1; s >= 0; --s) {
        const SeriesStyle& st = seriesStyle(c, s);
        // Without lighting the faces keep the legacy shades: front (or back) the series colour,
        // sides darker, tops lighter. With lighting each face starts from the series colour.
        FillStyle front = st.fill;
        FillStyle side = lighting ? st.fill : FillStyle{st.fill.pattern, shade(st.fill.color, 0.72)};
        FillStyle top = lighting ? st.fill : FillStyle{st.fill.pattern, tint(st.fill.color, 0.3)};
        LineStyle edge{kPatternSolid, shade(st.fill.color, 0.5), 0.5};
        double z0 = (s + (1 - serPct) / 2) * zScale, z1 = (s + 1 - (1 - serPct) / 2) * zScale;
        double zc = (s + 0.5) * zScale;
        int32_t spec = (s + 1) * 100;
        if (c.type == k3DColumn) {
            for (int i = 0; i < x.nc; ++i) {
                if (!c.data.has(s, i)) continue;
                double x0 = i + (1 - catPct) / 2, x1 = i + 1 - (1 - catPct) / 2, xm = i + 0.5, zm = (z0 + z1) / 2;
                double ya = y0, yb = yOf(c.data.value(s, i));
                double lo = std::min(ya, yb), hi = std::max(ya, yb);
                beginUnit(i + 0.5, zc, i);
                if (wantLabels) unit->labels.push_back({s, i, {{x0, lo, z0}, {x1, lo, z0}, {x0, lo, z1}, {x1, lo, z1},
                                                              {x0, hi, z0}, {x1, hi, z0}, {x0, hi, z1}, {x1, hi, z1}}});
                if (shape == 0) {
                    addShadow({{x0, 0, z0}, {x1, 0, z0}, {x1, 0, z1}, {x0, 0, z1}}, hi);
                    if (!topsOnly) {
                        int sx = pr.side(0, x0, x1), sz = pr.side(2, z0, z1);
                        if (sz) {
                            double zf = sz < 0 ? z0 : z1;
                            addFace({{x0, lo, zf}, {x1, lo, zf}, {x1, hi, zf}, {x0, hi, zf}}, front, edge, kPartSeries, spec + 1);
                        }
                        if (sx) {
                            double xf = sx > 0 ? x1 : x0;
                            addFace({{xf, lo, z0}, {xf, lo, z1}, {xf, hi, z1}, {xf, hi, z0}}, side, edge, kPartSeries, spec + 3);
                        }
                    }
                    addFace({{x0, hi, z0}, {x1, hi, z0}, {x1, hi, z1}, {x0, hi, z1}}, top, edge, kPartSeries, spec + 4);
                    continue;
                }
                // Option 35: cylinder, cone or pyramid in the column's footprint. Cones and
                // pyramids rise from the zero line to the value (pointing down for negatives).
                double rx = (x1 - x0) / 2, rz = (z1 - z0) / 2;
                std::vector<P3> base;
                if (shape == 3) base = {{x0, ya, z0}, {x1, ya, z0}, {x1, ya, z1}, {x0, ya, z1}};
                else
                    for (int k = 0; k < 32; ++k) {
                        double t = 2 * kPi * k / 32;
                        base.push_back({xm + rx * std::cos(t), ya, zm + rz * std::sin(t)});
                    }
                addShadow(base, hi);
                P3 axis{xm, (lo + hi) / 2, zm};
                // Outward normal of a side face: away from the column's axis.
                auto outward = [&](const std::vector<P3>& pts) {
                    P3 n = faceNormal(pts), m = centroid(pts);
                    P3 away{m.x - axis.x, 0, m.z - axis.z};
                    return dot(n, away) < 0 ? n * -1 : n;
                };
                size_t n = base.size();
                if (shape == 1) {  // cylinder: side bands, then the top
                    for (size_t k = 0; k < n && !topsOnly; ++k) {
                        P3 a = base[k], b = base[(k + 1) % n];
                        std::vector<P3> q{{a.x, lo, a.z}, {b.x, lo, b.z}, {b.x, hi, b.z}, {a.x, hi, a.z}};
                        if (pr.sees(centroid(q), outward(q))) addFace(q, front, edge, kPartSeries, spec + 3, true, true);
                    }
                    std::vector<P3> cap;
                    for (auto p : base) cap.push_back({p.x, hi, p.z});
                    addFace(cap, top, edge, kPartSeries, spec + 4);
                } else {  // cone or pyramid: triangles to the apex
                    P3 apex{xm, yb, zm};
                    for (size_t k = 0; k < n; ++k) {
                        std::vector<P3> t{base[k], base[(k + 1) % n], apex};
                        if (pr.sees(centroid(t), outward(t)))
                            addFace(t, front, edge, kPartSeries, shape == 3 ? spec + (k % 2 ? 3 : 1) : spec + 3, true, shape == 2);
                    }
                    if (yb < ya) addFace(base, top, edge, kPartSeries, spec + 4);  // the base, on top
                }
            }
        } else if (c.type == k3DLine || c.type == k3DArea) {
            for (int i = 0; wantLabels && i < x.nc; ++i)
                if (c.data.has(s, i)) valueLabels.push_back({s, i, {{i + 0.5, yOf(c.data.value(s, i)), zc}}});
            for (int i = 0; i + 1 < x.nc; ++i) {
                if (!c.data.has(s, i) || !c.data.has(s, i + 1)) continue;
                double xa = i + 0.5, xb = i + 1.5;
                double ya = yOf(c.data.value(s, i)), yb = yOf(c.data.value(s, i + 1));
                int sz = pr.side(2, z0, z1), sx = pr.side(0, xa, xb);
                double zf = sz > 0 ? z1 : z0;
                beginUnit(i + 1, zc, i);
                addFace({{xa, ya, z0}, {xb, yb, z0}, {xb, yb, z1}, {xa, ya, z1}}, top, edge, kPartSeries, spec + 4);
                if (sz && c.type == k3DArea) addFace({{xa, y0, zf}, {xb, y0, zf}, {xb, yb, zf}, {xa, ya, zf}}, front, edge, kPartSeries, spec + 1);
                else if (sz) addFace({{xa, ya - 0.04 * H, zf}, {xb, yb - 0.04 * H, zf}, {xb, yb, zf}, {xa, ya, zf}}, front, edge, kPartSeries, spec + 1);
                // The area's end on the side that faces the viewer
                bool first = i == 0 || !c.data.has(s, i - 1), last = i + 2 >= x.nc || !c.data.has(s, i + 2);
                if (c.type == k3DArea && sx > 0 && last)
                    addFace({{xb, y0, z0}, {xb, y0, z1}, {xb, yb, z1}, {xb, yb, z0}}, side, edge, kPartSeries, spec + 3);
                if (c.type == k3DArea && sx < 0 && first)
                    addFace({{xa, y0, z1}, {xa, y0, z0}, {xa, ya, z0}, {xa, ya, z1}}, side, edge, kPartSeries, spec + 3);
            }
        } else if (surface && !fancySurface) {
            if (s + 1 >= x.ns) continue;
            for (int i = 0; i + 1 < x.nc; ++i) {
                double za = (s + 0.5) * zScale, zb2 = (s + 1.5) * zScale;
                double xa = i + 0.5, xb = i + 1.5;
                auto yv = [&](int ss2, int ii) { return c.data.has(ss2, ii) ? yOf(c.data.value(ss2, ii)) : y0; };
                double avg = (yv(s, i) + yv(s, i + 1) + yv(s + 1, i) + yv(s + 1, i + 1)) / 4 / H;
                Color base = seriesStyle(c, 0).fill.color;
                FillStyle f{kPatternSolid, avg > 0.5 ? tint(base, (avg - 0.5)) : shade(base, 0.6 + avg * 0.8)};
                beginUnit(i + 1, s + 1, i);
                addFace({{xa, yv(s, i), za}, {xb, yv(s, i + 1), za}, {xb, yv(s + 1, i + 1), zb2}, {xa, yv(s + 1, i), zb2}}, f, edge,
                        kPartSeries, spec + 4);
            }
        } else if (c.type == k3DTriangle) {
            bool flipped = c.option(1, 0) == 1, plotZero = c.option(2, 0) == 1;
            for (int i = 0; i < x.nc; ++i) {
                if (!c.data.has(s, i)) continue;
                double v = c.data.value(s, i);
                if (v == 0 && !plotZero) continue;
                double x0 = i + 0.1, x1 = i + 0.9, xm = i + 0.5, zm = (z0 + z1) / 2;
                double yb = yOf(v);
                int sx = pr.side(0, x0, x1), sz = pr.side(2, z0, z1);
                double xf = sx > 0 ? x1 : x0, zf = sz > 0 ? z1 : z0;
                beginUnit(xm, zc, i);
                if (wantLabels) unit->labels.push_back({s, i, {{xm, yb, zm}, {xm, y0, zm}}});
                if (flipped) {
                    addFace({{x0, yb, zm}, {x1, yb, zm}, {xm, y0, zm}}, front, edge, kPartSeries, spec + 1);
                } else {
                    addShadow({{x0, 0, z0}, {x1, 0, z0}, {x1, 0, z1}, {x0, 0, z1}}, yb);
                    if (sz) addFace({{x0, y0, zf}, {x1, y0, zf}, {xm, yb, zm}}, front, edge, kPartSeries, spec + 1);
                    if (sx) addFace({{xf, y0, z0}, {xf, y0, z1}, {xm, yb, zm}}, side, edge, kPartSeries, spec + 3);
                }
            }
        } else if (c.type == k3DSpike) {
            bool square = c.option(1, 0) == 1;
            for (int i = 0; i < x.nc; ++i) {
                if (!c.data.has(s, i)) continue;
                double xm = i + 0.5, zm = (s + 0.5) * zScale, yv = yOf(c.data.value(s, i));
                beginUnit(xm, zm, i);
                if (wantLabels) unit->labels.push_back({s, i, {{xm, yv, zm}}});
                addShadow({{xm - 0.05, 0, zm - 0.05}, {xm + 0.05, 0, zm - 0.05}, {xm + 0.05, 0, zm + 0.05}, {xm - 0.05, 0, zm + 0.05}}, yv);
                Face f;
                f.kind = Face::Spike;
                f.pts = {{xm, y0, zm}, {xm, yv, zm}};
                f.fill = front;
                f.fill.pattern = square ? -2 : -1;  // marker head
                f.line = st.line;
                f.line.width = std::max(1.5, f.line.width);
                f.partType = kPartSeries;
                f.partSpecifics = spec + 1;
                f.depth = pr.depth({xm, 0, zm});
                f.category = i;
                unit->faces.push_back(f);
            }
        }
    }

    if (fancySurface && x.ns >= 2 && x.nc >= 2) {
        // A smooth (Catmull-Rom) surface through the data, subdivided 2^smoothing times per
        // cell, as triangles: coloured by value bands (36 = 1) or the legacy shades, with
        // contour lines at the major ticks (38 & 1) and a map on the floor (38 & 2).
        int sub = 1 << smoothing;
        auto at = [&](int s, int i) {
            s = std::clamp(s, 0, x.ns - 1);
            i = std::clamp(i, 0, x.nc - 1);
            return c.data.has(s, i) ? yOf(c.data.value(s, i)) : y0;
        };
        auto heightAt = [&](double u, double v) {  // u along categories, v along series
            int i = std::min(int(u), x.nc - 2), s = std::min(int(v), x.ns - 2);
            double tu = u - i, tv = v - s;
            double rows[4];
            for (int k = 0; k < 4; ++k) {
                int ss2 = s - 1 + k;
                rows[k] = catmullRom(at(ss2, i - 1), at(ss2, i), at(ss2, i + 1), at(ss2, i + 2), tu);
            }
            return std::clamp(catmullRom(rows[0], rows[1], rows[2], rows[3], tv), 0.0, H);
        };
        int nu = (x.nc - 1) * sub, nv = (x.ns - 1) * sub;
        auto point = [&](int a, int b) {
            double u = double(a) / sub, v = double(b) / sub;
            return P3{0.5 + u, heightAt(u, v), (0.5 + v) * zScale};
        };
        Color base = seriesStyle(c, 0).fill.color;
        LineStyle edge{kPatternSolid, shade(base, 0.5), 0.5};
        LineStyle contourLine{kPatternSolid, makeColor(0x33, 0x33, 0x33), 0.75};
        std::vector<double> levelY;
        for (double v : levels) levelY.push_back(yOf(v));
        auto bandColor = [&](size_t k) { return ChartSpec::paletteColor(palette, k); };
        // Faces at the floor for the floor map: bands, then contour lines.
        std::vector<Face> floorLines;
        auto flat = [](std::vector<P3> pts) {
            for (auto& p : pts) p.y = 0;
            return pts;
        };
        for (int b = 0; b < nv; ++b)
            for (int a = 0; a < nu; ++a) {
                int s = std::min(b / sub, x.ns - 2), i = std::min(a / sub, x.nc - 2);
                int32_t spec = (s + 1) * 100 + 4;
                beginUnit(0.5 + (a + 0.5) / sub, (0.5 + (b + 0.5) / sub) * zScale, i);
                P3 p00 = point(a, b), p10 = point(a + 1, b), p11 = point(a + 1, b + 1), p01 = point(a, b + 1);
                for (const auto& tri : {std::vector<P3>{p00, p10, p11}, std::vector<P3>{p00, p11, p01}}) {
                    if (surfaceColors == 1 && levelY.size() >= 2) {
                        for (size_t k = 0; k + 1 < levelY.size(); ++k) {
                            double lo = k == 0 ? -1e9 : levelY[k], hi = k + 2 == levelY.size() ? 1e9 : levelY[k + 1];
                            std::vector<P3> piece = clipY(tri, lo, hi);
                            if (piece.empty()) continue;
                            addFace(piece, {kPatternSolid, bandColor(k)}, edge, kPartSeries, spec, false, true);
                            if (floorMap) {
                                Face f;
                                f.pts = flat(piece);
                                f.fill = {kPatternSolid, tint(bandColor(k), 0.35)};
                                f.line = {kPatternSolid, f.fill.color, 0.75};
                                floorFaces.push_back(std::move(f));
                            }
                        }
                    } else {
                        double avg = (tri[0].y + tri[1].y + tri[2].y) / 3 / H;
                        FillStyle f{kPatternSolid, avg > 0.5 ? tint(base, (avg - 0.5)) : shade(base, 0.6 + avg * 0.8)};
                        addFace(tri, f, edge, kPartSeries, spec, false, smoothing > 0);
                    }
                    // Contour lines: where each tick level crosses the triangle.
                    if (contours || floorMap)
                        for (double ly : levelY) {
                            std::vector<P3> cut;
                            for (int e = 0; e < 3; ++e) {
                                P3 p = tri[size_t(e)], q = tri[size_t((e + 1) % 3)];
                                if ((p.y - ly) * (q.y - ly) < 0) {
                                    double t = (ly - p.y) / (q.y - p.y);
                                    cut.push_back({p.x + (q.x - p.x) * t, ly, p.z + (q.z - p.z) * t});
                                }
                            }
                            if (cut.size() != 2) continue;
                            if (contours) addLine(cut[0], cut[1], contourLine, kPartSeries, spec);
                            if (floorMap) {
                                Face f;
                                f.kind = Face::Line;
                                f.pts = flat(cut);
                                f.line = {kPatternSolid, makeColor(0x66, 0x66, 0x66), 0.5};
                                floorLines.push_back(std::move(f));
                            }
                        }
                }
            }
        for (auto& f : floorLines) floorFaces.push_back(std::move(f));
    }

    // Floor: the surface's map and the shadows, clipped to nothing but drawn on the floor.
    for (const auto& f : floorFaces) {
        if (f.kind == Face::Line) {
            x.scene.add(lineOp(pr(f.pts[0]), pr(f.pts[1]), f.line, x.id, kPartPlot, 3));
            continue;
        }
        DrawOp& op = x.scene.add(polyOp(project(f.pts), true, &f.fill, &f.line, x.id, kPartPlot, 3));
        op.opacity = f.opacity;
    }

    auto drawLabel = [&](const ValueLabel& l) {
        Rect box{1e300, 1e300, -1e300, -1e300};
        for (auto p : l.pts) {
            Point q = pr(p);
            box = {std::min(box.l, q.x), std::min(box.t, q.y), std::max(box.r, q.x), std::max(box.b, q.y)};
        }
        pointLabel(x, l.s, l.i, box, true);
    };
    std::stable_sort(units.begin(), units.end(), [](const Unit& a, const Unit& b) { return a.depth > b.depth; });
    for (auto& u : units) {
        std::stable_sort(u.faces.begin(), u.faces.end(), [](const Face& a, const Face& b) {
            // Lines (contours) after the faces they lie on.
            if ((a.kind == Face::Line) != (b.kind == Face::Line)) return b.kind == Face::Line;
            return a.depth > b.depth;
        });
        for (const auto& f : u.faces) {
            if (f.kind == Face::Spike) {
                Point a = pr(f.pts[0]), b = pr(f.pts[1]);
                x.scene.add(lineOp(a, b, f.line, x.id, f.partType, f.partSpecifics)).category = f.category;
                double r = 3.5;
                FillStyle head{kPatternSolid, f.line.color};
                DrawOp h = rectOp({b.x - r, b.y - r, b.x + r, b.y + r}, &head, nullptr, x.id, f.partType, f.partSpecifics);
                if (f.fill.pattern == -1) h.kind = DrawOp::Kind::Oval;
                h.category = f.category;
                x.scene.add(h);
                continue;
            }
            if (f.kind == Face::Line) {
                x.scene.add(lineOp(pr(f.pts[0]), pr(f.pts[1]), f.line, x.id, f.partType, f.partSpecifics)).category = f.category;
                continue;
            }
            x.scene.add(polyOp(project(f.pts), true, &f.fill, &f.line, x.id, f.partType, f.partSpecifics)).category = f.category;
        }
        for (const auto& l : u.labels) drawLabel(l);
    }

    for (const auto& l : valueLabels) drawLabel(l);

    // In perspective, near columns can reach past the walls' edges: the axis labels go on top.
    if (pr.persp)
        std::stable_partition(x.scene.ops.begin() + std::ptrdiff_t(firstOp), x.scene.ops.end(),
                              [](const DrawOp& op) { return !(op.kind == DrawOp::Kind::Text && op.partType == kPartLabel); });

    // Option 38 & 4: the colour scale of the value bands, beside the chart.
    if (!scaleBox.empty() && levels.size() >= 2) {
        size_t bands = levels.size() - 1;
        double bandH = scaleBox.height() / double(bands);
        for (size_t k = 0; k < bands; ++k) {
            double b = scaleBox.b - bandH * double(k);
            FillStyle f{kPatternSolid, ChartSpec::paletteColor(palette, k)};
            LineStyle l{kPatternSolid, makeColor(0x88, 0x88, 0x88), 0.5};
            x.scene.add(rectOp({scaleBox.l, b - bandH, scaleBox.l + 12, b}, &f, &l, x.id, kPartLegend, 0));
        }
        for (size_t k = 0; k < levels.size(); ++k)
            x.scene.add(textOp(formatNumber(levels[k], vs.labelFormat), vs.labelText,
                               {scaleBox.l + 16, scaleBox.b - bandH * double(k)}, 0, 1, 0, x.id, kPartLegend, 0));
    }
}

}  // namespace

std::vector<Point> shapeLine(const std::vector<Point>& pts, int shape, bool alongY) { return shapedLine(pts, shape, alongY); }
std::vector<std::string> legendDefaults(const ChartSpec& c, int32_t language) {
    return defaultLegendItems(c, language);
}

int sturgesBins(size_t n) { return n <= 1 ? 1 : int(std::ceil(std::log2(double(n)))) + 1; }

std::vector<int32_t> histogramBins(const std::vector<double>& values, int bins, double& lo, double& width) {
    bins = std::max(1, bins);
    lo = 0, width = 1;
    if (values.empty()) return std::vector<int32_t>(size_t(bins), 0);
    lo = *std::min_element(values.begin(), values.end());
    double hi = *std::max_element(values.begin(), values.end());
    width = hi > lo ? (hi - lo) / bins : 1.0;
    if (!(hi > lo)) lo -= width * bins / 2;  // all equal: centred in the middle bin
    std::vector<int32_t> counts(size_t(bins), 0);
    for (double v : values) ++counts[size_t(binIndex(v, lo, width, bins))];
    return counts;
}

int binIndex(double v, double lo, double width, int bins) {
    int b = width > 0 ? int(std::floor((v - lo) / width + 1e-9)) : 0;
    return std::clamp(b, 0, std::max(1, bins) - 1);  // the largest value falls in the last bin
}

namespace {
double quantile(const std::vector<double>& sorted, double p) {
    double h = (double(sorted.size()) - 1) * p;
    size_t k = size_t(std::floor(h));
    double frac = h - double(k);
    return k + 1 < sorted.size() ? sorted[k] + (sorted[k + 1] - sorted[k]) * frac : sorted[k];
}
}  // namespace

BoxStats boxStats(std::vector<double> v, int whiskers) {
    BoxStats b;
    b.count = int32_t(v.size());
    if (v.empty()) return b;
    std::sort(v.begin(), v.end());
    b.q1 = quantile(v, 0.25), b.median = quantile(v, 0.5), b.q3 = quantile(v, 0.75);
    b.mean = std::accumulate(v.begin(), v.end(), 0.0) / double(v.size());
    b.low = v.front(), b.high = v.back();
    if (whiskers == 1) {
        double iqr = b.q3 - b.q1, fenceLo = b.q1 - 1.5 * iqr, fenceHi = b.q3 + 1.5 * iqr;
        b.low = b.q1, b.high = b.q3;
        for (double x : v) {
            if (x < fenceLo || x > fenceHi) b.outliers.push_back(x);
            else b.low = std::min(b.low, x), b.high = std::max(b.high, x);
        }
    }
    return b;
}

std::string chartTipText(const ChartSpec& c, int32_t s, int32_t i) {
    std::string text = seriesName(c, s);
    if (i < 0 || !c.data.has(s, i)) return text;
    double v = c.data.value(s, i), total = 0;
    for (int k = 0; k < c.data.seriesCount(); ++k)
        if (c.data.has(k, i)) total += std::fabs(c.data.value(k, i));
    std::string value = c.data.valuesAreDates ? formatDate(v, c.tips.format) : formatNumber(v, c.tips.format);
    std::string pct = formatNumber(total != 0 ? std::fabs(v) / total : 0, "0%");
    std::string shown = c.tips.contents == 1 ? pct : c.tips.contents == 2 ? value + " (" + pct + ")" : value;
    return text + ", " + categoryName(c, i) + ": " + shown;
}

// --------------------------------------------------------------------------------------------
// Public API

double EstimatingMeasurer::width(const std::string& utf8, const TextStyle& style) {
    double w = 0;
    for (size_t i = 0; i < utf8.size();) {
        unsigned char ch = (unsigned char)utf8[i];
        size_t j = nextCodepoint(utf8, i);
        w += (ch >= 0xE0) ? 1.0 : (ch == ' ' ? 0.3 : 0.56);
        i = j;
    }
    return w * style.size * ((style.style & kStyleBold) ? 1.06 : 1.0);
}

size_t utf8Length(const std::string& s) {
    size_t n = 0;
    for (size_t i = 0; i < s.size(); i = nextCodepoint(s, i)) ++n;
    return n;
}

std::string utf8Substr(const std::string& s, size_t start, size_t count) {
    size_t i = 0, k = 0;
    while (i < s.size() && k < start) {
        i = nextCodepoint(s, i);
        ++k;
    }
    size_t j = i;
    size_t m = 0;
    while (j < s.size() && m < count) {
        j = nextCodepoint(s, j);
        ++m;
    }
    return s.substr(i, j - i);
}

std::vector<std::string> wrapText(const std::string& utf8, double width, const TextStyle& style, TextMeasurer& m) {
    std::vector<std::string> lines;
    std::string para;
    auto flushPara = [&](const std::string& p) {
        if (p.empty()) {
            lines.push_back("");
            return;
        }
        std::string line;
        size_t i = 0;
        size_t lastBreak = std::string::npos;
        while (i < p.size()) {
            size_t j = nextCodepoint(p, i);
            std::string candidate = line + p.substr(i, j - i);
            if (!line.empty() && m.width(candidate, style) > width) {
                if (lastBreak != std::string::npos && lastBreak > 0) {
                    lines.push_back(line.substr(0, lastBreak));
                    line = line.substr(lastBreak + 1) + p.substr(i, j - i);
                } else {
                    lines.push_back(line);
                    line = p.substr(i, j - i);
                }
                lastBreak = std::string::npos;
            } else {
                line = candidate;
            }
            if (p[i] == ' ') lastBreak = line.size() - 1;
            i = j;
        }
        lines.push_back(line);
    };
    for (char ch : utf8) {
        if (ch == '\r' || ch == '\n') {
            flushPara(para);
            para.clear();
        } else {
            para += ch;
        }
    }
    flushPara(para);
    return lines;
}

std::vector<StyledLine> layoutStyledText(const std::string& text, const std::vector<StyleRun>& runs,
                                         const TextStyle& base, double width, TextMeasurer& m) {
    // The characters and the style of each.
    std::vector<std::string> chars;
    for (size_t i = 0; i < text.size();) {
        size_t j = nextCodepoint(text, i);
        chars.push_back(text.substr(i, j - i));
        i = j;
    }
    std::vector<TextStyle> styles(chars.size(), base);
    for (const auto& r : runs)
        for (int32_t i = std::max(0, r.start); i < r.start + r.length && size_t(i) < chars.size(); ++i) styles[size_t(i)] = r.style;
    // A line from characters [a, b): spans of one style each, their widths and the line height.
    auto makeLine = [&](size_t a, size_t b, size_t next) {
        StyledLine line;
        line.start = int32_t(a);
        line.length = int32_t(b - a);
        line.next = int32_t(next);
        for (size_t i = a; i < b;) {
            size_t j = i;
            StyledSpan span;
            span.style = styles[i];
            span.start = int32_t(i);
            while (j < b && styles[j] == span.style) span.text += chars[j++];
            span.length = int32_t(j - i);
            span.width = m.width(span.text, span.style);
            line.width += span.width;
            line.height = std::max(line.height, m.lineHeight(span.style));
            line.spans.push_back(std::move(span));
            i = j;
        }
        if (line.spans.empty()) {
            // An empty line is as tall as the text typed there would be.
            const TextStyle& s = a > 0 && a - 1 < styles.size() ? styles[a - 1] : a < styles.size() ? styles[a] : base;
            line.height = m.lineHeight(s);
        }
        return line;
    };
    auto measure = [&](size_t a, size_t b) {
        double w = 0;
        for (size_t i = a; i < b;) {
            size_t j = i;
            std::string piece;
            while (j < b && styles[j] == styles[i]) piece += chars[j++];
            w += m.width(piece, styles[i]);
            i = j;
        }
        return w;
    };
    std::vector<StyledLine> lines;
    size_t start = 0;
    for (size_t i = 0; i <= chars.size(); ++i) {
        bool end = i == chars.size();
        if (!end && chars[i] != "\n" && chars[i] != "\r") continue;
        // A paragraph [start, i), wrapped as wrapText does: at the last space, else anywhere.
        size_t lineStart = start, lastBreak = SIZE_MAX;
        for (size_t k = start; k < i; ++k) {
            if (k > lineStart && measure(lineStart, k + 1) > width) {
                if (lastBreak != SIZE_MAX && lastBreak > lineStart) {
                    lines.push_back(makeLine(lineStart, lastBreak, lastBreak + 1));  // the space is dropped
                    lineStart = lastBreak + 1;
                } else {
                    lines.push_back(makeLine(lineStart, k, k));
                    lineStart = k;
                }
                lastBreak = SIZE_MAX;
            }
            if (chars[k] == " ") lastBreak = k;
        }
        lines.push_back(makeLine(lineStart, i, end ? i : i + 1));
        start = i + 1;
    }
    return lines;
}

static Rect chartLayoutInternal(const Object& o, Scene& scene, TextMeasurer& m) {
    const ChartSpec& spec = *o.chart;
    ChartSpec c = spec;
    c.ensureSeriesStyles();
    Ctx x{o, c, scene, m, o.bounds.normalized(), {}, o.id, c.data.categoryCount(), c.data.seriesCount()};
    // Chart background and frame
    x.scene.add(rectOp(x.bounds, &o.fill, &o.line, o.id, 0, 0));
    Rect avail = x.bounds.inset(8, 8);
    Rect legendProbe = avail;
    std::vector<TitleBox> titles;
    reserveTitles(x, avail, titles);
    Rect outerForTitles = x.bounds.inset(8, 8);
    // Legend after titles (legend reduces the available area further)
    Rect beforeLegend = avail;
    layoutLegend(x, avail, false);
    (void)legendProbe;
    switch (c.type) {
        case kPie: layoutPie(x, avail); break;
        case kPolar: layoutPolar(x, avail); break;
        case kXY: layoutXY(x, avail); break;
        case kBubble: layoutBubble(x, avail); break;
        case kWaterfall: layoutWaterfall(x, avail); break;
        case kStock: layoutStock(x, avail); break;
        case kHistogram: layoutHistogram(x, avail); break;
        case kBoxPlot: layoutBoxPlot(x, avail); break;
        case kHeatMap: layoutHeatMap(x, avail); break;
        default:
            if (is3D(c.type)) layout3D(x, avail);
            else layoutCategoryChart(x, avail);
            break;
    }
    drawTitles(x, outerForTitles, titles);
    Rect legendAvail = beforeLegend;
    layoutLegend(x, legendAvail, true);
    return x.plot;
}

void layoutChart(const Object& o, Scene& scene, TextMeasurer& m) {
    if (!o.chart) return;
    chartLayoutInternal(o, scene, m);
}

Rect chartPlotRect(const Object& o, TextMeasurer& m, int32_t language) {
    if (!o.chart) return {};
    Scene scratch;
    scratch.language = language;
    return chartLayoutInternal(o, scratch, m);
}

static bool inPolygon(const std::vector<PathCommand>& path, Point p) {
    bool inside = false;
    std::vector<Point> pts;
    for (const auto& c : path)
        if (c.verb != PathCommand::Close) pts.push_back(c.p);
    for (size_t i = 0, j = pts.size() - 1; i < pts.size(); j = i++) {
        if (((pts[i].y > p.y) != (pts[j].y > p.y)) &&
            (p.x < (pts[j].x - pts[i].x) * (p.y - pts[i].y) / (pts[j].y - pts[i].y + 1e-12) + pts[i].x))
            inside = !inside;
    }
    return inside;
}

static double segDistance(Point p, Point a, Point b) {
    double dx = b.x - a.x, dy = b.y - a.y;
    double len = dx * dx + dy * dy;
    double t = len > 0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / len, 0.0, 1.0) : 0;
    double qx = a.x + t * dx - p.x, qy = a.y + t * dy - p.y;
    return std::sqrt(qx * qx + qy * qy);
}

bool hitTestChart(const Object& o, Point p, TextMeasurer& m, int32_t& partType, int32_t& partSpecifics, int32_t* category,
                  int32_t language) {
    if (!o.chart) return false;
    Scene scene;
    scene.language = language;
    chartLayoutInternal(o, scene, m);
    for (size_t k = scene.ops.size(); k-- > 0;) {
        const DrawOp& op = scene.ops[k];
        if (op.partType == 0) continue;
        bool hit = false;
        switch (op.kind) {
            case DrawOp::Kind::Path:
                hit = (op.hasFill && op.path.size() > 2) ? inPolygon(op.path, p) : false;
                if (!hit)
                    for (size_t i = 1; i < op.path.size() && !hit; ++i)
                        if (op.path[i].verb == PathCommand::Line) hit = segDistance(p, op.path[i - 1].p, op.path[i].p) < 3;
                break;
            case DrawOp::Kind::Line: hit = segDistance(p, op.a, op.b) < 3; break;
            case DrawOp::Kind::Text: {
                double w = m.width(op.text, op.textStyle), h = m.lineHeight(op.textStyle);
                double l = op.anchor.x - (op.hAlign == 1 ? w / 2 : op.hAlign == 2 ? w : 0);
                double t = op.anchor.y - (op.vAlign == 1 ? h / 2 : op.vAlign == 2 ? h : 0);
                if (op.rotation != 0) {
                    hit = Rect{op.anchor.x - h, op.anchor.y - w / 2, op.anchor.x + h, op.anchor.y + w / 2}.contains(p);
                } else {
                    hit = Rect{l, t, l + w, t + h}.contains(p);
                }
                break;
            }
            default: hit = op.rect.normalized().inset(-1, -1).contains(p); break;
        }
        if (hit) {
            partType = op.partType;
            partSpecifics = op.partSpecifics;
            if (category) *category = op.category;
            // Series faces map to "all sides" when queried by part (side numbers kept).
            return true;
        }
    }
    return false;
}

void appendObject(const Object& o, Scene& scene, TextMeasurer& m, bool showValues) {
    Rect b = o.bounds.normalized();
    switch (o.type) {
        case ObjectType::Rectangle: {
            DrawOp op = rectOp(b, &o.fill, &o.line, o.id);
            if (o.corner > 0) {
                op.kind = DrawOp::Kind::RoundRect;
                op.radius = o.corner;
            }
            scene.add(op);
            break;
        }
        case ObjectType::Oval: {
            DrawOp op = rectOp(b, &o.fill, &o.line, o.id);
            op.kind = DrawOp::Kind::Oval;
            scene.add(op);
            break;
        }
        case ObjectType::Line: {
            Point a = o.points.size() >= 2 ? o.points[0] : Point{o.bounds.l, o.bounds.t};
            Point c = o.points.size() >= 2 ? o.points[1] : Point{o.bounds.r, o.bounds.b};
            DrawOp op = lineOp(a, c, o.line, o.id);
            op.arrow = o.arrow;
            scene.add(op);
            break;
        }
        case ObjectType::Polygon:
            scene.add(polyOp(o.points, true, &o.fill, &o.line, o.id));
            break;
        case ObjectType::Text: {
            DrawOp bg = rectOp(b, &o.fill, &o.line, o.id);
            if (bg.hasFill || bg.hasStroke) scene.add(bg);
            DrawOp t;
            t.kind = DrawOp::Kind::Text;
            t.boxed = true;
            t.rect = b;
            t.text = displayText(o, showValues);
            t.textStyle = o.text;
            t.runs = displayRuns(o, showValues);
            t.hAlign = o.text.justification;
            t.object = o.id;
            scene.add(t);
            break;
        }
        case ObjectType::Picture: {
            DrawOp op;
            op.kind = DrawOp::Kind::Image;
            op.rect = b;
            op.image = std::make_shared<std::vector<uint8_t>>(o.image);
            op.object = o.id;
            scene.add(op);
            break;
        }
        case ObjectType::Chart: layoutChart(o, scene, m); break;
        case ObjectType::Group:
            for (const auto& c : o.children) appendObject(c, scene, m, showValues);
            break;
    }
}

void buildObjectsScene(const std::vector<const Object*>& objects, Scene& scene, TextMeasurer& m, bool showValues) {
    for (const Object* o : objects) appendObject(*o, scene, m, showValues);
}

void buildDocumentScene(const Document& doc, Scene& scene, TextMeasurer& m, const RenderOptions& options) {
    scene.width = doc.settings.width;
    scene.height = doc.settings.height;
    scene.transparentBackground = options.transparent;
    scene.language = options.language ? options.language : i18n::languageFor(doc);
    for (const auto& o : doc.objects) appendObject(o, scene, m, doc.settings.showValues != 0);
    if (options.drawSelection) {
        FillStyle black{kPatternSolid, kBlack};
        for (const auto& o : doc.objects) {
            if (!o.selected) continue;
            Rect b = o.bounds.normalized();
            const double h = 2.5;
            for (Point p : {Point{b.l, b.t}, Point{b.r, b.t}, Point{b.l, b.b}, Point{b.r, b.b}})
                scene.add(rectOp({p.x - h, p.y - h, p.x + h, p.y + h}, &black, nullptr, o.id));
        }
    }
}

}  // namespace ct

// Renderer-independent drawing representation produced by the layout engine.
// Renderers (Skia raster, PDF, SVG) consume a Scene; they never see the document model.
#pragma once

#include "Document.h"
#include "Geometry.h"

#include <memory>
#include <string>
#include <vector>

namespace ct {

struct PathCommand {
    enum Verb : uint8_t { Move, Line, Close } verb;
    Point p;
};

struct DrawOp {
    enum class Kind : uint8_t { Path, Rect, RoundRect, Oval, Text, Image, Line };
    Kind kind = Kind::Path;
    std::vector<PathCommand> path;  // Kind::Path
    Rect rect;                      // Rect/RoundRect/Oval/Image/Text box
    double radius = 0;              // RoundRect
    Point a, b;                     // Kind::Line
    int32_t arrow = 0;              // Kind::Line arrowheads (bit 1 start, 2 end)

    bool hasFill = false;
    FillStyle fill;
    bool hasStroke = false;
    LineStyle stroke;
    double opacity = 1.0;

    // Text
    std::string text;
    TextStyle textStyle;
    Point anchor;           // when !boxed: anchor point
    int32_t hAlign = 0;     // 0 left, 1 center, 2 right (relative to anchor)
    int32_t vAlign = 1;     // 0 top, 1 middle, 2 bottom, 3 baseline
    double rotation = 0;    // degrees, counter-clockwise
    bool boxed = false;     // wrap within rect (text objects)
    std::vector<StyleRun> runs;  // boxed text: styled characters (empty: all textStyle)

    // Image (encoded bytes, shared)
    std::shared_ptr<const std::vector<uint8_t>> image;
    int32_t imageMode = 0;  // 0 stretch, 1 tile

    // Hit testing
    ObjectId object = 0;
    int32_t partType = 0, partSpecifics = 0;
    int32_t category = -1;  // the data point's category (0-based) where known: 3D charts, for tips
};

struct Scene {
    double width = 0, height = 0;
    Color background = kWhite;
    bool transparentBackground = false;
    // Language of the texts the layout supplies (waterfall and stock legends, the total bar), an
    // i18n value; 0 follows 4D. buildDocumentScene sets the document's.
    int32_t language = 0;
    std::vector<DrawOp> ops;

    DrawOp& add(DrawOp op) {
        ops.push_back(std::move(op));
        return ops.back();
    }
};

// Text measurement abstraction (implemented by the renderer). A fallback estimator is used
// when no measurer is available, so layout stays deterministic in tests.
class TextMeasurer {
public:
    virtual ~TextMeasurer() = default;
    virtual double width(const std::string& utf8, const TextStyle& style) = 0;
    virtual double lineHeight(const TextStyle& style) = 0;
};

class EstimatingMeasurer : public TextMeasurer {
public:
    double width(const std::string& utf8, const TextStyle& style) override;
    double lineHeight(const TextStyle& style) override { return style.size * 1.25; }
};

struct RenderOptions {
    bool drawSelection = false;
    bool transparent = false;
    int32_t language = 0;  // the scene's language; 0 uses the document's
};

// Builds the scene for a whole document, or for the objects in the given list.
void buildDocumentScene(const Document& doc, Scene& scene, TextMeasurer& measurer, const RenderOptions& options = {});
void buildObjectsScene(const std::vector<const Object*>& objects, Scene& scene, TextMeasurer& measurer,
                       bool showValues = false);
void appendObject(const Object& object, Scene& scene, TextMeasurer& measurer, bool showValues = false);

// Chart layout
void layoutChart(const Object& chart, Scene& scene, TextMeasurer& measurer);
// Returns the plot rectangle (absolute) for a chart object.
// language: as Scene::language; it changes the legend's width, so pass the document's.
Rect chartPlotRect(const Object& chart, TextMeasurer& measurer, int32_t language = 0);
// Finds the chart part under a point (absolute coordinates); returns false when none.
// category (when given) is the 0-based category of the data point hit, or -1 when unknown.
bool hitTestChart(const Object& chart, Point p, TextMeasurer& measurer, int32_t& partType, int32_t& partSpecifics,
                  int32_t* category = nullptr, int32_t language = 0);
// A tip for a data point: "Series, Category: value", the value as the chart's tips ask (contents
// 0 value, 1 percentage of the category, 2 both; the tips' format).
std::string chartTipText(const ChartSpec& chart, int32_t series, int32_t category);

// Text helpers
std::vector<std::string> wrapText(const std::string& utf8, double width, const TextStyle& style, TextMeasurer& m);
// Text in several styles, wrapped to `width` as wrapText does. Lines carry the characters they
// show ([start, start + length) of the text; `next` starts the next line, past a dropped space
// or line break), their spans of one style, width and height (the tallest style's line height).
struct StyledSpan {
    std::string text;
    TextStyle style;
    double width = 0;
    int32_t start = 0, length = 0;
};
struct StyledLine {
    std::vector<StyledSpan> spans;
    double width = 0, height = 0;
    int32_t start = 0, length = 0, next = 0;
};
std::vector<StyledLine> layoutStyledText(const std::string& text, const std::vector<StyleRun>& runs,
                                         const TextStyle& base, double width, TextMeasurer& m);
// Chart option 23: 0 straight, 1 smooth (monotone cubic), 2 step (points along x, or y when alongY).
std::vector<Point> shapeLine(const std::vector<Point>& pts, int shape, bool alongY);
// The legend items' default texts (CT Get legend text): series, pie slices, or for the extension
// types the meaning of their colours (waterfall, stock) or the series pairs (bubble).
std::vector<std::string> legendDefaults(const ChartSpec& c, int32_t language = 0);
// Histograms (type 12): Sturges' bin count, ceil(log2 n) + 1; equal bins from the smallest value
// to the largest (the largest in the last bin), their counts, and the bin of a value.
int sturgesBins(size_t n);
std::vector<int32_t> histogramBins(const std::vector<double>& values, int bins, double& lo, double& width);
int binIndex(double v, double lo, double width, int bins);
// Box plots (type 13): quartiles by linear interpolation between order statistics (as Excel's
// QUARTILE.INC); whiskers 0 reach the extremes, 1 the farthest values within 1.5 x IQR of the box,
// the others being outliers.
struct BoxStats {
    int32_t count = 0;
    double q1 = 0, median = 0, q3 = 0, low = 0, high = 0, mean = 0;
    std::vector<double> outliers;
};
BoxStats boxStats(std::vector<double> values, int whiskers);
size_t utf8Length(const std::string& s);
std::string utf8Substr(const std::string& s, size_t start, size_t count);

}  // namespace ct

// The authoritative chart document model. Independent of the 4D SDK, Dear ImGui and Skia.
#pragma once

#include "Geometry.h"
#include "Json.h"

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace ct {

// 4D Chart error codes (Lang Ref "4D Chart Error Codes").
enum Error : int32_t {
    kOK = 0,
    kErrArea = 1,
    kErrCommand = 3,
    kErrItemDisabled = 4,
    kErrTable = 6,
    kErrField = 7,
    kErrPicture = 8,
    kErrAreaToAreaScope = 9,
    kErrSameArea = 10,
    kErrScope = 11,
    kErrObjectId = 12,
    kErrWrongObjectType = 13,
    kErrObjectIndex = 14,
    kErrNoSelection = 15,
    kErrNoObjects = 16,
    kErrFileType = 17,
    kErrOldVersion = 18,
    kErrNewerVersion = 19,
    kErrCanceled = 20,
    kErrOutside = 23,
    kErrTooManyObjects = 26,
    kErrFewCategories = 27,
    kErrManyCategories = 28,
    kErrFewSeries = 29,
    kErrManySeries = 30,
    kErrChartType = 31,
    kErrChartSizing = 32,
    kErrCategoryType = 33,
    kErrValuesType = 34,
    kErrArrayType = 35,
    kErrMultiple = 36,
    kErrBoundary = 39,
    kErrRounding = 40,
    kErrRGB = 41,
    kErrColor = 42,
    kErrColorIndex = 43,
    kErrNoClipboardPicture = 44,
    kErrNotEditing = 46,
    kErrAxis = 47,
    kErrGrid = 48,
    kErrVertices = 49,
    kErrCoordinates = 50,
    kErrObjectSize = 51,
    kErrNoAttribute = 52,
    kErrFieldType = 54,
    kErrNotForChart = 55,
    kErrDisplayItem = 62,
    kErrFont = 64,
    kErrNoRecords = 65,
    kErrChartValue = 66,
};

// Sentinel returned in output parameters on error (Lang Ref).
constexpr int32_t kUndefined = -32000;
constexpr double kMaxDocumentSize = 3500.0;
constexpr int32_t kMaxCategories = 4096;
constexpr int32_t kMaxSeries = 1024;
constexpr size_t kMaxObjects = 32000;

using ObjectId = int32_t;

enum class ObjectType : int32_t {
    Text = 1,
    Picture = 3,
    Chart = 5,
    Rectangle = 6,
    Polygon = 7,
    Oval = 8,
    Line = 10,
    Group = 11,
};

// Chart type codes (CT Chart arrays).
enum ChartType : int32_t {
    kArea = 1,
    kColumn = 2,
    kPictureChart = 3,
    kLine = 4,
    kScatter = 5,
    kPie = 6,
    kPolar = 7,
    kXY = 8,
    // Extensions (docs/chart-extensions.md)
    kBubble = 9,     // XY: series pairs of Y and bubble size
    kWaterfall = 10, // one series of changes
    kStock = 11,     // high-low, high-low-close or open-high-low-close series
    kHistogram = 12, // each series' values are observations
    kBoxPlot = 13,   // one box per series, its values the samples
    kHeatMap = 14,   // categories x series, coloured by value
    k3DColumn = 100,
    k3DLine = 101,
    k3DArea = 102,
    k3DSurface = 103,
    k3DTriangle = 104,
    k3DSpike = 105,
};

bool isValidChartType(int32_t type);
struct ChartData;
// Whether a chart's data fits its type's convention (docs/chart-extensions.md): kOK, or 29 (too few
// series) or 30 (too many) for the extension types. Legacy types accept any data.
int32_t checkChartData(int32_t type, const ChartData& data);
inline bool is3D(int32_t type) { return type >= 100; }

// Part types (Lang Ref "Part Type and Part Specifics Codes").
enum PartType : int32_t {
    kPartNone = 0,
    kPartPlot = 1,
    kPartLegend = 2,
    kPartAxis = 3,
    kPartLabel = 4,
    kPartTitle = 5,
    kPartMajorGrid = 6,
    kPartMinorGrid = 7,
    kPartSeries = 8,
    kPartValueLabels = 9,
    // Extensions (docs/chart-extensions.md)
    kPartTrend = 10,   // trend lines, partSpecifics = series * 100
    kPartConnector = 11,  // waterfall connector lines (one style per chart)
    kPartBox = 12,        // box plot median and whiskers, partSpecifics = series * 100
    kPartLeader = 13,  // pie label leader lines (one style per chart)
};

struct ScaleSpec {
    bool minAuto = true, maxAuto = true, majorAuto = true, minorAuto = true;
    double minimum = 0, maximum = 100, major = 10, minor = 2;
};

struct DateScaleSpec {
    bool minAuto = true, maxAuto = true, majorAuto = true, minorAuto = true;
    double minimum = 0, maximum = 0;  // day numbers (see DateUtil)
    int32_t majorType = 1, majorIncrement = 1, minorType = 1, minorIncrement = 1;
};

struct AxisSpec {
    int32_t minorTick = 0;  // 0 none, 1 inside, 2 outside, 3 cross
    int32_t majorTick = 2;
    double location = 0;
    int32_t reverse = 0;
    bool majorGrid = false, minorGrid = false;
    int32_t titlePosition = 0, titleOrientation = 0;
    std::string title;
    // Axis labels (CT SET LABEL ATTRIBUTES). Position: 0 none, 1 top, 2 left, 3 bottom, 4 right.
    // Orientation: 0 normal, 1 vertical, 2 rotated right, 3 rotated left, 4 staggered, 5 wrap
    // around. Frequency: show one label in n (category and series axes; -1 automatic).
    int32_t labelPosition = 3, labelOrientation = 0, labelFrequency = 1;
    std::string labelFormat;
    ScaleSpec scale;
    DateScaleSpec dateScale;
    TextStyle titleText{0, 12, kStyleBold, kBlack, kJustCenter};
    TextStyle labelText{0, 10, kStylePlain, kBlack, kJustCenter};
    LineStyle line{kPatternSolid, kBlack, 1};
    LineStyle majorGridLine{kPatternSolid, makeColor(0xBB, 0xBB, 0xBB), 0.5};
    LineStyle minorGridLine{kPatternSolid, makeColor(0xDD, 0xDD, 0xDD), 0.25};
};

struct LegendSpec {
    int32_t display = 1, orientation = 1, reverseOrder = 0, reverseKey = 0;
    int32_t location = 6, hOffset = 0, vOffset = 0;
    TextStyle text{0, 10, kStylePlain, kBlack, kJustLeft};
    FillStyle fill{kPatternSolid, kWhite};
    LineStyle line{kPatternNone, kBlack, 1};
    std::map<int32_t, std::string> texts;  // custom legend text by 1-based item
};

struct ValueLabelSpec {
    int32_t position = 0, display = 1, orientation = 0;
    std::string format;
};

struct TipsSpec {
    int32_t axis = 0, toolbar = 0, status = 0, contents = 0;
    std::string format, formatX, method;
};

struct SeriesStyle {
    FillStyle fill;
    LineStyle line;
    TextStyle valueText{0, 9, kStylePlain, kBlack, kJustCenter};
    std::vector<uint8_t> picture;  // encoded image for picture charts
    LineStyle trend;               // trend line (option 25), part 10
    LineStyle box{kPatternSolid, kBlack, 1};  // box plot median, whiskers and mean (part 12)
    static LineStyle defaultTrend(Color c) { return {5, c, 1.5}; }  // pattern 5 draws dashed
};

struct ChartData {
    enum class Kind : int32_t { Text = 0, Number = 1, Date = 2 };
    Kind categoryKind = Kind::Text;
    Kind seriesKind = Kind::Text;
    bool valuesAreDates = false;
    std::vector<std::string> categories;
    std::vector<double> categoryValues;  // numeric or day number, parallel to categories
    std::vector<std::string> series;
    std::vector<double> values;          // series-major: values[s * categories + c]
    std::vector<uint8_t> present;        // 0 = missing value

    int32_t categoryCount() const { return int32_t(categories.size()); }
    int32_t seriesCount() const { return int32_t(series.size()); }
    bool has(int32_t s, int32_t c) const;
    double value(int32_t s, int32_t c) const;
};

// How the chart was created, so CT UPDATE CHART can rebuild it from records.
struct ChartSource {
    int32_t kind = 0;  // 0 arrays, 1 selection, 2 data
    int32_t table = 0, categoryField = 0, seriesField = 0, valuesField = 0;
    std::vector<int32_t> valuesFields;
    int32_t groupCategory = 0, groupSeries = 0;
};

struct ChartSpec {
    int32_t type = kColumn;
    int32_t sizeMode = 1;
    std::vector<int32_t> options;  // options[0] is option element 1
    ChartData data;
    ChartSource source;
    // 0 category, 1 series, 2 values, 3 second values axis (an extension: option 30 puts series on it)
    std::array<AxisSpec, 4> axes{AxisSpec{}, AxisSpec{}, AxisSpec{}, secondAxisDefaults()};
    // Axis 3's labels go on the far side of the plot (right, or top for a horizontal chart).
    static AxisSpec secondAxisDefaults() {
        AxisSpec a;
        a.labelPosition = 4;
        return a;
    }
    LegendSpec legend;
    ValueLabelSpec values;
    TipsSpec tips;
    std::vector<SeriesStyle> series;
    FillStyle plotFill{kPatternNone, kWhite};
    LineStyle plotLine{kPatternNone, kBlack, 1};
    LineStyle leaderLine{kPatternSolid, makeColor(0x80, 0x80, 0x80), 0.75};  // pie leader lines (option 29), part 13
    LineStyle connectorLine{kPatternSolid, makeColor(0x80, 0x80, 0x80), 0.75};  // waterfall connectors, part 11
    std::array<FillStyle, 3> wallFills{FillStyle{kPatternSolid, makeColor(0xEE, 0xEE, 0xEE)},
                                       FillStyle{kPatternSolid, makeColor(0xDD, 0xDD, 0xDD)},
                                       FillStyle{kPatternSolid, makeColor(0xCC, 0xCC, 0xCC)}};
    int32_t depthH = 0, depthV = 0;
    double rotation = 30, elevation = 20;
    std::map<int32_t, int32_t> explode;  // 1-based category -> percent
    bool customPlot = false;
    Rect plotRect;  // relative to chart bounds when customPlot is set
    int32_t selectedPartType = 0, selectedPartSpecifics = 0;
    std::map<int64_t, std::vector<uint8_t>> partPictures;  // (partType << 32 | specifics) -> image

    int32_t option(size_t element, int32_t fallback) const;
    // CT SET CHART OPTIONS: elements 1 to the type's legacy count, then the extension block
    // (elements 21-40, the same meaning for every type; docs/chart-extensions.md). Returns 52
    // (nothing changed) when an extension value is out of range.
    int32_t setOptions(const std::vector<int32_t>& codes);
    // CT GET CHART OPTIONS: the legacy elements, plus the extension block when any of it is set.
    std::vector<int32_t> optionsForGet() const;
    // CT SET CHART TYPE: the new type's legacy defaults; the extension block is kept.
    void resetOptions(int32_t newType);
    static std::vector<int32_t> defaultOptions(int32_t type);
    static constexpr size_t kExtensionFirst = 21, kExtensionLast = 40;
    static constexpr size_t kOptionPalette = 32;  // default series colours (0-4)
    static constexpr size_t kOption3DLighting = 33;  // 3D faces: 0 fixed shades, 1 lit by angle
    static constexpr size_t kOption3DProjection = 34;     // 0 orthographic, 1 perspective
    static constexpr size_t kOption3DShape = 35;          // 3D columns: 0 box, 1 cylinder, 2 cone, 3 pyramid
    static constexpr size_t kOption3DSurfaceColors = 36;  // 0 legacy shades, 1 value bands of the palette
    static constexpr size_t kOption3DSmoothing = 37;      // surface subdivision levels 0-3
    static constexpr size_t kOption3DSurfaceExtras = 38;  // bits: 1 contours, 2 floor map, 4 colour scale
    static constexpr size_t kOption3DShadow = 39;         // 0 none, 1 floor shadows
    static constexpr int32_t kPaletteCount = 5;
    static Color paletteColor(int32_t palette, size_t index);
    void ensureSeriesStyles();
};

// A live reference in a text object (CT INSERT FIELD, CT INSERT EXPRESSION). The object's content
// holds one private-use character, kReferenceBase + index, where the reference appears; it shows
// its label in Show References mode and its last evaluated value in Show Values mode. Values are
// refreshed by the plugin layer in a 4D process, never while rendering.
// Characters of a text object with their own font, size, style and colour (per-character text
// styles). start and length count characters (code points) of the content; the object's `text`
// style applies where no run does, and its justification to the whole object.
struct StyleRun {
    int32_t start = 0, length = 0;
    TextStyle style;
    bool operator==(const StyleRun&) const = default;
};

struct Reference {
    enum class Kind { Field = 1, Expression = 2 };
    Kind kind = Kind::Field;
    int32_t table = 0, field = 0;
    std::string expression;  // method name
    std::string format;
    std::string label;       // e.g. «[Sales]Amount»
    std::string value;       // last evaluated value
};
constexpr uint32_t kReferenceBase = 0xE000;

struct Object {
    ObjectId id = 0;
    ObjectType type = ObjectType::Rectangle;
    Rect bounds;
    int32_t refnum = 0;
    bool selected = false;
    TextStyle text;
    LineStyle line;
    FillStyle fill;
    double corner = 0;
    int32_t arrow = 0;  // 0 none, 1 start, 2 end, 3 both
    std::string content;                 // text objects, UTF-8
    std::vector<Reference> references;   // live references in content (text objects)
    std::vector<StyleRun> runs;          // styled characters of a text object (empty: all `text`)
    std::vector<Point> points;           // polygons and lines (absolute)
    std::vector<uint8_t> image;          // encoded picture bytes (PNG/JPEG/...)
    int32_t imageWidth = 0, imageHeight = 0;
    std::unique_ptr<ChartSpec> chart;    // charts
    std::vector<Object> children;        // groups

    Object() = default;
    Object(const Object& other);
    Object& operator=(const Object& other);
    Object(Object&&) noexcept = default;
    Object& operator=(Object&&) noexcept = default;

    void moveBy(double dx, double dy);
    void resizeTo(double width, double height);
};

// The text an object shows: content with each reference replaced by its value or its label.
// The second form maps a slice of the object's content (for caret placement).
std::string displayText(const Object& object, bool values);
std::string displayText(const std::string& content, const Object& object, bool values);

// Per-character text styles. The style of each character of the content (count characters):
std::vector<TextStyle> characterStyles(const Object& object, size_t count);
// Stores styles, one per character of the content, as runs (none when all are the object's).
void setCharacterStyles(Object& object, const std::vector<TextStyle>& styles);
// The style a character has, or that text typed at `index` takes (the character before it).
TextStyle styleAt(const Object& object, int32_t index);
// Characters [first, last) were replaced by `inserted` characters (already in the content):
// the runs follow, and the new characters take the style at `first`.
void editRuns(Object& object, int32_t first, int32_t last, int32_t inserted);
// The runs of the displayed text (references expanded to their label or value).
std::vector<StyleRun> displayRuns(const Object& object, bool values);

// File > Page Setup: the paper the document prints on (points, as oriented) and its margins.
// Unset (paper 0) means the page is the document itself.
struct PageSetup {
    double paperWidth = 0, paperHeight = 0;
    int32_t orientation = 1;  // 1 portrait, 2 landscape
    double left = 0, top = 0, right = 0, bottom = 0;
    bool valid() const { return paperWidth > 0 && paperHeight > 0; }
};

struct DocumentSettings {
    double width = 588, height = 768;
    PageSetup page;
    std::map<int32_t, int32_t> display{{1, 1}, {2, 1}, {3, 1}, {6, 1}, {9, 0}};
    int32_t printOrder = 0, changeAlert = 1, hotlinkType = -1, saveAlert = 1;
    int32_t enterable = 1, buttonMode = 0;
    int32_t expertMode = 0;
    std::set<int32_t> expertDisabled;
    int32_t eventFilter = 0;
    int32_t showValues = 0;  // 6006: text references show their values (1) or their labels (0)
    std::map<int32_t, int32_t> areaProperties;
    TextStyle defaultText;
    LineStyle defaultLine;
    FillStyle defaultFill;
    int32_t defaultRefnum = 0;
    int32_t defaultArrow = 0;
};

class Document {
public:
    static constexpr int32_t kFormatVersion = 1;
    static constexpr const char* kFormatName = "com.4d.chart";

    DocumentSettings settings;
    std::vector<Object> objects;  // z-order, back to front
    ObjectId nextId = 1;

    // Text editing highlight (CT GET/SET HIGHLIGHT): first = position - 1.
    ObjectId editing = 0;
    int32_t highlightFirst = kUndefined, highlightLast = kUndefined;

    Document() = default;
    Document(const Document&) = default;
    Document& operator=(const Document&) = default;

    // Lookup
    Object* find(ObjectId id);
    const Object* find(ObjectId id) const;
    Object* parentGroup(ObjectId id);

    // Objects matching scope (-1 all, 0 selected, >0 object id). Groups appear as one object.
    std::vector<Object*> resolve(int32_t scope, int32_t& error);
    std::vector<Object*> selection();
    // Ordered list used by CT Get ID / CT Count: -1 document, 0 selection, >0 group.
    std::vector<Object*> listForIndex(int32_t scope, int32_t& error);

    ObjectId add(Object object);
    bool remove(ObjectId id);
    void removeSelected();
    void select(int32_t scope, int32_t action);
    void deselectAll();
    Rect bounds(const std::vector<Object*>& objs) const;

    // Arrangement
    void bringToFront(const std::vector<ObjectId>& ids);
    void sendToBack(const std::vector<ObjectId>& ids);
    void moveForward(const std::vector<ObjectId>& ids);
    void moveBackward(const std::vector<ObjectId>& ids);
    ObjectId group(const std::vector<ObjectId>& ids);
    std::vector<ObjectId> ungroup(ObjectId id);

    // Persistence (versioned native format)
    json::Value toJson() const;
    int32_t fromJson(const json::Value& value);
    std::string serialize() const;
    int32_t deserialize(const std::string& text);

    // Undo / redo using whole-document snapshots.
    void checkpoint();
    // Forgets the last checkpoint (an action that changed nothing after all).
    void discardCheckpoint() { if (!undo_.empty()) undo_.pop_back(); }
    bool canUndo() const { return !undo_.empty(); }
    bool canRedo() const { return !redo_.empty(); }
    bool undo();
    bool redo();
    void clearHistory();

    uint64_t revision() const { return revision_; }
    void touch() { ++revision_; dirty = true; }
    bool dirty = false;

private:
    std::vector<std::string> undo_, redo_;
    uint64_t revision_ = 1;
};

json::Value objectToJson(const Object& o);
bool objectFromJson(const json::Value& v, Object& o);

}  // namespace ct

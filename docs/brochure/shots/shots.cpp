// Product images for the brochure, rendered by the plugin's own libraries: the chart core
// (the CT command semantics), the Skia renderer and exporter, and the Dear ImGui editor.
// Nothing here is drawn by hand: each image is a chart document or an editor frame.
//
//   brochure_shots <output folder>
//
// Writes gallery-*.png (charts exported as the plugin exports them, at 3x), editor-*.png
// (frames of the interactive area at 2x).
#include "core/Api.h"
#include "core/Color.h"
#include "core/Scene.h"
#include "core/Strings.h"
#include "render/SkiaRenderer.h"
#include "ui/Editor.h"

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

using namespace ct;

namespace {

std::string outDir;

// The brochure palette, applied as CT SET CHART FILL ATTRIBUTES would.
const Color kNavy = makeColor(0x1B, 0x2A, 0x4A);
const Color kBlue = makeColor(0x25, 0x63, 0xEB);
const Color kTeal = makeColor(0x0E, 0xA5, 0xA4);
const Color kAmber = makeColor(0xF5, 0x9E, 0x0B);
const Color kCoral = makeColor(0xEF, 0x6F, 0x51);
const Color kViolet = makeColor(0x7C, 0x5C, 0xE6);
const Color kInk = makeColor(0x33, 0x3D, 0x4F);
const Color kGrid = makeColor(0xE2, 0xE6, 0xEE);
const std::vector<Color> kPalette = {kBlue, kTeal, kAmber, kCoral, kViolet, kNavy};

void write(const std::string& name, const std::vector<uint8_t>& bytes) {
    std::string path = outDir + "/" + name;
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    std::printf("%s\n", path.c_str());
}

int32_t font(const char* name) { return FontTable::shared().number(name); }

ChartSpec& makeChart(Document& doc, int32_t type, const ChartData& data, Rect bounds, ObjectId* id = nullptr) {
    ObjectId chart = 0;
    if (api::chartFromData(doc, type, 1, data, {}, chart) != 0) std::fprintf(stderr, "chart type %d failed\n", type);
    Object* o = doc.find(chart);
    o->bounds = bounds;
    ChartSpec& c = *o->chart;
    c.ensureSeriesStyles();
    for (size_t i = 0; i < c.series.size(); ++i) {
        Color col = kPalette[i % kPalette.size()];
        c.series[i].fill = {kPatternSolid, col};
        c.series[i].line = {kPatternSolid, col, 2.0};
        c.series[i].trend = SeriesStyle::defaultTrend(col);
    }
    TextStyle label{font("Helvetica"), 10, kStylePlain, kInk, kJustCenter};
    for (auto& a : c.axes) {
        a.labelText = label;
        a.line = {kPatternSolid, makeColor(0xA0, 0xA8, 0xB8), 0.75};
        a.majorGridLine = {kPatternSolid, kGrid, 0.75};
        a.titleText = {font("Helvetica"), 11, kStyleBold, kInk, kJustCenter};
    }
    c.legend.text = {font("Helvetica"), 10, kStylePlain, kInk, kJustLeft};
    if (id) *id = chart;
    return c;
}

void setOption(ChartSpec& c, size_t element, int32_t value) {
    std::vector<int32_t> o = c.optionsForGet();
    if (o.size() < 40) o.resize(40, 0);
    o[element - 1] = value;
    if (c.setOptions(o) != 0) std::fprintf(stderr, "option %zu = %d refused\n", element, value);
}

void title(Document& doc, Rect r, const std::string& text, int32_t size = 15) {
    ObjectId t = 0;
    api::drawText(doc, r, text, t);
    doc.find(t)->text = {font("Helvetica"), size, kStyleBold, kNavy, kJustLeft};
}

void exportPNG(const Document& doc, const std::string& name, double scale = 3.0) {
    Scene scene;
    buildDocumentScene(doc, scene, sharedMeasurer());
    std::vector<uint8_t> png;
    ExportOptions options;
    options.scale = scale;
    if (!exportScene(scene, {0, 0, doc.settings.width, doc.settings.height}, ExportFormat::PNG, options,
                     doc.serialize(), png))
        std::fprintf(stderr, "export %s failed\n", name.c_str());
    write(name, png);
}

ChartData salesData() {
    ChartData d;
    d.categories = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    d.series = {"Online", "Stores", "Margin %"};
    d.values = {42, 48, 51, 55, 61, 58, 66, 70, 68, 74, 81, 92,
                35, 33, 38, 40, 39, 44, 46, 43, 47, 50, 55, 63,
                18, 19, 21, 22, 24, 23, 25, 27, 26, 28, 30, 31};
    return d;
}

// ------------------------------------------------------------------------------------------
// Gallery

void galleryCombo() {
    Document doc;
    doc.settings.width = 640, doc.settings.height = 380;
    title(doc, {24, 14, 600, 40}, "Revenue by channel, with margin");
    ChartSpec& c = makeChart(doc, kColumn, salesData(), {16, 44, 624, 368});
    setOption(c, 28, 4);           // rounded columns
    setOption(c, 30, 0b100);       // Margin % on the second values axis
    setOption(c, 31, 0b100);       // ... drawn as a line over the bars
    setOption(c, 23, 1);           // smooth line
    setOption(c, 24, 2);           // circle markers
    c.series[0].fill.pattern = kPatternGradientVertical;
    c.series[1].fill.pattern = kPatternGradientVertical;
    c.series[2].line = {kPatternSolid, kCoral, 2.5};
    c.series[2].fill = {kPatternSolid, kCoral};
    c.axes[2].majorGrid = true;
    c.axes[3].majorGrid = false;
    c.legend.location = 2;
    exportPNG(doc, "gallery-combo.png");
}

void galleryLine() {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, "Weekly active users, with trend");
    ChartData d;
    for (int i = 1; i <= 16; ++i) d.categories.push_back("W" + std::to_string(i));
    d.series = {"Desktop", "Mobile"};
    d.values = {12, 14, 13, 17, 16, 19, 18, 22, 21, 24, 23, 27, 26, 28, 31, 30,
                6, 7, 9, 8, 11, 12, 14, 13, 16, 18, 17, 20, 22, 21, 24, 27};
    ChartSpec& c = makeChart(doc, kLine, d, {12, 40, 468, 330});
    setOption(c, 23, 1);  // smooth
    setOption(c, 24, 1);  // no markers
    setOption(c, 25, 1);  // linear trend line per series
    c.series[0].line.width = 2.5;
    c.series[1].line.width = 2.5;
    c.axes[2].majorGrid = true;
    c.axes[0].labelFrequency = 3;
    exportPNG(doc, "gallery-line.png");
}

void galleryDonut() {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, "Revenue by region");
    ChartData d;
    d.categories = {"Americas", "Europe", "Asia Pacific", "Other"};
    d.series = {"2026"};
    d.values = {46, 14, 31, 9};
    ChartSpec& c = makeChart(doc, kPie, d, {12, 40, 468, 330});
    setOption(c, 27, 55);  // donut hole
    setOption(c, 29, 1);   // leader lines
    c.values.display = 1;
    exportPNG(doc, "gallery-donut.png");
}

void gallery3D(int32_t type, const std::string& name, const std::string& heading) {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, heading);
    ChartData d;
    d.categories = {"North", "South", "East", "West", "Central"};
    d.series = {"2024", "2025", "2026"};
    d.values = {12, 20, 15, 26, 18, 16, 24, 19, 30, 22, 21, 29, 24, 35, 27};
    ChartSpec& c = makeChart(doc, type, d, {8, 40, 472, 336});
    c.axes[2].majorGrid = true;
    c.wallFills = {FillStyle{kPatternSolid, makeColor(0xF3, 0xF5, 0xF9)},
                   FillStyle{kPatternSolid, makeColor(0xE9, 0xED, 0xF4)},
                   FillStyle{kPatternSolid, makeColor(0xDD, 0xE3, 0xEC)}};
    exportPNG(doc, name);
}

void galleryPolar() {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, "Product scores");
    ChartData d;
    d.categories = {"Speed", "Quality", "Support", "Price", "Features", "Docs"};
    d.series = {"Team A", "Team B"};
    d.values = {8, 7, 9, 6, 8, 7, 6, 9, 7, 8, 6, 9};
    ChartSpec& c = makeChart(doc, kPolar, d, {12, 40, 468, 330});
    exportPNG(doc, "gallery-polar.png");
}

void galleryArea() {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, "Storage used (TB)");
    ChartData d;
    d.categories = {"Q1", "Q2", "Q3", "Q4", "Q5", "Q6", "Q7", "Q8"};
    d.series = {"Archive", "Live"};
    d.values = {8, 10, 13, 15, 19, 22, 27, 31, 4, 5, 7, 6, 9, 11, 10, 13};
    ChartSpec& c = makeChart(doc, kArea, d, {12, 40, 468, 330});
    setOption(c, 23, 1);
    c.series[0].fill.pattern = kPatternGradientVertical;
    c.series[1].fill.pattern = kPatternGradientVertical;
    c.axes[2].majorGrid = true;
    exportPNG(doc, "gallery-area.png");
}

void galleryScatter() {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, "Response time by load");
    ChartData d;
    d.categories = {"10", "20", "30", "40", "50", "60", "70", "80", "90", "100"};
    d.series = {"Server A", "Server B"};
    d.values = {12, 14, 15, 19, 22, 27, 31, 38, 45, 55, 10, 11, 13, 14, 16, 18, 21, 23, 27, 30};
    ChartSpec& c = makeChart(doc, kScatter, d, {12, 40, 468, 330});
    setOption(c, 24, 2);
    setOption(c, 25, 1);
    c.axes[2].majorGrid = true;
    exportPNG(doc, "gallery-scatter.png");
}

// ------------------------------------------------------------------------------------------
// The interactive area

struct Frame {
    int32_t id;
    std::shared_ptr<api::Area> area;
};

Frame newArea() {
    int32_t id = api::Registry::shared().create(false);
    return {id, api::Registry::shared().get(id)};
}

void shoot(ui::Editor& editor, double w, double h, const std::string& name, bool dark = false) {
    const double scale = 2;
    editor.setViewport(w, h, scale);
    editor.setDarkMode(dark);
    int pw = int(w * scale), ph = int(h * scale);
    std::vector<uint8_t> pixels(size_t(pw) * ph * 4);
    for (int i = 0; i < 4; ++i) editor.render(pixels.data(), pw, ph, size_t(pw) * 4);
    std::vector<uint8_t> png;
    encodePNG(pixels.data(), pw, ph, size_t(pw) * 4, png);
    write(name, png);
}

// A document like the ones a user builds in the area: a chart, a title and a note.
ObjectId editorDocument(Document& d, int32_t type = kColumn) {
    d.settings.width = 900, d.settings.height = 700;
    ChartData data = salesData();
    data.series.resize(2);
    data.values.resize(24);
    ObjectId chart = 0;
    ChartSpec& c = makeChart(d, type, data, {40, 70, 600, 420}, &chart);
    setOption(c, 28, 3);
    c.series[0].fill.pattern = kPatternGradientVertical;
    c.series[1].fill.pattern = kPatternGradientVertical;
    c.axes[2].majorGrid = true;
    title(d, {40, 24, 600, 56}, "Sales 2026", 20);
    return chart;
}

void editorMain(bool dark) {
    Frame f = newArea();
    Document& d = f.area->doc;
    ObjectId chart = editorDocument(d);
    d.settings.display[9] = 1;  // rulers
    // A note with per-character styles.
    ObjectId note = 0;
    api::drawText(d, {40, 440, 600, 500}, "Online sales grew 119% this year; stores 80%.", note);
    Object* n = d.find(note);
    n->text = {font("Helvetica"), 13, kStylePlain, kInk, kJustLeft};
    StyleRun a{18, 4, {font("Helvetica"), 13, kStyleBold, kBlue, kJustLeft}};
    StyleRun b{41, 3, {font("Helvetica"), 13, kStyleBold, kTeal, kJustLeft}};
    n->runs = {a, b};
    api::select(d, chart, 1);
    ui::Editor editor(f.area);
    shoot(editor, 720, 560, dark ? "editor-dark.png" : "editor-main.png", dark);
    api::Registry::shared().destroy(f.id);
}

void editorPanel(int32_t command, const std::string& name, int32_t type = kColumn, int32_t language = 0) {
    Frame f = newArea();
    Document& d = f.area->doc;
    if (language) d.settings.areaProperties[i18n::kLanguageProperty] = language;
    ObjectId chart = editorDocument(d, type);
    api::select(d, chart, 1);
    ui::Editor editor(f.area);
    editor.setViewport(720, 560, 2);
    if (command && !editor.openPanel(command)) std::fprintf(stderr, "panel %d unavailable\n", command);
    shoot(editor, 720, 560, name);
    if (command) editor.closePanel(false);
    api::Registry::shared().destroy(f.id);
}

void editorDatabase(int32_t command, const std::string& name) {
    api::setStructure({{1, "Sales", {{1, "Region", 0}, {2, "Month", 0}, {3, "Amount", 1}, {4, "Units", 9}}},
                       {2, "Customers", {{1, "Name", 0}, {2, "City", 0}}}});
    Frame f = newArea();
    Document& d = f.area->doc;
    editorDocument(d);
    ui::Editor editor(f.area);
    editor.setViewport(720, 560, 2);
    if (!editor.openPanel(command)) std::fprintf(stderr, "panel %d unavailable\n", command);
    if (command == 4002) {
        editor.panel().chartType = kColumn;
        editor.panel().categoryField = 2;
        editor.panel().valuesFields = {3};
    }
    shoot(editor, 720, 560, name);
    editor.closePanel(false);
    api::Registry::shared().destroy(f.id);
    api::setStructure({});
}

void listPanels() {
    Frame f = newArea();
    ObjectId chart = editorDocument(f.area->doc);
    api::select(f.area->doc, chart, 1);
    for (int32_t c : {2011, 4007, 4009, 4010, 4012, 4017, 14001, 14002, 14003, 16001, 16002, 16003, 24006, 1010, 4002, 6001}) {
        auto m = api::menuStatus(*f.area, c);
        std::printf("%d %s %s\n", c, m.available ? "on " : "off", m.name.c_str());
    }
    api::Registry::shared().destroy(f.id);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: brochure_shots <output folder> | --list\n");
        return 2;
    }
    if (std::string(argv[1]) == "--list") {
        listPanels();
        return 0;
    }
    outDir = argv[1];
    galleryCombo();
    galleryLine();
    galleryDonut();
    galleryArea();
    galleryScatter();
    galleryPolar();
    gallery3D(k3DColumn, "gallery-3d-column.png", "3D column");
    gallery3D(k3DSurface, "gallery-3d-surface.png", "3D surface");
    gallery3D(k3DArea, "gallery-3d-area.png", "3D area");
    gallery3D(k3DSpike, "gallery-3d-spike.png", "3D spike");
    editorMain(false);
    editorMain(true);
    editorPanel(0, "editor-base.png");
    editorPanel(4010, "editor-options.png");
    editorPanel(4007, "editor-legends.png");
    editorPanel(4010, "editor-options-ja.png", kColumn, i18n::kJapanese);
    editorDatabase(4002, "editor-newchart.png");
    editorDatabase(1010, "editor-printmerge.png");
    return 0;
}

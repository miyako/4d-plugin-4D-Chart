// Renders the feature site's gallery and screenshots with the plugin's own code: the document
// model and CT command semantics (chart_core), the Skia renderer and exporters (chart_render) and
// the interactive editor (chart_ui). Nothing here is drawn by hand: every image is what the plugin
// produces for the documents built below.
//
//   render_gallery <output directory>
//
// Writes <name>.png (2x), a few <name>.svg, editor-*.png and gallery.json (name, title, caption,
// chart type, width and height of each image) for the site to read.

#include "core/Api.h"
#include "core/Scene.h"
#include "core/Strings.h"
#include "render/SkiaRenderer.h"
#include "ui/Editor.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace ct;
namespace fs = std::filesystem;

namespace {

fs::path gOut;
std::ostringstream gManifest;
bool gFirst = true;
int gFailures = 0;

std::string jsonEscape(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o;
}

void record(const std::string& name, const std::string& group, const std::string& title, const std::string& caption,
            int w, int h, bool svg) {
    gManifest << (gFirst ? "\n" : ",\n") << "  {\"name\": \"" << name << "\", \"group\": \"" << group
              << "\", \"title\": \"" << jsonEscape(title) << "\", \"caption\": \"" << jsonEscape(caption)
              << "\", \"width\": " << w << ", \"height\": " << h << ", \"svg\": " << (svg ? "true" : "false") << "}";
    gFirst = false;
}

void write(const std::string& file, const std::vector<uint8_t>& bytes) {
    std::ofstream(gOut / file, std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),
                                                       std::streamsize(bytes.size()));
}

void check(int32_t err, const char* what) {
    if (err != kOK) {
        std::cerr << "error " << err << ": " << what << "\n";
        ++gFailures;
    }
}

const Color kInk = makeColor(0x33, 0x37, 0x40);
const Color kMuted = makeColor(0x6B, 0x72, 0x80);
const Color kGrid = makeColor(0xE3, 0xE6, 0xEB);

// A document of width x height points with one chart filling it, styled the way a careful user
// would with the CT commands: quiet axes, light grid lines, a palette from the extension block.
struct Built {
    Document doc;
    ChartSpec* chart = nullptr;
    ObjectId id = 0;
};

Built makeChart(int32_t type, ChartData data, double width = 640, double height = 400) {
    Built b;
    b.doc.settings.width = width;
    b.doc.settings.height = height;
    check(api::chartFromData(b.doc, type, 3, std::move(data), {}, b.id), "chartFromData");
    Object* o = nullptr;
    check(api::chartObject(b.doc, b.id, o), "chartObject");
    b.chart = o->chart.get();
    b.chart->ensureSeriesStyles();
    for (auto& axis : b.chart->axes) {
        axis.line = {kPatternSolid, kGrid, 1};
        axis.labelText.color = kMuted;
        axis.labelText.size = 10;
        axis.titleText.color = kInk;
        axis.majorGridLine = {kPatternSolid, kGrid, 0.75};
    }
    b.chart->legend.text.color = kInk;
    b.chart->legend.text.size = 10;
    return b;
}

void options(ChartSpec& c, std::initializer_list<std::pair<size_t, int32_t>> values) {
    std::vector<int32_t> o = c.optionsForGet();
    o.resize(40, 0);
    for (auto [element, value] : values) o[element - 1] = value;
    check(c.setOptions(o), "setOptions");
    c.ensureSeriesStyles();
}

void seriesFill(ChartSpec& c, int32_t pattern) {
    for (auto& s : c.series) s.fill.pattern = pattern;
}

void exportDoc(const std::string& name, Document& doc, bool svg = false) {
    Scene scene;
    buildDocumentScene(doc, scene, sharedMeasurer());
    Rect area{0, 0, doc.settings.width, doc.settings.height};
    std::vector<uint8_t> png;
    ExportOptions opt;
    opt.scale = 2.0;
    opt.embedDocument = false;
    if (!exportScene(scene, area, ExportFormat::PNG, opt, "", png)) {
        std::cerr << "PNG export failed: " << name << "\n";
        ++gFailures;
    }
    write(name + ".png", png);
    if (svg) {
        std::vector<uint8_t> out;
        ExportOptions so;
        so.embedDocument = false;
        if (!exportScene(scene, area, ExportFormat::SVG, so, "", out)) ++gFailures;
        write(name + ".svg", out);
    }
}

void gallery(const std::string& name, const std::string& group, const std::string& title, const std::string& caption,
             Built& b, bool svg = false) {
    exportDoc(name, b.doc, svg);
    record(name, group, title, caption, int(b.doc.settings.width * 2), int(b.doc.settings.height * 2), svg);
    std::cout << "  " << name << "\n";
}

ChartData monthly() {
    ChartData d;
    d.categories = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    d.series = {"2025", "2026"};
    d.values = {42, 47, 55, 61, 58, 66, 72, 70, 64, 69, 77, 88,
                48, 52, 63, 68, 71, 75, 83, 86, 79, 84, 92, 104};
    return d;
}

ChartData regions() {
    ChartData d;
    d.categories = {"North", "South", "East", "West", "Central"};
    d.series = {"Hardware", "Software", "Services"};
    d.values = {120, 95, 140, 110, 80,
                90, 130, 105, 150, 70,
                60, 75, 85, 70, 95};
    return d;
}

ChartData grid3d() {
    ChartData d;
    d.categories = {"Q1", "Q2", "Q3", "Q4", "Q5", "Q6"};
    d.series = {"Paris", "Tokyo", "Boston", "Lyon"};
    double v[4][6] = {{30, 42, 51, 48, 60, 72}, {45, 50, 62, 70, 66, 80}, {22, 35, 40, 52, 58, 61}, {18, 26, 30, 38, 44, 50}};
    for (auto& row : v)
        for (double x : row) d.values.push_back(x);
    return d;
}

ChartData surface() {
    ChartData d;
    for (int c = 0; c < 9; ++c) d.categories.push_back(std::to_string(c + 1));
    for (int s = 0; s < 7; ++s) d.series.push_back(std::string(1, char('A' + s)));
    for (int s = 0; s < 7; ++s)
        for (int c = 0; c < 9; ++c) {
            double x = (c - 4) / 2.0, y = (s - 3) / 1.6;
            d.values.push_back(40 + 30 * std::exp(-(x * x + y * y) / 2.2) + 6 * std::sin(c * 0.9) + 4 * std::cos(s * 1.3));
        }
    return d;
}

void charts() {
    {
        Built b = makeChart(kColumn, regions());
        options(*b.chart, {{28, 6}, {32, 2}});
        seriesFill(*b.chart, 100);
        b.chart->axes[2].majorGrid = true;
        b.chart->legend.location = 2;
        gallery("column", "2d", "Column", "Rounded columns (option 28), a vertical gradient fill (pattern 100) and the colour-blind safe palette (option 32).", b, true);
    }
    {
        Built b = makeChart(kLine, monthly());
        options(*b.chart, {{23, 1}, {24, 2}, {25, 1}, {32, 0}});
        b.chart->axes[2].majorGrid = true;
        for (auto& s : b.chart->series) s.line.width = 2.5;
        gallery("line", "2d", "Smooth line with trend", "Monotone smooth lines (option 23), circle markers (24) and a linear trend line per series (25).", b, true);
    }
    {
        ChartData d;
        d.categories = {"Subscriptions", "Licences", "Consulting", "Training", "Support"};
        d.series = {"Revenue"};
        d.values = {38, 24, 18, 11, 9};
        Built b = makeChart(kPie, d);
        options(*b.chart, {{27, 55}, {29, 1}, {32, 2}});
        b.chart->values.display = 1;
        b.chart->values.position = 2;
        b.chart->legend.location = 4;
        gallery("donut", "2d", "Donut", "A pie with a hole (option 27) and leader lines to outside labels (option 29).", b, true);
    }
    {
        ChartData d = monthly();
        d.series = {"Orders", "Margin %"};
        d.values = {420, 470, 550, 610, 580, 660, 720, 700, 640, 690, 770, 880,
                    18, 19, 21, 22, 21, 23, 25, 24, 23, 24, 26, 28};
        Built b = makeChart(kColumn, d);
        options(*b.chart, {{24, 2}, {28, 4}, {30, 2}, {31, 2}, {23, 1}, {32, 0}});
        b.chart->axes[2].majorGrid = true;
        b.chart->series[1].line.width = 2.5;
        b.chart->legend.location = 2;
        gallery("combination", "2d", "Combination, two axes", "Columns with a series drawn as a line (option 31) on a second values axis (option 30).", b);
    }
    {
        Built b = makeChart(kArea, monthly());
        options(*b.chart, {{23, 1}, {32, 4}});
        seriesFill(*b.chart, 100);
        b.chart->axes[2].majorGrid = true;
        gallery("area", "2d", "Area", "Smooth area edges with gradient fills and the pastel palette.", b);
    }
    {
        ChartData d;
        d.categories = {};
        d.categoryKind = ChartData::Kind::Number;
        d.series = {"Store A", "Store B"};
        for (int i = 0; i < 24; ++i) {
            double x = 5 + i * 4;
            d.categories.push_back(std::to_string(int(x)));
            d.categoryValues.push_back(x);
        }
        for (int s = 0; s < 2; ++s)
            for (int i = 0; i < 24; ++i) {
                double x = 5 + i * 4;
                d.values.push_back((s ? 12 : 30) + x * (s ? 0.9 : 0.55) + 9 * std::sin(i * 1.7 + s));
            }
        Built b = makeChart(kScatter, d);
        options(*b.chart, {{24, 2}, {25, 1}, {32, 2}});
        b.chart->axes[2].majorGrid = true;
        b.chart->legend.location = 2;
        gallery("scatter", "2d", "Scatter with regression", "Scatter points with circle markers and a linear regression per series.", b);
    }
    {
        ChartData d;
        d.categories = {"Speed", "Quality", "Price", "Support", "Range", "Design"};
        d.series = {"Model X", "Model Y"};
        d.values = {8, 6, 7, 9, 5, 8, 6, 9, 5, 7, 8, 6};
        Built b = makeChart(kPolar, d);
        options(*b.chart, {{32, 2}});
        for (auto& s : b.chart->series) s.line.width = 2;
        gallery("polar", "2d", "Polar", "A polar (radar) chart comparing two series across six categories.", b);
    }
    {
        Built b = makeChart(kColumn, regions());
        options(*b.chart, {{25, 2}, {26, 2}, {28, 3}, {32, 3}});
        b.chart->axes[2].majorGrid = true;
        b.chart->legend.location = 2;
        gallery("column-grey", "2d", "Greys and moving average", "The greys palette with a two-period moving average per series (options 25 and 26).", b);
    }
    {
        Built b = makeChart(k3DColumn, grid3d());
        options(*b.chart, {{32, 2}});
        b.chart->rotation = 35;
        b.chart->elevation = 22;
        gallery("3d-column", "3d", "3D column", "Columns on a category by series grid, with the walls lit from three sides.", b);
    }
    {
        Built b = makeChart(k3DSurface, surface());
        options(*b.chart, {{32, 0}});
        b.chart->rotation = 40;
        b.chart->elevation = 28;
        gallery("3d-surface", "3d", "3D surface", "A surface through every value of a 9 by 7 grid.", b);
    }
    {
        Built b = makeChart(k3DArea, grid3d());
        options(*b.chart, {{32, 4}});
        b.chart->rotation = 30;
        b.chart->elevation = 18;
        gallery("3d-area", "3d", "3D area", "One ribbon per series, set back along the series axis.", b);
    }
    {
        Built b = makeChart(k3DLine, grid3d());
        options(*b.chart, {{32, 2}});
        gallery("3d-line", "3d", "3D line", "Lines drawn as ribbons in depth.", b);
    }
    {
        Built b = makeChart(k3DTriangle, grid3d());
        options(*b.chart, {{32, 0}});
        gallery("3d-triangle", "3d", "3D triangle", "Triangular markers at each value of the grid.", b);
    }
    {
        Built b = makeChart(k3DSpike, surface());
        options(*b.chart, {{32, 2}});
        gallery("3d-spike", "3d", "3D spike", "A spike from the floor to each value.", b);
    }
}

// The interactive area as it appears on a 4D form: the editor's menu bar, tool rows and an open
// panel, drawn by the plugin's own Dear ImGui chrome into an offscreen buffer.
void editorShot(const std::string& name, const std::string& title, const std::string& caption, bool dark,
                int32_t panel, int32_t language, int32_t type) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    area->doc.settings.width = 680;
    area->doc.settings.height = 440;
    area->doc.settings.areaProperties[i18n::kLanguageProperty] = language;
    ObjectId chart = 0;
    check(api::chartFromData(area->doc, type, 1, regions(), {}, chart), "editor chart");
    Object* o = nullptr;
    api::chartObject(area->doc, chart, o);
    o->bounds = {20, 20, 660, 420};
    std::vector<int32_t> opt = o->chart->optionsForGet();
    opt.resize(40, 0);
    opt[27] = 5;
    opt[31] = 2;
    o->chart->setOptions(opt);
    o->chart->ensureSeriesStyles();
    for (auto& s : o->chart->series) s.fill.pattern = 100;
    o->chart->axes[2].majorGrid = true;
    o->chart->legend.location = 2;
    api::select(area->doc, chart, 1);
    const int scale = 2;
    {
        ui::Editor editor(area);
        // The view shows the whole document under the menu bar and tool rows.
        int w = int(area->doc.settings.width), h = int(area->doc.settings.height);
        editor.setViewport(w, h, scale);
        editor.setDarkMode(dark);
        {
            std::vector<uint8_t> probe(size_t(w * scale) * (h * scale) * 4);
            for (int i = 0; i < 2; ++i) editor.render(probe.data(), w * scale, h * scale, size_t(w * scale) * 4);
            h += int(std::ceil(editor.chromeHeight()));
            editor.setViewport(w, h, scale);
        }
        if (panel) editor.openPanel(panel);
        std::vector<uint8_t> pixels(size_t(w * scale) * (h * scale) * 4);
        for (int i = 0; i < 4; ++i) editor.render(pixels.data(), w * scale, h * scale, size_t(w * scale) * 4);
        std::vector<uint8_t> png;
        if (!encodePNG(pixels.data(), w * scale, h * scale, size_t(w * scale) * 4, png)) ++gFailures;
        write(name + ".png", png);
        record(name, "editor", title, caption, w * scale, h * scale, false);
        std::cout << "  " << name << "\n";
    }
    api::Registry::shared().destroy(id);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: render_gallery <output directory>\n";
        return 2;
    }
    gOut = argv[1];
    fs::create_directories(gOut);
    std::cout << "Rendering into " << gOut << "\n";
    charts();
    editorShot("editor-light", "The interactive area", "Menus, chart and object tools, and a selected chart, in light appearance.", false, 0, i18n::kEnglish, kColumn);
    editorShot("editor-dark", "Dark appearance", "The same area following the system's dark appearance.", true, 0, i18n::kEnglish, kColumn);
    editorShot("editor-panel", "Panels inside the area", "Chart Options opens as a panel drawn in the area, edits a copy and applies it as one undo step.", false, 4010, i18n::kEnglish, kColumn);
    editorShot("editor-ja", "Five interface languages", "The same area in Japanese: menus, tools and panels follow 4D's language or area property 100.", false, 0, i18n::kJapanese, kColumn);
    std::ofstream(gOut / "gallery.json") << "[" << gManifest.str() << "\n]\n";
    if (gFailures) {
        std::cerr << gFailures << " failure(s)\n";
        return 1;
    }
    return 0;
}

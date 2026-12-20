// Renders the interactive editor's screenshots for the user manual (docs/manual/images/editor)
// with the plugin's own editor, layout and Skia renderer: nothing is drawn by hand.
// Usage: manual_screens <output folder>. Run by tools/render_manual_images.py.
#include "core/Api.h"
#include "core/Scene.h"
#include "core/Strings.h"
#include "render/SkiaRenderer.h"
#include "ui/Editor.h"

#include <cstdio>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

using namespace ct;

namespace {

std::string gOut;
int gFailures = 0;
constexpr double kScale = 2;  // device pixels per point

void fail(const std::string& what) {
    std::fprintf(stderr, "manual_screens: %s\n", what.c_str());
    ++gFailures;
}

// Renders a few frames (ImGui settles popups over two or three) and writes the last as PNG.
void shoot(ui::Editor& editor, double width, double height, const std::string& name) {
    int w = int(width * kScale), h = int(height * kScale);
    std::vector<uint8_t> pixels(size_t(w) * h * 4);
    for (int i = 0; i < 4; ++i)
        if (!editor.render(pixels.data(), w, h, size_t(w) * 4)) return fail("render failed: " + name);
    std::vector<uint8_t> png;
    if (!encodePNG(pixels.data(), w, h, size_t(w) * 4, png)) return fail("encode failed: " + name);
    std::ofstream(gOut + "/" + name + ".png", std::ios::binary)
        .write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
    std::printf("wrote %s.png\n", name.c_str());
}

void settle(ui::Editor& editor, double width, double height) {
    int w = int(width * kScale), h = int(height * kScale);
    std::vector<uint8_t> px(size_t(w) * h * 4);
    editor.render(px.data(), w, h, size_t(w) * 4);
}

// Clicks at (x, y) points, rendering at the editor's size between events as the host does.
void click(ui::Editor& editor, double width, double height, double x, double y, int clicks = 1) {
    ui::InputEvent move{ui::InputEvent::Type::MouseMove};
    move.x = x, move.y = y;
    editor.handle(move);
    ui::InputEvent down{ui::InputEvent::Type::MouseDown};
    down.x = x, down.y = y, down.clicks = clicks;
    editor.handle(down);
    settle(editor, width, height);  // let ImGui see the press
    ui::InputEvent up{ui::InputEvent::Type::MouseUp};
    up.x = x, up.y = y;
    editor.handle(up);
    settle(editor, width, height);
}

void hover(ui::Editor& editor, double x, double y) {
    ui::InputEvent move{ui::InputEvent::Type::MouseMove};
    move.x = x, move.y = y;
    editor.handle(move);
}

struct Area {
    int32_t id;
    std::shared_ptr<api::Area> area;
    explicit Area(int32_t language = i18n::kEnglish) {
        id = api::Registry::shared().create(false);  // an area on a form: menus, tools, panels
        area = api::Registry::shared().get(id);
        area->doc.settings.areaProperties[i18n::kLanguageProperty] = language;
    }
    ~Area() { api::Registry::shared().destroy(id); }
    Document& doc() { return area->doc; }
};

ChartData salesData() {
    ChartData d;
    d.categories = {"Q1", "Q2", "Q3", "Q4"};
    d.series = {"North", "South", "West"};
    d.values = {12, 15, 14, 18, 9, 11, 13, 12, 6, 8, 11, 14};
    return d;
}

ObjectId addChart(Document& doc, int32_t type, Rect frame) {
    ObjectId chart = 0;
    if (api::chartFromData(doc, type, 1, salesData(), {}, chart) != 0) fail("chartFromData");
    Object* o = nullptr;
    api::chartObject(doc, chart, o);
    if (o) o->bounds = frame;
    return chart;
}

}  // namespace

// One screenshot: a fresh area on a form, set up by `build`, then `act` on the editor.
void screen(const std::string& name, double width, double height, int32_t language,
            const std::function<void(Document&)>& build, const std::function<void(ui::Editor&)>& act = {}) {
    Area a(language);
    build(a.doc());
    ui::Editor editor(a.area);
    editor.setViewport(width, height, kScale);
    settle(editor, width, height);
    if (act) act(editor);
    shoot(editor, width, height, name);
}

// The menu bar's titles, in points from the left (English).
constexpr double kFile = 16, kEdit = 41, kChart = 70, kObject = 108, kDatabase = 153, kArrange = 202;

ObjectId salesChart(Document& doc, int32_t type = kColumn) {
    ObjectId c = addChart(doc, type, Rect{30, 50, 430, 300});
    Object* o = nullptr;
    api::chartObject(doc, c, o);
    if (o) o->chart->axes[2].title = "Units sold", o->chart->axes[2].titlePosition = 2;  // values axis title, left
    return c;
}

ObjectId title(Document& doc) {
    ObjectId t = 0;
    api::drawText(doc, Rect{30, 12, 430, 40}, "Quarterly sales by region", t);
    TextStyle style;
    style.size = 18;
    style.style = kStyleBold;
    style.justification = kJustCenter;
    api::setText(doc, t, style);
    return t;
}

void selectOnly(Document& doc, ObjectId id) {
    api::select(doc, -1, 0);
    api::select(doc, id, 1);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: manual_screens <output folder>\n");
        return 2;
    }
    gOut = argv[1];
    const int32_t en = i18n::kEnglish;
    constexpr double W = 640, H = 420;

    auto overview = [](Document& d) {
        title(d);
        selectOnly(d, salesChart(d));
    };
    screen("editor-overview", W, H, en, overview);
    screen("editor-rulers", W, H, en, [&](Document& d) {
        overview(d);
        d.settings.display[9] = 1;
    });

    // Menus: click the title, hover an item that opens a submenu.
    auto menu = [&](const std::string& name, double x, double hoverY) {
        screen(name, W, H, en, overview, [&, x, hoverY](ui::Editor& e) {
            click(e, W, H, x, 10);
            if (hoverY > 0) {
                hover(e, x + 20, hoverY);
                settle(e, W, H);
                settle(e, W, H);
            }
        });
    };
    menu("menu-file", kFile, 0);
    menu("menu-edit", kEdit, 0);
    menu("menu-chart", kChart, 44);
    menu("menu-object", kObject, 0);
    menu("menu-database", kDatabase, 0);
    menu("menu-arrange", kArrange, 0);

    // Panels drawn inside the area.
    auto panel = [&](const std::string& name, int32_t command, const std::function<void(Document&)>& build,
                     double width = 640, double height = 420) {
        screen(name, width, height, en, build, [&, command](ui::Editor& e) {
            if (!e.openPanel(command)) fail("panel not available: " + name);
            settle(e, width, height);
        });
    };
    panel("panel-options", 4010, overview, W, 520);
    panel("panel-axis", 14002, overview, W, 480);
    panel("panel-titles", 16002, overview);
    panel("panel-legends", 4007, overview);
    panel("panel-values", 4009, overview);
    panel("panel-tips", 4017, overview);
    panel("panel-properties", 2011, overview);
    panel("panel-view", 4012, [](Document& d) {
        title(d);
        selectOnly(d, salesChart(d, k3DColumn));
    });
    panel("panel-align", 24006, [](Document& d) {
        ObjectId a = 0, b = 0;
        api::drawRectangle(d, Rect{40, 60, 200, 140}, 0, a);
        api::drawOval(d, Rect{260, 90, 400, 200}, b);
        api::select(d, a, 1);
        api::select(d, b, 1);
    });

    // Database panels need the database's structure.
    api::setStructure({{1, "Sales", {{1, "Region", 0}, {2, "Quarter", 0}, {3, "Amount", 1}, {4, "Units", 9}}},
                       {2, "People", {{1, "Name", 0}}}});
    panel("panel-new-chart", 4002, [](Document&) {}, W, 480);
    panel("panel-print-merge", 1010, [](Document&) {});
    panel("panel-paste-field", 6001, [](Document&) {});
    screen("database-references", W, 200, en, [](Document& d) {
        ObjectId t = 0;
        api::drawText(d, Rect{30, 20, 430, 80}, "Region:  \nAmount:  ", t);
        Object* o = d.find(t);
        Reference region;
        region.table = 1, region.field = 1, region.label = "«[Sales]Region»";
        Reference amount;
        amount.table = 1, amount.field = 3, amount.format = "$###,##0.00";
        amount.label = "«[Sales]Amount; $###,##0.00»";
        api::insertReference(d, t, 9, 9, region);
        int32_t at = int32_t(o->content.size());  // ASCII text so far, plus one reference character
        (void)at;
        api::insertReference(d, t, 19, 19, amount);
        selectOnly(d, t);
    });
    api::setStructure({});

    // Per-character styles while a text object is edited.
    screen("text-styles", W, 220, en, [](Document& d) {
        ObjectId t = 0;
        api::drawText(d, Rect{30, 30, 470, 110}, "Sales rose 12% in the fourth quarter.", t);
        Object* o = d.find(t);
        TextStyle base;
        base.size = 16;
        api::setText(d, t, base);
        std::vector<TextStyle> styles(37, o->text);
        for (int i = 11; i < 14; ++i) styles[i].style = kStyleBold, styles[i].color = makeColor(0x1F, 0x6F, 0xB4);
        for (int i = 22; i < 36; ++i) styles[i].style = kStyleItalic;
        setCharacterStyles(*o, styles);
        d.editing = t;
        d.highlightFirst = 22, d.highlightLast = 36;
        selectOnly(d, t);
    });

    // The interface in Japanese.
    screen("editor-japanese", W, H, i18n::kJapanese, overview, [&](ui::Editor& e) { click(e, W, H, kChart + 30, 10); });

    // Button mode: a small area on a form drawn as a button titled with its variable name.
    screen("button-mode", 240, 60, en, [](Document&) {}, [](ui::Editor& e) { e.setButton("vSalesChart", false); });

    return gFailures ? 1 : 0;
}

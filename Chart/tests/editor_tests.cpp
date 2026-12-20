#include "test.h"

#include "core/Api.h"
#include "core/Scene.h"
#include "core/Strings.h"
#include "render/SkiaRenderer.h"
#include "ui/Editor.h"

#include <algorithm>
#include <fstream>
#include <vector>

using namespace ct;

namespace {

std::vector<uint8_t> frame(ui::Editor& editor) {
    std::vector<uint8_t> pixels(size_t(400) * 300 * 4);
    CHECK(editor.render(pixels.data(), 400, 300, 400 * 4));
    return pixels;
}

}  // namespace

TEST(ime_composition_is_drawn_but_not_stored) {
    int32_t id = api::Registry::shared().create(true);
    auto area = api::Registry::shared().get(id);
    ObjectId text = 0;
    CHECK(api::drawText(area->doc, Rect{20, 20, 300, 80}, "Hello", text) == 0);
    area->doc.editing = text;
    area->doc.highlightFirst = area->doc.highlightLast = 5;
    {
        ui::Editor editor(area);
        editor.setViewport(400, 300, 1);
        CHECK(editor.isEditingText());
        auto plain = frame(editor);

        editor.setMarkedText("にほん", 3);
        CHECK(editor.hasMarkedText());
        auto composing = frame(editor);
        CHECK(composing != plain);  // composition and its underline are drawn
        CHECK(area->doc.find(text)->content == "Hello");
        CHECK(area->doc.highlightFirst == 5 && area->doc.highlightLast == 5);
        CHECK(!area->doc.canUndo());

        Rect caret;
        CHECK(editor.caretRect(caret));
        CHECK(caret.l > 20 && caret.t > 20 && caret.height() > 4);

        editor.commitText("日本");
        CHECK(!editor.hasMarkedText());
        CHECK(area->doc.find(text)->content == "Hello日本");
        CHECK(area->doc.highlightLast == 7);

        editor.textKey(ui::Key::Backspace, 0);
        CHECK(area->doc.find(text)->content == "Hello日");

        editor.setMarkedText("ご", 1);
        editor.setMarkedText("", 0);  // composition cancelled
        CHECK(area->doc.find(text)->content == "Hello日");
    }
    api::Registry::shared().destroy(id);
}

TEST(other_size_and_width_panels) {
    int32_t id = api::Registry::shared().create(false);  // on screen: dialogs are available
    auto area = api::Registry::shared().get(id);
    ObjectId rect = 0, text = 0;
    CHECK(api::drawRectangle(area->doc, Rect{20, 40, 120, 100}, 0, rect) == 0);
    CHECK(api::drawText(area->doc, Rect{150, 40, 300, 90}, "Hello", text) == 0);
    {
        ui::Editor editor(area);
        editor.setViewport(400, 300, 1);
        // No selection: not available.
        CHECK(!editor.openPanel(api::kCommandOtherWidth));
        area->doc.select(rect, 1);
        CHECK(ui::Editor::hasPanel(api::kCommandOtherWidth));
        CHECK(!ui::Editor::hasPanel(2001));
        auto before = frame(editor);
        CHECK(editor.openPanel(api::kCommandOtherWidth));
        CHECK(editor.panelOpen());
        CHECK(!editor.openPanel(api::kCommandOtherSize));  // one panel at a time
        CHECK_EQ(editor.panelNumber(), area->doc.find(rect)->line.width);
        CHECK(editor.wantsFrames());
        frame(editor);  // an auto-sized ImGui window is measured on its first frame
        auto shown = frame(editor);
        CHECK(shown != before);  // the panel is drawn over the area
        // Out of range: the panel stays open with the error.
        editor.setPanelNumber(500);
        CHECK_EQ(editor.closePanel(true), int32_t(kErrNoAttribute));
        CHECK(editor.panelOpen());
        editor.setPanelNumber(3.5);
        CHECK_EQ(editor.closePanel(true), int32_t(kOK));
        CHECK(!editor.panelOpen());
        CHECK_EQ(area->doc.find(rect)->line.width, 3.5);
        CHECK(area->doc.undo());
        CHECK(area->doc.find(rect)->line.width != 3.5);
        // While a panel is open, clicks do not reach the document; Cancel changes nothing.
        area->doc.deselectAll();
        area->doc.select(text, 1);
        CHECK(editor.openPanel(api::kCommandOtherSize));
        int32_t size = area->doc.find(text)->text.size;
        ui::InputEvent down{ui::InputEvent::Type::MouseDown};
        down.x = 60;
        down.y = 70;
        editor.handle(down);
        ui::InputEvent up{ui::InputEvent::Type::MouseUp};
        up.x = 60;
        up.y = 70;
        editor.handle(up);
        CHECK(area->doc.find(text)->selected);
        CHECK(!area->doc.find(rect)->selected);
        editor.setPanelNumber(40);
        editor.closePanel(false);
        CHECK_EQ(area->doc.find(text)->text.size, size);
    }
    // Offscreen areas have no dialogs.
    int32_t off = api::Registry::shared().create(true);
    auto offArea = api::Registry::shared().get(off);
    ObjectId r2 = 0;
    CHECK(api::drawRectangle(offArea->doc, Rect{0, 0, 10, 10}, 0, r2) == 0);
    offArea->doc.select(r2, 1);
    {
        ui::Editor editor(offArea);
        CHECK(!editor.openPanel(api::kCommandOtherWidth));
    }
    api::Registry::shared().destroy(off);
    api::Registry::shared().destroy(id);
}

TEST(toolbar_wraps_when_labels_do_not_fit) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    {
        ui::Editor editor(area);
        std::vector<uint8_t> pixels(size_t(1600) * 400 * 4);
        auto settle = [&](double width) {
            editor.setViewport(width, 200, 2);
            for (int i = 0; i < 3; ++i) editor.render(pixels.data(), int(width * 2), 400, size_t(width * 2) * 4);
            return editor.chromeHeight();
        };
        area->doc.settings.areaProperties[i18n::kLanguageProperty] = i18n::kEnglish;
        double oneRow = settle(800);
        // Japanese labels in a narrow area need a second row: the chrome grows, and shrinks back.
        area->doc.settings.areaProperties[i18n::kLanguageProperty] = i18n::kJapanese;
        double narrow = settle(320);
        CHECK(narrow > oneRow);
        CHECK_EQ(settle(800), oneRow);
    }
    api::Registry::shared().destroy(id);
}

TEST(button_mode_draws_a_titled_button) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    ObjectId rect = 0;
    CHECK(api::drawRectangle(area->doc, Rect{20, 40, 120, 100}, 0, rect) == 0);
    {
        ui::Editor editor(area);
        editor.setViewport(400, 300, 1);
        auto normal = frame(editor);
        editor.setButton("Sales", false);
        auto button = frame(editor);
        CHECK(button != normal);
        // The face is white (light mode) and the title is dark: count both near the centre row.
        auto at = [&](const std::vector<uint8_t>& px, int x, int y) { return px.data() + (size_t(y) * 400 + x) * 4; };
        int dark = 0;
        for (int x = 150; x < 250; ++x) {
            for (int y = 140; y < 160; ++y) dark += at(button, x, y)[0] < 0x60;
        }
        CHECK(dark > 20);                    // the title's glyphs
        CHECK(at(button, 20, 280)[1] == 0xFF);  // the face, away from the title
        editor.setButton("Sales", true);
        CHECK(at(frame(editor), 20, 280)[1] < 0xFF);  // held down: a darker face
        editor.setButton("", false);
        auto again = frame(editor);  // the document again (the page is white, not the face)
        CHECK(std::equal(at(again, 20, 280), at(again, 20, 280) + 4, at(normal, 20, 280)));
    }
    api::Registry::shared().destroy(id);
}

TEST(alerts_follow_the_area_properties) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    ChartData d;
    d.categories = {"A", "B"};
    d.series = {"1"};
    d.values = {3, 5};
    ObjectId chart = 0;
    CHECK(api::chartFromData(area->doc, kColumn, 1, d, {}, chart) == 0);
    CHECK(api::select(area->doc, chart, 1) == 0);
    // Change alert: only for another type of the selected chart.
    CHECK(api::alertFor(*area, 12003) == api::Alert::ChangeType);
    CHECK(api::alertFor(*area, 12002) == api::Alert::None);
    // Save alert: New and Open with unsaved changes.
    CHECK(area->doc.dirty);
    CHECK(api::alertFor(*area, api::kCommandNew) == api::Alert::Save);
    CHECK(api::alertFor(*area, api::kCommandOpen) == api::Alert::Save);
    CHECK(api::alertFor(*area, api::kCommandImport) == api::Alert::None);
    area->doc.settings.changeAlert = 0;
    area->doc.settings.saveAlert = 0;
    CHECK(api::alertFor(*area, 12003) == api::Alert::None);
    CHECK(api::alertFor(*area, api::kCommandNew) == api::Alert::None);
    area->doc.settings.changeAlert = 1;
    area->doc.settings.saveAlert = 1;
    {
        // The editor leaves an alerting command to the host (4D dialogs), and runs others.
        ui::Editor editor(area);
        editor.runCommand(12003);
        editor.runCommand(15001);
        auto queued = editor.takeMenuCommands();
        CHECK(queued.size() == 1 && queued[0] == 12003);
    }
    // New leaves an empty document without unsaved changes or a file.
    area->path = "/tmp/a.4dct";
    CHECK(api::doCommand(*area, api::kCommandNew) == 0);
    CHECK(!area->doc.dirty && area->path.empty() && area->doc.objects.empty());
    CHECK(api::alertFor(*area, api::kCommandNew) == api::Alert::None);
    // Offscreen areas have no user interface, so no alerts.
    int32_t offscreen = api::Registry::shared().create(true);
    auto other = api::Registry::shared().get(offscreen);
    other->doc.touch();
    CHECK(api::alertFor(*other, api::kCommandNew) == api::Alert::None);
    api::Registry::shared().destroy(offscreen);
    api::Registry::shared().destroy(id);
}

TEST(rulers_frame_the_document) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    for (int item : {1, 2, 3}) area->doc.settings.display[item] = 0;  // no menu bar or tools
    ObjectId rect = 0;
    CHECK(api::drawRectangle(area->doc, Rect{40, 40, 80, 80}, 0, rect) == 0);
    api::select(area->doc, 0, 0);
    ui::Editor editor(area);
    editor.setViewport(400, 300, 1);
    auto at = [](const std::vector<uint8_t>& px, int x, int y) { return px.data() + (size_t(y) * 400 + x) * 4; };
    auto white = [&](const std::vector<uint8_t>& px, int x, int y) {
        const uint8_t* p = at(px, x, y);
        return p[0] == 0xFF && p[1] == 0xFF && p[2] == 0xFF;
    };
    auto off = frame(editor);
    CHECK(white(off, 5, 150) && white(off, 200, 5));  // the page reaches the area's edges
    // Display > Rulers (17005) turns display item 9 on.
    CHECK(!api::menuStatus(*area, 17005).checked);
    CHECK(api::doCommand(*area, 17005) == 0);
    CHECK(api::menuStatus(*area, 17005).checked);
    auto on = frame(editor);
    CHECK(!white(on, 5, 150) && !white(on, 200, 5));  // the bands
    CHECK(white(on, 20, 20));                           // the page, inside them
    int ticks = 0;
    for (int x = 17; x < 400; ++x) ticks += at(on, x, 15)[0] < 0xE0;  // the top band's baseline row
    CHECK(ticks > 300);
    ticks = 0;
    for (int x = 17; x < 400; ++x) ticks += at(on, x, 13)[0] < 0xE0;  // above it: the tick marks only
    CHECK(ticks > 10 && ticks < 120);
    // The document moves by the ruler: a click at (16 + 60, 16 + 60) is inside the rectangle.
    ui::InputEvent down{ui::InputEvent::Type::MouseDown};
    down.x = down.y = 76;
    editor.handle(down);
    ui::InputEvent up{ui::InputEvent::Type::MouseUp};
    up.x = up.y = 76;
    editor.handle(up);
    CHECK(area->doc.find(rect)->selected);
    // A click on a ruler is not a click in the document.
    api::select(area->doc, 0, 0);
    down.x = 8;
    down.y = 60;
    editor.handle(down);
    up.x = 8;
    up.y = 60;
    editor.handle(up);
    CHECK(!area->doc.find(rect)->selected);
    api::Registry::shared().destroy(id);
}

TEST(dialog_panels_edit_a_copy_and_apply_once) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    Document& d = area->doc;
    ChartData data;
    data.categories = {"Q1", "Q2", "Q3"};
    data.series = {"North", "South"};
    data.values = {3, 5, 4, 2, 4, 6};
    ObjectId chart = 0;
    CHECK(api::chartFromData(d, kColumn, 1, data, {}, chart) == 0);
    ui::Editor editor(area);
    editor.setViewport(600, 400, 1);
    // Without a selected chart the chart panels are unavailable; Properties is not.
    api::select(d, 0, 0);
    CHECK(!editor.openPanel(4010));
    CHECK(api::menuStatus(*area, 2011).available);
    CHECK(api::select(d, chart, 1) == 0);
    auto spec = [&]() -> ChartSpec& { return *d.find(chart)->chart; };

    // Properties: alerts, print order and document size; one undo step.
    CHECK(editor.openPanel(2011));
    editor.panel().settings.changeAlert = 0;
    editor.panel().settings.width = 5000;  // too large: stays open with error 51
    CHECK(editor.closePanel(true) == kErrObjectSize);
    CHECK(editor.panelOpen() && d.settings.changeAlert == 1);
    editor.panel().settings.width = 800;
    CHECK(editor.closePanel(true) == kOK);
    CHECK(d.settings.changeAlert == 0 && d.settings.width == 800);
    CHECK(d.undo());
    CHECK(d.settings.changeAlert == 1 && d.settings.width == 588);

    // Cancel leaves the document as it was.
    CHECK(editor.openPanel(4007));
    editor.panel().chart.legend.display = 0;
    CHECK(editor.closePanel(false) == kOK);
    CHECK(spec().legend.display == 1);

    // Options: legacy elements and the extension block, through setOptions.
    CHECK(editor.openPanel(4010));
    CHECK(editor.panel().options.size() == 40 && editor.panel().options[3] == 30);  // the gap's default
    editor.panel().options[0] = 1;   // horizontal
    editor.panel().options[27] = 8;  // element 28: corner radius
    editor.panel().options[29] = 2;  // element 30: series 2 on the second axis
    CHECK(editor.closePanel(true) == kOK);
    CHECK(spec().option(1, 0) == 1 && spec().option(28, 0) == 8 && spec().option(30, 0) == 2);
    CHECK(editor.openPanel(4010));
    editor.panel().options[26] = 95;  // element 27 out of range (0-90): error 52, nothing changes
    CHECK(editor.closePanel(true) == kErrNoAttribute);
    editor.closePanel(false);
    CHECK(spec().option(1, 0) == 1);

    // Axis: the second item is the values axis of a 2D chart.
    CHECK(api::axisForCommand(14002, kColumn) == 2 && api::axisForCommand(14002, k3DColumn) == 1);
    CHECK(!api::menuStatus(*area, 14003).available);  // 3D only
    CHECK(editor.openPanel(14002));
    editor.panel().chart.axes[2].scale.maxAuto = false;
    editor.panel().chart.axes[2].scale.maximum = 50;
    editor.panel().chart.axes[2].labelFormat = "#,##0";
    CHECK(editor.closePanel(true) == kOK);
    CHECK(!spec().axes[2].scale.maxAuto && spec().axes[2].scale.maximum == 50 && spec().axes[2].labelFormat == "#,##0");
    CHECK(spec().data.seriesCount() == 2);  // the data is untouched

    // Titles, Values and Tips.
    CHECK(editor.openPanel(16001));
    CHECK(editor.panel().axis == 0);
    editor.panel().chart.axes[0].title = "Quarter";
    editor.panel().chart.axes[0].titlePosition = 3;
    CHECK(editor.closePanel(true) == kOK);
    CHECK(spec().axes[0].title == "Quarter" && spec().axes[0].titlePosition == 3);
    CHECK(editor.openPanel(4009));
    editor.panel().chart.values.position = 1;
    CHECK(editor.closePanel(true) == kOK && spec().values.position == 1);
    CHECK(editor.openPanel(4017));
    editor.panel().chart.tips.status = 1;
    editor.panel().chart.tips.axis = 4;
    CHECK(editor.closePanel(true) == kOK && spec().tips.status == 1 && spec().tips.axis == 4);

    // View: 3D charts only; rotation 0-360 (an extension of 0-90), elevation 0-90.
    CHECK(!api::menuStatus(*area, 4012).available);
    CHECK(api::doCommand(*area, 13001) == 0);  // 3D column
    CHECK(api::menuStatus(*area, 4012).available && api::menuStatus(*area, 14003).available);
    CHECK(api::menuStatus(*area, 14002).name == "Series axis");
    CHECK(editor.openPanel(4012));
    editor.panel().chart.rotation = 400;
    CHECK(editor.closePanel(true) == kErrChartValue);
    editor.panel().chart.rotation = 60;
    editor.panel().chart.elevation = 95;
    CHECK(editor.closePanel(true) == kErrChartValue);
    editor.panel().chart.elevation = 45;
    CHECK(editor.closePanel(true) == kOK && spec().rotation == 60 && spec().elevation == 45);
    CHECK(editor.openPanel(4012));
    editor.panel().chart.rotation = 250;
    CHECK(editor.closePanel(true) == kOK && spec().rotation == 250);

    // Align Objects: two or more selected objects.
    ObjectId rect = 0;
    CHECK(api::drawRectangle(d, Rect{300, 300, 340, 330}, 0, rect) == 0);
    api::select(d, -1, 1);
    CHECK(editor.openPanel(24006));
    editor.panel().alignH = 1;  // left edges
    CHECK(editor.closePanel(true) == kOK);
    CHECK(d.find(rect)->bounds.normalized().l == d.find(chart)->bounds.normalized().l);
    api::Registry::shared().destroy(id);
}

TEST(every_panel_draws) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    ChartData data;
    data.categories = {"A", "B"};
    data.series = {"1", "2"};
    data.values = {3, 5, 2, 4};
    for (int32_t type : {kColumn, kPie, kXY, kPictureChart, k3DColumn, k3DTriangle, k3DSurface}) {
        area->doc = Document{};
        ObjectId chart = 0, rect = 0;
        CHECK(api::chartFromData(area->doc, type, 1, data, {}, chart) == 0);
        CHECK(api::drawRectangle(area->doc, Rect{400, 300, 440, 340}, 0, rect) == 0);
        ui::Editor editor(area);
        editor.setViewport(700, 500, 2);
        for (int32_t c : {2011, 4007, 4009, 4010, 4012, 4017, 14001, 14002, 14003, 16001, 16002, 16003, 24006}) {
            api::select(area->doc, c == 24006 ? -1 : chart, 1);
            if (c != 24006) api::select(area->doc, rect, 0);
            if (!api::menuStatus(*area, c).available) continue;
            CHECK(editor.openPanel(c));
            std::vector<uint8_t> pixels(size_t(1400) * 1000 * 4);
            for (int i = 0; i < 3; ++i) CHECK(editor.render(pixels.data(), 1400, 1000, 1400 * 4));
            CHECK(editor.panelOpen());
            editor.closePanel(false);
        }
    }
    api::Registry::shared().destroy(id);
}

TEST(grid_lines_follow_the_chart_axes) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    ChartData data;
    data.categories = {"A", "B"};
    data.series = {"1"};
    data.values = {3, 5};
    ObjectId chart = 0;
    CHECK(api::chartFromData(area->doc, kColumn, 1, data, {}, chart) == 0);
    api::select(area->doc, chart, 1);
    auto& axes = area->doc.find(chart)->chart->axes;
    // 2D: 15002 is the values grid, and the menu shows the same axis checked.
    CHECK(api::doCommand(*area, 15002) == 0);
    CHECK(axes[2].majorGrid && !axes[1].majorGrid);
    CHECK(api::menuStatus(*area, 15002).checked);
    CHECK(api::doCommand(*area, 15003) == kErrItemDisabled);  // 3D only
    api::Registry::shared().destroy(id);
}

TEST(styled_text_edits_in_the_area) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    Document& d = area->doc;
    for (int item : {1, 2, 3}) d.settings.display[item] = 0;  // the document at the area's origin
    ObjectId text = 0;
    CHECK(api::drawText(d, Rect{20, 20, 380, 200}, "Hello world", text) == 0);
    ui::Editor editor(area);
    editor.setViewport(400, 300, 1);
    auto plain = frame(editor);
    // Double-click places the caret where clicked: before "world" (x ~ 20 + 2 + width("Hello ")).
    double before = 22 + sharedMeasurer().width("Hello ", d.find(text)->text);
    ui::InputEvent down{ui::InputEvent::Type::MouseDown};
    down.x = before + 1;
    down.y = 28;
    down.clicks = 2;
    editor.handle(down);
    ui::InputEvent up{ui::InputEvent::Type::MouseUp};
    up.x = down.x;
    up.y = down.y;
    editor.handle(up);
    CHECK(d.editing == text && d.highlightFirst == 6 && d.highlightLast == 6);
    // Shift+End selects "world"; the Text menu makes it 36-point bold.
    ui::InputEvent end{ui::InputEvent::Type::Key};
    end.key = ui::Key::End;
    end.modifiers = ui::kShift;
    editor.handle(end);
    CHECK(d.highlightFirst == 6 && d.highlightLast == 11);
    auto highlighted = frame(editor);
    CHECK(highlighted != plain);  // the selection is drawn
    CHECK(api::doCommand(*area, 9002) == 0 && api::doCommand(*area, 8007) == 0);
    const Object& o = *d.find(text);
    CHECK(o.runs.size() == 1 && o.runs[0].style.size == 36);
    // The caret at the end stands on the tall line; typed text continues the run.
    Rect caret;
    CHECK(editor.caretRect(caret));
    CHECK(caret.height() >= 36);
    ui::InputEvent right{ui::InputEvent::Type::Key};
    right.key = ui::Key::End;
    editor.handle(right);
    editor.commitText("!");
    CHECK(d.find(text)->content == "Hello world!" && d.find(text)->runs[0].length == 6);
    // Drawn: the big bold run makes the first line taller than in plain text.
    d.editing = 0;
    d.highlightFirst = d.highlightLast = kUndefined;
    api::select(d, 0, 0);
    auto styled = frame(editor);
    auto inkRows = [&](const std::vector<uint8_t>& px) {
        int rows = 0;
        for (int y = 20; y < 120; ++y) {
            bool ink = false;
            for (int x = 22; x < 380 && !ink; ++x) ink = px[(size_t(y) * 400 + x) * 4] < 0x80;
            rows += ink;
        }
        return rows;
    };
    CHECK(inkRows(styled) > inkRows(plain) + 10);
    api::Registry::shared().destroy(id);
}

TEST(database_panels) {
    api::setStructure({{1, "Sales", {{1, "Region", 0}, {2, "Amount", 1}, {3, "Units", 9}, {4, "Photo", 3}}},
                       {2, "People", {{1, "Name", 0}}}});
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    Document& d = area->doc;
    ui::Editor editor(area);
    editor.setViewport(600, 400, 2);
    std::vector<uint8_t> pixels(size_t(1200) * 800 * 4);
    auto draw = [&] { for (int i = 0; i < 3; ++i) CHECK(editor.render(pixels.data(), 1200, 800, 1200 * 4)); };

    // Paste Field without edited text: a new text object holding the reference.
    CHECK(api::menuStatus(*area, 6001).available);
    CHECK(editor.openPanel(6001));
    draw();
    editor.panel().field = 1;  // Amount
    CHECK(editor.closePanel(true) == kOK);
    CHECK(d.objects.size() == 1 && d.objects[0].references.size() == 1);
    CHECK(d.objects[0].references[0].label == "«[Sales]Amount»" && d.objects[0].references[0].field == 2);
    auto requests = editor.takeHostRequests();
    CHECK(requests.size() == 1 && requests[0].command == 6001);  // the host fills in the value

    // Format: the reference highlighted.
    ObjectId text = d.objects[0].id;
    CHECK(api::setHighlight(d, text, 0, 1) == 0);
    CHECK(api::menuStatus(*area, 6002).available && api::menuStatus(*area, 6004).available);
    CHECK(!api::menuStatus(*area, 6003).available);  // already a reference
    CHECK(editor.openPanel(6002));
    draw();
    editor.panel().format = "$###,##0.00";
    CHECK(editor.closePanel(true) == kOK);
    CHECK(d.find(text)->references[0].format == "$###,##0.00");
    CHECK(d.find(text)->references[0].label == "«[Sales]Amount; $###,##0.00»");
    requests = editor.takeHostRequests();
    CHECK(requests.size() == 1 && requests[0].command == 6002);
    api::setReferenceFormat(d.find(text)->references[0], "");
    CHECK(d.find(text)->references[0].label == "«[Sales]Amount»");

    // Unreference (references shown): the label without « and » becomes text.
    CHECK(api::doCommand(*area, 6004) == 0);
    CHECK(d.find(text)->content == "[Sales]Amount" && d.highlightLast == 13);
    // Reference: the selected text becomes an expression.
    CHECK(api::setHighlight(d, text, 0, 13) == 0);
    CHECK(api::doCommand(*area, 6003) == 0);
    CHECK(d.find(text)->references.size() == 2 && d.find(text)->references[1].expression == "[Sales]Amount");
    CHECK(utf8Length(d.find(text)->content) == 1);

    // New chart: the request carries the type and fields; the host reads the records.
    d.editing = 0;
    CHECK(editor.openPanel(4002));
    editor.panel().chartType = kLine;
    editor.panel().categoryField = 1;
    CHECK(editor.closePanel(true) == kErrField);  // no values field yet
    editor.panel().valuesFields = {2, 3};
    draw();
    CHECK(editor.closePanel(true) == kOK);
    requests = editor.takeHostRequests();
    CHECK(requests.size() == 1 && requests[0].command == 4002 && requests[0].chartType == kLine);
    CHECK(requests[0].source.kind == 1 && requests[0].source.table == 1 && requests[0].source.valuesFields.size() == 2);

    // Print Merge: a table.
    CHECK(editor.openPanel(1010));
    editor.panel().table = 1;
    draw();
    CHECK(editor.closePanel(true) == kOK);
    requests = editor.takeHostRequests();
    CHECK(requests.size() == 1 && requests[0].command == 1010 && requests[0].table == 2);

    // Without a database: unavailable.
    api::setStructure({});
    CHECK(!api::menuStatus(*area, 6001).available && !editor.openPanel(4002));
    api::Registry::shared().destroy(id);
}

TEST(registry_alias_shares_the_area) {
    int32_t id = api::Registry::shared().create(false);
    int32_t alias = api::Registry::shared().alias(id);
    CHECK(alias != 0 && alias != id);
    CHECK(api::Registry::shared().get(alias) == api::Registry::shared().get(id));
    api::Registry::shared().destroy(alias);  // closing the full window keeps the form's area
    CHECK(api::Registry::shared().get(id) != nullptr);
    CHECK(api::Registry::shared().alias(alias) == 0);
    api::Registry::shared().destroy(id);
}

// The extension chart types (docs/chart-extensions.md) in the editor: the Options panel shows
// each type's options and applies them, the Chart > 2D menu offers the types whose data fits,
// and a click selects parts 11 and 12 (CT GET CHART PART).
TEST(options_panel_for_new_types) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    struct Case {
        int32_t type;
        size_t element;  // a type option to change in the panel
        int32_t value;
    };
    for (Case k : {Case{kBubble, 1, 30}, Case{kWaterfall, 2, 0}, Case{kStock, 1, 2}, Case{kHistogram, 1, 4},
                   Case{kBoxPlot, 3, 1}, Case{kHeatMap, 2, 1}}) {
        area->doc = Document{};
        ChartData data;
        data.categories = {"A", "B", "C", "D"};
        data.series = {"1", "2"};
        data.values = {3, 5, 2, 4, 6, 8, 1, 3};
        if (k.type == kWaterfall) data.series = {"1"}, data.values = {3, -1, 2, 4};
        ObjectId chart = 0;
        CHECK(api::chartFromData(area->doc, k.type, 1, data, {}, chart) == 0);
        api::select(area->doc, chart, 1);
        ui::Editor editor(area);
        editor.setViewport(700, 500, 2);
        CHECK(api::menuStatus(*area, 4010).available);
        CHECK(editor.openPanel(4010));
        std::vector<uint8_t> pixels(size_t(1400) * 1000 * 4);
        for (int i = 0; i < 3; ++i) CHECK(editor.render(pixels.data(), 1400, 1000, 1400 * 4));
        std::vector<uint8_t> png;
        if (encodePNG(pixels.data(), 1400, 1000, 1400 * 4, png))
            std::ofstream("export-options-" + std::to_string(k.type) + ".png", std::ios::binary)
                .write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
        CHECK(editor.panel().options.size() == 40);
        CHECK(editor.panel().options[0] == ChartSpec::defaultOptions(k.type)[0]);
        editor.panel().options[k.element - 1] = k.value;
        CHECK(editor.closePanel(true) == kOK);
        CHECK(area->doc.find(chart)->chart->option(k.element, -1) == k.value);
        // Out of range: error 52, the panel stays open and nothing changes.
        CHECK(editor.openPanel(4010));
        editor.panel().options[0] = 999;
        CHECK(editor.closePanel(true) == kErrNoAttribute);
        CHECK(editor.panelOpen());
        editor.closePanel(false);
        CHECK(area->doc.find(chart)->chart->option(k.element, -1) == k.value);
        // The type's menu item is checked.
        CHECK(api::menuStatus(*area, 12000 + k.type).checked);
    }
    // Two series: no waterfall; the other new types are offered.
    CHECK(!api::menuStatus(*area, 12010).available);
    for (int32_t c : {12009, 12011, 12012, 12013, 12014}) CHECK(api::menuStatus(*area, c).available);
    api::Registry::shared().destroy(id);
}

TEST(click_selects_new_parts) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    // A click on the middle of the part's first line, through the editor (no menu bar, toolbars
    // or rulers, so area and document coordinates are the same); CT GET CHART PART reads the
    // selected part.
    auto clickPart = [&](ObjectId chart, int32_t part, int32_t& got, int32_t& spec) {
        area->doc.settings.display = {{1, 0}, {2, 0}, {3, 0}, {6, 0}, {9, 0}};
        api::select(area->doc, 0, 0);
        ui::Editor editor(area);
        editor.setViewport(700, 500, 1);
        frame(editor);
        Scene s;
        buildDocumentScene(area->doc, s, sharedMeasurer());
        got = spec = -1;
        for (const auto& op : s.ops) {
            if (op.partType != part || op.kind != DrawOp::Kind::Line) continue;
            ui::InputEvent down{ui::InputEvent::Type::MouseDown};
            down.x = (op.a.x + op.b.x) / 2;
            down.y = (op.a.y + op.b.y) / 2;
            editor.handle(down);
            ui::InputEvent up{ui::InputEvent::Type::MouseUp};
            up.x = down.x, up.y = down.y;
            editor.handle(up);
            const ChartSpec& c = *area->doc.find(chart)->chart;
            got = c.selectedPartType, spec = c.selectedPartSpecifics;
            return;
        }
    };
    ChartData data;
    data.categories = {"A", "B", "C"};
    data.series = {"S"};
    data.values = {5, -2, 3};
    ObjectId chart = 0;
    CHECK(api::chartFromData(area->doc, kWaterfall, 1, data, {}, chart) == 0);
    int32_t got, spec;
    clickPart(chart, kPartConnector, got, spec);
    CHECK(got == kPartConnector && spec == 0);
    area->doc = Document{};
    data.categories = {"1", "2", "3", "4", "5"};
    data.series = {"Alpha", "Beta"};
    data.values = {1, 2, 3, 4, 5, 2, 4, 6, 8, 10};
    CHECK(api::chartFromData(area->doc, kBoxPlot, 1, data, {}, chart) == 0);
    clickPart(chart, kPartBox, got, spec);
    CHECK(got == kPartBox && (spec == 100 || spec == 200));
    api::Registry::shared().destroy(id);
    api::Registry::shared().destroy(id);
}

// Option/Alt-drag on a 3D chart turns and tilts it: live while dragging, one undo step per drag,
// Option/Alt-drag on a 3D chart turns and tilts it: live while dragging, one undo step per drag,
// whole degrees as in the 3D View panel, and only in an enterable area.
TEST(drag_rotates_3d_charts) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    Document& d = area->doc;
    ChartData data;
    data.categories = {"Q1", "Q2", "Q3"};
    data.series = {"North", "South"};
    data.values = {3, 5, 4, 2, 4, 6};
    ObjectId chart = 0;
    CHECK(api::chartFromData(d, k3DColumn, 1, data, {}, chart) == 0);
    ui::Editor editor(area);
    editor.setViewport(800, 600, 1);
    const ChartSpec& c = *d.find(chart)->chart;
    Rect b = d.find(chart)->bounds.normalized();
    double cx = (b.l + b.r) / 2, cy = (b.t + b.b) / 2;
    auto send = [&](ui::InputEvent::Type type, double x, double y, uint32_t modifiers) {
        ui::InputEvent e{type};
        e.x = x;
        e.y = y;
        e.modifiers = modifiers;
        editor.handle(e);
    };
    CHECK(c.rotation == 30 && c.elevation == 20);
    bool couldUndo = d.canUndo();
    // An Option-click without a move changes nothing and leaves no undo step.
    send(ui::InputEvent::Type::MouseDown, cx, cy, ui::kAlt);
    send(ui::InputEvent::Type::MouseUp, cx, cy, ui::kAlt);
    CHECK(c.rotation == 30 && c.elevation == 20 && d.canUndo() == couldUndo);
    // A drag: live preview, half a degree per point, rounded.
    send(ui::InputEvent::Type::MouseDown, cx, cy, ui::kAlt);
    send(ui::InputEvent::Type::MouseMove, cx + 41, cy + 21, ui::kAlt);
    CHECK(c.rotation == 51 && c.elevation == 31);
    send(ui::InputEvent::Type::MouseMove, cx - 100, cy - 100, ui::kAlt);  // past 0: wraps, clamps
    CHECK(c.rotation == 340 && c.elevation == 0);
    send(ui::InputEvent::Type::MouseMove, cx - 100, cy + 300, ui::kAlt);
    CHECK(c.rotation == 340 && c.elevation == 90);
    send(ui::InputEvent::Type::MouseUp, cx - 100, cy + 300, ui::kAlt);
    CHECK(b == d.find(chart)->bounds.normalized());  // not moved
    // One undo step for the whole drag.
    CHECK(d.undo());
    CHECK(d.find(chart)->chart->rotation == 30 && d.find(chart)->chart->elevation == 20);
    // Without Option the drag moves the chart as before.
    const ChartSpec* spec = d.find(chart)->chart.get();
    send(ui::InputEvent::Type::MouseDown, cx, cy, 0);
    send(ui::InputEvent::Type::MouseMove, cx + 10, cy, 0);
    send(ui::InputEvent::Type::MouseUp, cx + 10, cy, 0);
    CHECK(spec->rotation == 30 && d.find(chart)->bounds.normalized().l == b.l + 10);
    // Not in an area that is not enterable.
    editor.setEnterable(false);
    send(ui::InputEvent::Type::MouseDown, cx + 10, cy, ui::kAlt);
    send(ui::InputEvent::Type::MouseMove, cx + 60, cy, ui::kAlt);
    send(ui::InputEvent::Type::MouseUp, cx + 60, cy, ui::kAlt);
    CHECK(d.find(chart)->chart->rotation == 30);
    api::Registry::shared().destroy(id);
}

TEST(hover_tips_name_the_series_or_the_pie_slice) {
    for (int32_t type : {kColumn, kPie}) {
        int32_t id = api::Registry::shared().create(false);
        auto area = api::Registry::shared().get(id);
        for (int item : {1, 2, 3}) area->doc.settings.display[item] = 0;  // the document at the area's origin
        ChartData data;
        data.categories = {"Apples", "Pears", "Plums"};
        data.series = {"2025", "2026"};
        data.values = {3, 5, 4, 6, 2, 7};
        ObjectId chart = 0;
        CHECK(api::chartFromData(area->doc, type, 1, data, {}, chart) == 0);
        Object* o = area->doc.find(chart);
        o->chart->tips.status = 1;  // always
        ui::Editor editor(area);
        editor.setViewport(600, 420, 1);
        frame(editor);
        // Find a point over a series part (a slice of the first pie, or a bar), then hover it.
        bool found = false;
        int32_t pt = 0, ps = 0;
        Point at{};
        for (double y = 10; y < 400 && !found; y += 2)
            for (double x = 10; x < 590 && !found; x += 2)
                if (hitTestChart(*o, {x, y}, sharedMeasurer(), pt, ps) && pt == kPartSeries && ps % 100 == 0)
                    found = true, at = {x, y};
        CHECK(found);
        ui::InputEvent move{ui::InputEvent::Type::MouseMove};
        move.x = at.x, move.y = at.y;
        editor.handle(move);
        const auto& names = type == kPie ? data.categories : data.series;
        CHECK(ps / 100 >= 1 && ps / 100 <= int32_t(names.size()));
        if (ps / 100 >= 1 && ps / 100 <= int32_t(names.size())) CHECK(editor.tip() == names[size_t(ps / 100 - 1)]);
        api::Registry::shared().destroy(id);
    }
}

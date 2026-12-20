#include "test.h"

#include "core/Api.h"
#include "core/Strings.h"
#include "ui/Editor.h"

#include <algorithm>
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

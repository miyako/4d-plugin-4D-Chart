#include "test.h"

#include "core/Api.h"
#include "core/Strings.h"
#include "ui/Editor.h"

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

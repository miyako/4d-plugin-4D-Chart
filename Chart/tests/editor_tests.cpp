#include "test.h"

#include "core/Api.h"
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

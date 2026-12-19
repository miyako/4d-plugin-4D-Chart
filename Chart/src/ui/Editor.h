// Interactive presentation for one plugin area: Dear ImGui chrome over a Skia-rendered document.
// The editor never owns document semantics; it issues operations on the chart core.
#pragma once

#include "../core/Api.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct ImGuiContext;

namespace ct::ui {

enum Modifier : uint32_t {
    kShift = 1,
    kControl = 2,
    kAlt = 4,
    kCommand = 8,  // Cmd on macOS, Ctrl on Windows (the platform's shortcut key)
};

enum class Key {
    None, Backspace, Delete, Left, Right, Up, Down, Home, End, Enter, Escape, Tab,
};

struct InputEvent {
    enum class Type { MouseDown, MouseUp, MouseMove, Wheel, Char, Key, FocusIn, FocusOut } type;
    double x = 0, y = 0;  // points, relative to the area's top-left
    int clicks = 1;
    uint32_t modifiers = 0;
    double wheelX = 0, wheelY = 0;
    uint32_t codepoint = 0;
    Key key = Key::None;
};

class Editor {
public:
    explicit Editor(std::shared_ptr<api::Area> area);
    ~Editor();
    Editor(const Editor&) = delete;
    Editor& operator=(const Editor&) = delete;

    void setViewport(double width, double height, double scale);
    void setDarkMode(bool dark);
    void setEnterable(bool enterable) { enterable_ = enterable; }

    // Returns true when the event was consumed (otherwise the host should handle it).
    bool handle(const InputEvent& e);

    // Renders document and chrome into a BGRA premultiplied buffer of device pixels.
    bool render(void* pixels, int width, int height, size_t rowBytes);

    // True while the editor needs more frames (ImGui animations, pending input).
    bool wantsFrames() const;
    bool hasFocus() const { return focused_; }

    // Menu commands chosen in the chrome are queued for the host (CT ON MENU support).
    std::vector<int32_t> takeMenuCommands();

private:
    void drawChrome();
    void menuBar();
    void toolRow();
    void inspector();
    void runCommand(int32_t command);
    void emit(int32_t event);
    Point toDocument(double x, double y) const;
    void mouseDown(const InputEvent& e);
    void mouseDrag(const InputEvent& e);
    void mouseUp(const InputEvent& e);
    bool keyDown(const InputEvent& e);
    void insertText(const std::string& utf8);
    int hitHandle(Point p) const;
    double chromeHeight() const;

    std::shared_ptr<api::Area> area_;
    ImGuiContext* imgui_ = nullptr;
    double width_ = 100, height_ = 100, scale_ = 1;
    double scrollX_ = 0, scrollY_ = 0;
    bool dark_ = false, enterable_ = true, focused_ = false;
    int framesWanted_ = 2;

    enum class Drag { None, Move, Resize, RubberBand, Create, Chrome } drag_ = Drag::None;
    Point dragStart_, dragLast_;
    int handle_ = -1;
    Rect originalBounds_;
    ObjectId dragObject_ = 0;
    std::vector<Point> polygon_;
    bool mouseInChrome_ = false;
    std::vector<int32_t> menuQueue_;
    std::string tip_;
    Point tipAt_;
};

}  // namespace ct::ui

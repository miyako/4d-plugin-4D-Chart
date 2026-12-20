// Interactive presentation for one plugin area: Dear ImGui chrome over a Skia-rendered document.
// The editor never owns document semantics; it issues operations on the chart core.
#pragma once

#include "../core/Api.h"
#include "../core/Scene.h"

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
    // The hover tip shown over a chart (Tips panel), empty when none.
    const std::string& tip() const { return tip_; }

    // Menu commands chosen in the chrome are queued for the host (CT ON MENU support).
    std::vector<int32_t> takeMenuCommands();
    // A command chosen from the area's menus or toolbar (host self-tests also use it).
    void runCommand(int32_t command);

    // Native text input (IME). While a text object is edited, the host routes key input through
    // the platform input method: composition text is shown inline (underlined) without entering the
    // document or the undo history, committed text is inserted, editing keys arrive as textKey.
    bool isEditingText() const;
    void setMarkedText(const std::string& utf8, int32_t caretInMarked);  // "" ends the composition
    bool hasMarkedText() const { return !marked_.empty(); }
    void commitText(const std::string& utf8);
    bool textKey(Key key, uint32_t modifiers);
    // Caret (at the start of the composition) in view coordinates, points: for the candidate window.
    bool caretRect(Rect& out) const;

    // Dialogs as modal panels drawn inside the area, one at a time. While a panel is open it takes
    // all input. openPanel returns false when the command has no panel or is not available.
    static bool hasPanel(int32_t command);
    bool openPanel(int32_t command);
    bool panelOpen() const { return panel_.command != 0; }
    int32_t panelCommand() const { return panel_.command; }
    // The value a number panel edits (Other Size, Other Width), and closing the panel: apply
    // confirms (as OK does), otherwise it is cancelled. Returns the CT error of applying.
    double panelNumber() const { return panel_.number; }
    void setPanelNumber(double value) { panel_.number = value; }
    int32_t closePanel(bool apply);
    // What an open panel edits: a copy, applied by OK as one undo step (Cancel discards it).
    struct PanelState {
        int32_t command = 0;
        double number = 0;         // Other Size, Other Width
        bool shown = false;        // the ImGui popup was opened
        int32_t error = 0;         // last apply error, shown in the panel
        DocumentSettings settings; // Properties (2011)
        ObjectId chartId = 0;      // the chart panels: the selected chart, and its copy
        ChartSpec chart;
        size_t axis = 0;           // Axis and Titles: the axis (0 category, 1 series, 2 values)
        std::vector<int32_t> options;  // Options (4010): elements 1-40
        int32_t alignH = 0, alignV = 0;  // Align Objects (24006), as CT ALIGN
        // Paste Field, New chart and Print Merge: the database, a table and fields.
        std::vector<api::TableInfo> tables;
        size_t table = 0, field = 0;
        std::string format;              // Format (6002)
        int32_t chartType = kColumn;     // New chart (4002)
        int32_t dataMode = 0;            // 0 one series per values field, 1 series from a field
        int32_t categoryField = 0, seriesField = 0, valuesField = 0;
        std::vector<int32_t> valuesFields;
        bool group = true;
    };
    // Work the plugin layer does for a panel after OK: reading records (New chart 4002),
    // printing (Print Merge 1010), or evaluating references (Paste Field, Format).
    struct HostRequest {
        int32_t command = 0;
        int32_t table = 0;
        int32_t chartType = 0;
        ChartSource source;
    };
    std::vector<HostRequest> takeHostRequests();
    PanelState& panel() { return panel_; }
    // Button mode: a small area on a form is drawn as a button with this title (empty: the
    // document and the editor, as usual). pressed draws it held down.
    void setButton(const std::string& title, bool pressed) { buttonTitle_ = title, buttonPressed_ = pressed; }
    // The view in the Go to Full Window dialog: its File menu offers Return to Form.
    void setFullWindow(bool fullWindow) { fullWindow_ = fullWindow; }
    // The interface language of this area (i18n::kEnglish...).
    int32_t language() const;
    // Height of the menu bar and tool rows above the document, points.
    double chromeHeight() const;
    // Rulers (display item 9): a band along the top and left of the document, in points.
    double rulerSize() const;
    // The rulers, in view points: inches in English, centimetres in the other languages.
    void buildRulers(Scene& scene) const;

private:
    void drawChrome();
    void drawPanel();
    std::string tr(const char* key) const;
    void menuBar();
    void toolRow();
    void inspector();
    void emit(int32_t event);
    Point toDocument(double x, double y) const;
    void mouseDown(const InputEvent& e);
    void mouseDrag(const InputEvent& e);
    void mouseUp(const InputEvent& e);
    bool keyDown(const InputEvent& e);
    void insertText(const std::string& utf8);
    bool caretInDocument(const Object& o, int32_t caret, double& x, double& y, double& lineHeight) const;
    // The edited text laid out as drawn (display text, styled runs), and conversions between
    // content and display indices (references show as their label or value).
    std::vector<StyledLine> textLines(const Object& o) const;
    int32_t toDisplay(const Object& o, int32_t contentIndex) const;
    int32_t toContent(const Object& o, int32_t displayIndex) const;
    double xInLine(const Object& o, const StyledLine& line, int32_t displayIndex) const;
    int32_t caretAt(const Object& o, Point p) const;  // content index nearest to a document point
    // Highlighted characters [first, last) of the edited text: one rectangle per line.
    std::vector<Rect> highlightRects(const Object& o, int32_t first, int32_t last) const;
    int hitHandle(Point p) const;

    std::shared_ptr<api::Area> area_;
    ImGuiContext* imgui_ = nullptr;
    double width_ = 100, height_ = 100, scale_ = 1;
    double scrollX_ = 0, scrollY_ = 0;
    Point pointer_{-1, -1};  // the mouse in the view, for the rulers' marks
    bool dark_ = false, enterable_ = true, focused_ = false;
    int framesWanted_ = 2;
    int toolRows_ = 1;
    bool fullWindow_ = false;
    std::string buttonTitle_;
    bool buttonPressed_ = false;  // tool and chart buttons wrap onto this many rows

    enum class Drag { None, Move, Resize, RubberBand, Create, Chrome, Text, Rotate } drag_ = Drag::None;
    // Drag::Rotate (Option/Alt-drag on a 3D chart): the view when the drag started.
    double rotateFrom_ = 0, elevateFrom_ = 0;
    int32_t textAnchor_ = 0;  // the fixed end of a selection in the edited text (content index)
    Point dragStart_, dragLast_;
    int handle_ = -1;
    Rect originalBounds_;
    ObjectId dragObject_ = 0;
    std::vector<Point> polygon_;
    bool mouseInChrome_ = false;
    std::vector<int32_t> menuQueue_;
    std::string tip_;
    Point tipAt_;
    std::string marked_;
    int32_t markedCaret_ = 0;
    PanelState panel_;
    std::vector<HostRequest> hostRequests_;
    void drawPanelBody();
};

}  // namespace ct::ui

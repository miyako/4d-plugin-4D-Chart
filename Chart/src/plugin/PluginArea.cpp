// External (plugin) area: lifecycle, input translation, redraw scheduling and presentation.
// Runs on the host's main thread inside SDK callbacks only.
#include <cstdio>
#include <cstdlib>
#include "Commands.h"
#include "Host.h"
#include "Plugin.h"

#include "core/Api.h"
#include "core/Strings.h"
#include "render/SkiaRenderer.h"
#include "ui/Editor.h"

#include <chrono>
#include <cmath>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace ct::plugin {

namespace {

// Set CT_TRACE in the environment to log area events and drawing to stderr.
bool tracing() {
    static const bool on = std::getenv("CT_TRACE") != nullptr;
    return on;
}


struct AreaView;

// Connects the platform text input (IME) to the area's editor.
struct AreaInput : host::TextInputClient {
    AreaView* view = nullptr;
    void insertText(const std::string& utf8) override;
    void setMarkedText(const std::string& utf8, int32_t caretInMarked) override;
    void key(int key, uint32_t modifiers) override;
    bool caretRect(double& x, double& y, double& width, double& height) override;
    bool editing() override;
    void focusLost() override;
};

struct AreaView {
    std::shared_ptr<api::Area> area;
    std::unique_ptr<ui::Editor> editor;
    std::vector<uint8_t> pixels;
    PA_Rect rect{};
    std::chrono::steady_clock::time_point lastClick{};
    double lastClickX = -1000, lastClickY = -1000;
    int clicks = 0;
    bool focused = false;
    bool created = false;
    bool buttonDown = false;  // a mouse-down was delivered and no mouse-up yet
    bool printing = false;    // 4D created this instance to print a form (fPrintingMode != 0)
    std::string name;         // the area's variable (or object) name: its template is "<name>_"
    int32_t key = 0;          // its area reference (gViews key); the area's id unless an alias
    bool fullWindow = false;  // the view in the Go to Full Window dialog
    bool buttonPressed = false;  // button mode: the mouse is down on the button
    bool openFullWindow = false;  // button mode: clicked; deliverEvents opens the full window
    bool alertSelfTest = false;   // CT_ALERT_SELFTEST: its commands were issued
    std::chrono::steady_clock::time_point openedAt = std::chrono::steady_clock::now();
    double mouseX = 0, mouseY = 0;
    AreaInput input;
    ~AreaView() { host::endTextInput(&input); }
};

void AreaInput::insertText(const std::string& utf8) {
    std::lock_guard<std::mutex> lock(view->area->mutex);
    view->editor->commitText(utf8);
}

void AreaInput::setMarkedText(const std::string& utf8, int32_t caretInMarked) {
    std::lock_guard<std::mutex> lock(view->area->mutex);
    view->editor->setMarkedText(utf8, caretInMarked);
}

void AreaInput::key(int key, uint32_t modifiers) {
    std::lock_guard<std::mutex> lock(view->area->mutex);
    view->editor->textKey(ui::Key(key), modifiers);
}

bool AreaInput::caretRect(double& x, double& y, double& width, double& height) {
    std::lock_guard<std::mutex> lock(view->area->mutex);
    Rect r;
    if (!view->editor->caretRect(r)) return false;
    x = r.l;
    y = r.t;
    width = std::max(1.0, r.width());
    height = std::max(1.0, r.height());
    return true;
}

bool AreaInput::editing() {
    std::lock_guard<std::mutex> lock(view->area->mutex);
    return view->editor->hasFocus() && view->editor->isEditingText();
}

void AreaInput::focusLost() {
    std::lock_guard<std::mutex> lock(view->area->mutex);
    ui::InputEvent e{ui::InputEvent::Type::FocusOut};
    view->editor->handle(e);
    view->focused = false;
}

// Starts native text input while a text object is edited in the focused area, stops it after.
void syncTextInput(AreaView& v) {
    bool want = v.input.editing();
    bool active = host::textInputActive(&v.input);
    if (want && !active) {
        host::AreaFrame frame{double(v.rect.fLeft), double(v.rect.fTop), double(v.rect.fRight - v.rect.fLeft),
                              double(v.rect.fBottom - v.rect.fTop)};
        host::beginTextInput(&v.input, frame);
    } else if (!want && active) {
        host::endTextInput(&v.input);
    }
}

std::mutex gViewsMutex;
int32_t gFullWindowSource = 0;  // set while the full window dialog opens: the area it shows
PA_Dial4D gFullWindowDialog = nullptr;  // the open Go to Full Window dialog
int32_t gFullWindowArea = 0;            // the area it shows
int32_t gFullWindowProcess = 0;         // the 4D process that runs it, the only one that may close it
std::map<int32_t, std::unique_ptr<AreaView>> gViews;

PA_Event* rawEvent(PA_PluginParameters params) {
    return reinterpret_cast<PA_Event**>(params->fParameters)[0];
}

uint32_t modifiersOf(const PA_Event* ev) {
    uint32_t m = 0;
    short f = ev ? ev->fModifiers : 0;
    if (f & 0x0200) m |= ui::kShift;
    if (f & 0x0100) m |= ui::kCommand;
    if (f & 0x0800) m |= ui::kAlt;
    if (f & 0x1000) m |= ui::kControl;
    return m;
}

AreaView* viewFor(PA_PluginParameters params) {
    int32_t id = int32_t(reinterpret_cast<intptr_t>(PA_GetAreaReference(params)));
    std::lock_guard<std::mutex> lock(gViewsMutex);
    auto it = gViews.find(id);
    return it == gViews.end() ? nullptr : it->second.get();
}

enum class AlertAnswer { Primary, Secondary, Cancel, Unavailable };

// CT_ALERT_SELFTEST answers, in order: the name of the alert's button the user chose, or
// "click" to wait for a real click (System Events can click it).
std::deque<std::string> gAlertAnswers;

// The component's chart_alert dialog: a message, the default button on the right, Cancel, and
// an optional third button on the left (Don't Save). Modal, in cooperative processes only.
AlertAnswer showAlert(const std::string& message, const std::string& primary, const std::string& cancel,
                      const std::string& secondary) {
    if (!inCooperativeProcess()) return AlertAnswer::Unavailable;
    std::u16string form = u"chart_alert", caption = u"4D Chart";
    PA_Dial4D dialog = PA_NewDialog();
    dialog = PA_OpenDialog(dialog, reinterpret_cast<PA_Unichar*>(form.data()), reinterpret_cast<PA_Unichar*>(caption.data()), 0);
    if (tracing()) std::fprintf(stderr, "CT alert open dialog=%p err=%d\n", static_cast<void*>(dialog), int(PA_GetLastError()));
    if (!dialog) return AlertAnswer::Unavailable;
    auto title = [&](std::u16string object, const std::string& text) {
        std::u16string t = utf16(text);
        PA_Dial4DSetObjectTitle(dialog, reinterpret_cast<PA_Unichar*>(object.data()), reinterpret_cast<PA_Unichar*>(t.data()));
    };
    title(u"message", message);
    title(u"save", primary);
    title(u"cancel", cancel);
    std::u16string third = u"dontSave";
    if (secondary.empty())
        PA_Dial4DShowHideObject(dialog, reinterpret_cast<PA_Unichar*>(third.data()), 0);
    else
        title(third, secondary);
    std::string answer;
    if (std::getenv("CT_ALERT_SELFTEST") && !gAlertAnswers.empty() && gAlertAnswers.front() == "click") {
        gAlertAnswers.pop_front();  // "click": wait for a real click, as without the variable
    } else if (std::getenv("CT_ALERT_SELFTEST")) {
        // Unattended: the dialog opened with its titles; close it with the next answer. (Events
        // posted from here reach the dialog only after the current execution cycle.)
        answer = gAlertAnswers.empty() ? std::string("cancel") : gAlertAnswers.front();
        if (!gAlertAnswers.empty()) gAlertAnswers.pop_front();
        PA_CloseDialog(dialog);
    }
    if (answer.empty()) {
        // Each button has a variable (chartAlert<Name>) that 4D sets to 1 when it is clicked.
        std::u16string save = u"chartAlertSave", dontSave = u"chartAlertDontSave";
        PA_Dial4DSetLong(dialog, reinterpret_cast<PA_Unichar*>(save.data()), 0);
        PA_Dial4DSetLong(dialog, reinterpret_cast<PA_Unichar*>(dontSave.data()), 0);
        PA_Unichar variable[256] = {0};
        while (PA_ModalDialog(dialog, variable) == 0) {
        }
        PA_long32 n = 0;
        while (n < 255 && variable[n]) ++n;
        std::string last = utf8(variable, n);
        PA_long32 saved = PA_Dial4DGetLong(dialog, reinterpret_cast<PA_Unichar*>(save.data()));
        PA_long32 notSaved = PA_Dial4DGetLong(dialog, reinterpret_cast<PA_Unichar*>(dontSave.data()));
        PA_CloseDialog(dialog);
        if (tracing()) std::fprintf(stderr, "CT alert closed by '%s' save=%d dontSave=%d\n", last.c_str(), int(saved), int(notSaved));
        answer = saved == 1 ? "save" : notSaved == 1 ? "dontSave" : "cancel";
    }
    if (tracing()) std::fprintf(stderr, "CT alert answer '%s'\n", answer.c_str());
    return answer == "save" ? AlertAnswer::Primary : answer == "dontSave" ? AlertAnswer::Secondary : AlertAnswer::Cancel;
}

// The alert a command the user chose needs (CT SET PROPERTIES changeAlert, saveAlert): false
// when the user cancels. Save in the save alert saves first (Save as without a document path).
bool confirmCommand(AreaView& v, int32_t command) {
    api::Alert alert;
    std::string type, name;
    int32_t lang;
    {
        std::lock_guard<std::mutex> lock(v.area->mutex);
        alert = api::alertFor(*v.area, command);
        if (alert == api::Alert::ChangeType) type = api::menuStatus(*v.area, command).name;
        lang = i18n::languageFor(v.area->doc);
        name = v.area->path;
    }
    if (alert == api::Alert::None) return true;
    auto tr = [&](const char* key) { return i18n::tr(key, lang); };
    if (alert == api::Alert::ChangeType) {
        AlertAnswer a = showAlert(i18n::tr("alert.changeType", lang, "type", type), tr("alert.continue"),
                                  tr("alert.cancel"), "");
        return a == AlertAnswer::Primary || a == AlertAnswer::Unavailable;
    }
    // The document's file name, else the area's name.
    size_t sep = name.find_last_of(":/\\");
    if (sep != std::string::npos) name = name.substr(sep + 1);
    if (name.empty()) name = v.name.empty() ? std::string("4D Chart") : v.name;
    AlertAnswer a = showAlert(i18n::tr("alert.save", lang, "name", name), tr("cmd.1003"), tr("alert.cancel"),
                              tr("alert.dontSave"));
    if (a == AlertAnswer::Cancel) return false;
    if (a == AlertAnswer::Primary) {
        int32_t err = fileCommand(v.key, api::kCommandSave);
        if (err && err != kErrCanceled) reportError(err);
        return err == kOK;
    }
    return true;  // Don't Save, or no dialog (as with saveAlert 0)
}

void deliverEvents(AreaView& v) {
    std::vector<int32_t> events, menus;
    std::vector<ui::Editor::HostRequest> requests;
    std::string menuMethod;
    {
        std::lock_guard<std::mutex> lock(v.area->mutex);
        events.swap(v.area->pending);
        menus = v.editor->takeMenuCommands();
        requests = v.editor->takeHostRequests();
        menuMethod = v.area->menuMethod;
    }
    std::string method = eventMethod();
    if (tracing() && !events.empty())
        std::fprintf(stderr, "CT deliver %zu events to '%s'\n", events.size(), method.c_str());
    for (int32_t e : events) callMethod(method, {v.area->id, e, -1, 0});
    // Panels closed with OK that need 4D: records, printing, reference values.
    for (const auto& r : requests) {
        if (r.command == 4002) reportError(newChartFromSelection(v.key, r.chartType, r.source));
        else if (r.command == 1010) reportError(printMergeTable(v.key, r.table));
        else refreshReferences(v.key);
    }
    if (v.openFullWindow) {
        v.openFullWindow = false;
        reportError(goToFullWindow(v.key));
        v.buttonPressed = false;
    }
    for (int32_t c : menus) {
        if (!callMethod(menuMethod, {v.area->id, c})) {
            if (!confirmCommand(v, c)) continue;
            if (c == api::kCommandPrint) {
                reportError(printArea(v.area->id, true, true));
                continue;
            }
            if (c == api::kCommandPageSetup) {
                reportError(pageSetupArea(v.area->id));
                continue;
            }
            if (c == api::kCommandFullWindow) {
                reportError(goToFullWindow(v.key));
                continue;
            }
            if (api::isFileCommand(c)) {
                reportError(fileCommand(v.key, c));
                continue;
            }
            if (c == api::kCommandSaveTemplate) {
                reportError(saveTemplate(v.area->id, v.name));
                continue;
            }
            if (ui::Editor::hasPanel(c)) {
                std::lock_guard<std::mutex> lock(v.area->mutex);
                if (!v.editor->openPanel(c)) reportError(kErrItemDisabled);
                continue;
            }
            int32_t err;
            {
                std::lock_guard<std::mutex> lock(v.area->mutex);
                err = api::doCommand(*v.area, c);
            }
            if (!err && (c == api::kCommandShowValues || c == 6003)) refreshReferences(v.area->id);
        }
    }
}

bool send(AreaView& v, const ui::InputEvent& e) {
    std::lock_guard<std::mutex> lock(v.area->mutex);
    v.editor->setEnterable(v.area->doc.settings.enterable != 0);
    return v.editor->handle(e);
}

void drawPlaceholder(PA_PluginParameters params, void* context, const PA_Rect& r, double portHeight) {
    // Form editor (design mode): render a representative sample chart.
    Document doc;
    ChartData d;
    d.categories = {"A", "B", "C"};
    d.series = {"1", "2"};
    d.values = {3, 5, 4, 2, 4, 6};
    ObjectId id;
    api::chartFromData(doc, kColumn, 1, d, {}, id);
    double w = std::max(1, r.fRight - r.fLeft), h = std::max(1, r.fBottom - r.fTop);
    doc.objects[0].bounds = {0, 0, w, h};
    doc.objects[0].line = {kPatternSolid, makeColor(0x99, 0x99, 0x99), 1};
    Scene scene;
    buildDocumentScene(doc, scene, sharedMeasurer());
    host::DrawTarget target{context, portHeight, double(r.fLeft), double(r.fTop), w, h};
    double scale = host::backingScale(target);
    int pw = int(std::ceil(w * scale)), ph = int(std::ceil(h * scale));
    std::vector<uint8_t> pixels(size_t(pw) * size_t(ph) * 4);
    if (renderToPixels(scene, {0, 0, w, h}, scale, pixels.data(), pw, ph, size_t(pw) * 4))
        host::present(target, pixels.data(), pw, ph, size_t(pw) * 4);
    (void)params;
}

// Button mode (CT SET ENTERABLE's third parameter 0, the default): an area on a form smaller than
// 300 x 150 is shown as a button titled with the area's name, which opens the full window.
// Called with the area locked or from the main thread (rect and settings are read).
bool buttonMode(const AreaView& v) {
    if (v.fullWindow || v.printing || v.area->doc.settings.buttonMode != 0) return false;
    int w = v.rect.fRight - v.rect.fLeft, h = v.rect.fBottom - v.rect.fTop;
    return w > 0 && h > 0 && (w < 300 || h < 150);
}

void update(PA_PluginParameters params, AreaView& v) {
    PA_Event* ev = rawEvent(params);
    void* context = reinterpret_cast<void*>(ev->fMessage);
    if (!context) {
        PA_PluginProperties props;
        PA_GetPluginProperties(params, &props);
#if defined(_WIN32)
        context = props.fWinHDC;
#else
        context = props.fMacPort;
#endif
    }
    if (!context) return;
    PA_Rect r = PA_GetAreaRect(params);
    PA_Rect port = PA_GetAreaPortBounds(params);
    v.rect = r;
    double w = std::max(1, r.fRight - r.fLeft), h = std::max(1, r.fBottom - r.fTop);
    host::DrawTarget target{context, double(port.fBottom - port.fTop), double(r.fLeft), double(r.fTop), w, h};
    double scale = host::backingScale(target);
    int pw = int(std::ceil(w * scale)), ph = int(std::ceil(h * scale));
    size_t rowBytes = size_t(pw) * 4;
    v.pixels.resize(rowBytes * size_t(ph));
    {
        std::lock_guard<std::mutex> lock(v.area->mutex);
        v.area->viewWidth = w;
        v.area->viewHeight = h;
        v.editor->setViewport(w, h, scale);
        v.editor->setDarkMode(host::isDarkMode());
        v.editor->setEnterable(v.area->doc.settings.enterable != 0);
        v.editor->setButton(buttonMode(v) ? v.name : std::string(), v.buttonPressed);
        v.editor->render(v.pixels.data(), pw, ph, rowBytes);
    }
    host::present(target, v.pixels.data(), pw, ph, rowBytes);
}

// Draws the document (without the editor toolbar) into the print context 4D passes with
// eAE_PrintBand. The printed form gets a fresh area instance: its document is what the form
// method put there (for instance in On Printing Detail).
void printBand(PA_PluginParameters params, AreaView& v) {
    void* context = reinterpret_cast<void*>(rawEvent(params)->fMessage);
    if (!context) return;
    PA_Rect r = PA_GetAreaRect(params);
    PA_Rect port = PA_GetAreaPortBounds(params);
    double w = std::max(1, r.fRight - r.fLeft), h = std::max(1, r.fBottom - r.fTop);
    host::DrawTarget target{context, double(port.fBottom - port.fTop), double(r.fLeft), double(r.fTop), w, h, true};
    // Raster at no less than 300 dpi whatever the context reports (a PDF context reports 1).
    double scale = std::min(8.0, std::max(host::backingScale(target), 300.0 / 72.0));
    int pw = int(std::ceil(w * scale)), ph = int(std::ceil(h * scale));
    std::vector<uint8_t> pixels(size_t(pw) * size_t(ph) * 4, 0);
    Scene scene;
    {
        std::lock_guard<std::mutex> lock(v.area->mutex);
        buildDocumentScene(v.area->doc, scene, sharedMeasurer());
    }
    if (tracing()) std::fprintf(stderr, "CT printBand %dx%d scale=%.2f ops=%zu\n", pw, ph, scale, scene.ops.size());
    if (renderToPixels(scene, {0, 0, w, h}, scale, pixels.data(), pw, ph, size_t(pw) * 4))
        host::present(target, pixels.data(), pw, ph, size_t(pw) * 4);
}

ui::Key keyOf(PA_KeyCode code, PA_Unichar ch) {
    switch (code) {
        case KEY_BACKSPACE: return ui::Key::Backspace;
        case KEY_DELETE: return ui::Key::Delete;
        case KEY_LEFT: return ui::Key::Left;
        case KEY_RIGHT: return ui::Key::Right;
        case KEY_UP: return ui::Key::Up;
        case KEY_DOWN: return ui::Key::Down;
        case KEY_HOME: return ui::Key::Home;
        case KEY_END: return ui::Key::End;
        case KEY_ENTER:
        case KEY_RETURN: return ui::Key::Enter;
        case KEY_ESCAPE: return ui::Key::Escape;
        case KEY_TAB: return ui::Key::Tab;
        default: break;
    }
    if (ch == 8) return ui::Key::Backspace;
    if (ch == 127) return ui::Key::Delete;
    if (ch == 13 || ch == 3) return ui::Key::Enter;
    if (ch == 27) return ui::Key::Escape;
    return ui::Key::None;
}

}  // namespace

void areaEvent(PA_PluginParameters params) {
    PA_AreaEvent event = PA_GetAreaEvent(params);
    if (tracing() && event != eAE_Idle && event != eAE_Cursor) {
        short h = 0, vv = 0;
        PA_GetClick(params, &h, &vv);
        PA_Rect r = PA_GetAreaRect(params);
        std::fprintf(stderr, "CT event=%d click=%d,%d rect=%d,%d,%d,%d\n", int(event), h, vv, r.fLeft, r.fTop, r.fRight, r.fBottom);
    }
    switch (event) {
        case eAE_InitArea:
        case eAE_InitAdvancedProperties: {
            // Form areas are initialized with eAE_InitAdvancedProperties; older hosts send
            // eAE_InitArea. 4D copies the reference into the area's form variable.
            if (viewFor(params)) return;
            // The area of the Go to Full Window dialog shows the document of the area that opened it.
            int32_t source = gFullWindowSource;
            gFullWindowSource = 0;
            int32_t id = source ? api::Registry::shared().alias(source) : 0;
            if (!id) id = api::Registry::shared().create(false), source = 0;
            loadStructure();  // for the Database menu, New chart and Print Merge
            auto view = std::make_unique<AreaView>();
            view->area = api::Registry::shared().get(id);
            view->key = id;
            view->fullWindow = source != 0;
            view->editor = std::make_unique<ui::Editor>(view->area);
            view->editor->setFullWindow(view->fullWindow);
            view->input.view = view.get();
            // The init event carries the area properties; read them directly, because
            // PA_GetPluginProperties also marks the event handled (fModifiers), which stops 4D
            // from delivering mouse events to the area.
            if (auto* props = reinterpret_cast<PA_PluginProperties*>(rawEvent(params)->fMessage))
                view->printing = props->fPrintingMode != 0;
            PA_SetAreaReference(params, reinterpret_cast<void*>(intptr_t(id)));
            // The variable name, as in the original ("an area named Document"); the object name
            // when the area has no variable of its own.
            for (PA_Unistring* n : {PA_GetAreaName(params), PA_GetAreaObjectName(params)}) {
                if (n && PA_GetUnistringLength(n) > 0) {
                    view->name = utf8(PA_GetUnistring(n), PA_GetUnistringLength(n));
                    break;
                }
            }
            std::string name = view->name;
            bool fullWindow = view->fullWindow;
            {
                std::lock_guard<std::mutex> lock(gViewsMutex);
                gViews[id] = std::move(view);
            }
            if (!fullWindow && loadTemplate(id, name) && tracing()) std::fprintf(stderr, "CT template '%s_' loaded\n", name.c_str());
            return;
        }
        case eAE_DesignUpdate: {
            PA_PluginProperties props;
            PA_GetPluginProperties(params, &props);
#if defined(_WIN32)
            void* context = props.fWinHDC;
#else
            void* context = props.fMacPort;
#endif
            PA_Rect r = PA_GetAreaRect(params);
            PA_Rect port = PA_GetAreaPortBounds(params);
            if (context) drawPlaceholder(params, context, r, double(port.fBottom - port.fTop));
            return;
        }
        case eAE_IsFocusable:
            PA_SetAreaFocusable(params, 1);
            return;
        default: break;
    }

    AreaView* v = viewFor(params);
    if (!v) {
        PA_DontTakeEvent(params);
        return;
    }
    PA_Event* ev = rawEvent(params);
    PA_Rect r = PA_GetAreaRect(params);
    auto local = [&](double& x, double& y) {
        short h = 0, vv = 0;
        PA_GetClick(params, &h, &vv);
        x = h - r.fLeft;
        y = vv - r.fTop;
    };
    bool redraw = false;
    if (v->printing) {
        switch (event) {
            case eAE_TestPrintSize:
                return;  // fixed frame: keep the size 4D proposes
            case eAE_GetPrintSize:
                ev->fMessage = r.fBottom - r.fTop;  // the height to print
                return;
            case eAE_PrintBand:
            case eAE_Update:
                printBand(params, *v);
                return;
            case eAE_Deinit:
                break;
            default:
                PA_DontTakeEvent(params);
                return;
        }
    }
    switch (event) {
        case eAE_Deinit: {
            int32_t id = v->key;  // an alias only drops its own reference
            {
                std::lock_guard<std::mutex> lock(gViewsMutex);
                gViews.erase(id);
            }
            api::Registry::shared().destroy(id);
            PA_SetAreaReference(params, nullptr);
            return;
        }
        case eAE_Update:
            update(params, *v);
            if (!v->created) {
                v->created = true;
                std::lock_guard<std::mutex> lock(v->area->mutex);
                if (v->area->doc.settings.eventFilter == -1 || (v->area->doc.settings.eventFilter & 1))
                    v->area->pending.push_back(1);
            }
            break;
        case eAE_Scroll:
        case eAE_ShowHide:
        case eAE_PageChange:
            redraw = true;
            break;
        case eAE_MouseDown: {
            ui::InputEvent e{ui::InputEvent::Type::MouseDown};
            local(e.x, e.y);
            if (buttonMode(*v)) {
                // 4D does not always follow with a mouse up (a posted click has none): the button
                // acts on the press, drawn held down until the full window closes.
                v->buttonPressed = true;
                v->openFullWindow = true;
                PA_RedrawArea(params, 1, nullptr);  // drawn pressed before the window opens
                break;
            }
            auto now = std::chrono::steady_clock::now();
            bool near = std::fabs(e.x - v->lastClickX) < 4 && std::fabs(e.y - v->lastClickY) < 4;
            v->clicks = (near && now - v->lastClick < std::chrono::milliseconds(450)) ? v->clicks + 1 : 1;
            v->lastClick = now;
            v->lastClickX = e.x;
            v->lastClickY = e.y;
            e.clicks = v->clicks;
            e.modifiers = modifiersOf(ev);
            v->buttonDown = true;
            v->mouseX = e.x;
            v->mouseY = e.y;
            send(*v, e);
            redraw = true;
            break;
        }
        case eAE_MouseUp: {
            ui::InputEvent e{ui::InputEvent::Type::MouseUp};
            local(e.x, e.y);
            if (buttonMode(*v)) break;
            v->buttonDown = false;
            e.modifiers = modifiersOf(ev);
            send(*v, e);
            redraw = true;
            break;
        }
        case eAE_Cursor: {
            ui::InputEvent e{ui::InputEvent::Type::MouseMove};
            local(e.x, e.y);
            v->mouseX = e.x;
            v->mouseY = e.y;
            e.modifiers = modifiersOf(ev);
            send(*v, e);
            redraw = true;
            break;
        }
        case eAE_MouseWheel: {
            ui::InputEvent e{ui::InputEvent::Type::Wheel};
            local(e.x, e.y);
            e.wheelY = PA_GetMouseWheelIncrement(params);
            send(*v, e);
            redraw = true;
            break;
        }
        case eAE_KeyDown:
        case eAE_AutoKey: {
            PA_Unichar ch = 0;
            PA_KeyCode code = KEY_OTHER;
            char alt = 0, ctrl = 0, shift = 0;
            PA_GetKey(params, &ch, &code, &alt, &ctrl, &shift);
            uint32_t mods = modifiersOf(ev) | (shift ? ui::kShift : 0u) | (alt ? ui::kAlt : 0u) | (ctrl ? ui::kCommand : 0u);
            ui::Key key = keyOf(code, ch);
            bool consumed;
            if (key != ui::Key::None) {
                ui::InputEvent e{ui::InputEvent::Type::Key};
                e.key = key;
                e.modifiers = mods;
                consumed = send(*v, e);
            } else if (ch >= 0x20 && !(mods & ui::kCommand)) {
                ui::InputEvent e{ui::InputEvent::Type::Char};
                e.codepoint = ch;
                e.modifiers = mods;
                consumed = send(*v, e);
            } else {
                consumed = false;
            }
            if (!consumed) {
                if (key == ui::Key::Tab) {
                    if (mods & ui::kShift) PA_GotoPreviousField(params);
                    else PA_GotoNextField(params);
                } else {
                    PA_DontTakeEvent(params);
                }
            }
            redraw = true;
            break;
        }
        case eAE_Select: {
            ui::InputEvent e{ui::InputEvent::Type::FocusIn};
            send(*v, e);
            v->focused = true;
            redraw = true;
            break;
        }
        case eAE_Deselect: {
            // Our input view becoming first responder makes 4D deselect the area: keep editing.
            if (host::textInputOwnsFocus(&v->input)) break;
            ui::InputEvent e{ui::InputEvent::Type::FocusOut};
            send(*v, e);
            v->focused = false;
            redraw = true;
            break;
        }
        case eAE_UndoCommand:
        case eAE_RedoCommand:
        case eAE_CutCommand:
        case eAE_CopyCommand:
        case eAE_PasteCommand:
        case eAE_ClearCommand:
        case eAE_SelectAllCommand: {
            std::lock_guard<std::mutex> lock(v->area->mutex);
            if (event == eAE_RedoCommand) {
                v->area->doc.redo();
            } else {
                int32_t command = event == eAE_UndoCommand ? 2001 : event == eAE_CutCommand ? 2003
                                : event == eAE_CopyCommand ? 2004 : event == eAE_PasteCommand ? 2005
                                : event == eAE_ClearCommand ? 2006 : 2009;
                api::doCommand(*v->area, command);
            }
            redraw = true;
            break;
        }
        case eAE_UpdateEditCommands: {
            std::lock_guard<std::mutex> lock(v->area->mutex);
            api::Area& a = *v->area;
            PA_UpdateEditMenu(api::menuStatus(a, 2001).available, a.doc.canRedo(), api::menuStatus(a, 2003).available,
                              api::menuStatus(a, 2004).available, api::menuStatus(a, 2005).available,
                              api::menuStatus(a, 2006).available, api::menuStatus(a, 2009).available);
            break;
        }
        case eAE_LoadRecord:
            refreshReferences(v->area->id);
            redraw = true;
            break;
        case eAE_Idle:
        case eAE_EndExecutionCycle:
            // CT_ALERT_SELFTEST="<command>:<answer>,...": once the area has a selection, its
            // commands are chosen as from the menu; each alert is answered save (the default
            // button), dontSave or cancel. A real 4D test checks the result unattended.
            if (const char* env = std::getenv("CT_ALERT_SELFTEST"); env && !v->fullWindow && !v->alertSelfTest) {
                std::lock_guard<std::mutex> lock(v->area->mutex);
                if (!v->area->doc.selection().empty()) {
                    v->alertSelfTest = true;
                    std::string list = env;
                    for (size_t start = 0; start < list.size();) {
                        size_t comma = list.find(',', start);
                        std::string item = list.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
                        start = comma == std::string::npos ? list.size() : comma + 1;
                        size_t colon = item.find(':');
                        if (colon == std::string::npos) continue;
                        gAlertAnswers.push_back(item.substr(colon + 1));
                        v->editor->runCommand(std::atoi(item.c_str()));
                    }
                    if (tracing()) std::fprintf(stderr, "CT alert selftest: issued '%s'\n", env);
                }
            }
            // CT_FULLWINDOW_SELFTEST: the full window edits the shared document (a rectangle) and
            // closes itself, so a real 4D test can check the round trip unattended.
            if (v->fullWindow && std::getenv("CT_FULLWINDOW_SELFTEST") &&
                std::chrono::steady_clock::now() - v->openedAt > std::chrono::milliseconds(1500)) {
                {
                    std::lock_guard<std::mutex> lock(v->area->mutex);
                    ObjectId id = 0;
                    api::drawRectangle(v->area->doc, Rect{40, 40, 140, 100}, 0, id);
                }
                v->openedAt = std::chrono::steady_clock::now() + std::chrono::hours(1);  // once
                if (tracing()) std::fprintf(stderr, "CT full window selftest: drew, closing\n");
                goToFullWindow(v->key);
            }
            break;
        default:
            PA_DontTakeEvent(params);
            return;
    }
    // 4D may not send eAE_MouseUp (for instance after a posted click): end the press once
    // the system reports the button released, so drags and ImGui state do not stick.
    if (v->buttonDown && event != eAE_MouseDown && !host::isMouseButtonDown()) {
        v->buttonDown = false;
        ui::InputEvent up{ui::InputEvent::Type::MouseUp};
        up.x = v->mouseX;
        up.y = v->mouseY;
        send(*v, up);
        redraw = true;
    }
    if (event != eAE_Update) syncTextInput(*v);
    // Deliver queued CT ON EVENT / CT ON MENU callbacks outside of drawing.
    if (event != eAE_Update) deliverEvents(*v);
    {
        std::lock_guard<std::mutex> lock(v->area->mutex);
        if (v->area->doc.revision() != v->area->shownRevision || v->editor->wantsFrames()) redraw = true;
    }
    if (redraw && event != eAE_Update) PA_RequestRedraw(params);
}

int32_t goToFullWindow(int32_t areaRef) {
    if (!inCooperativeProcess()) return kErrItemDisabled;
    if (gFullWindowProcess && gFullWindowProcess != currentProcess()) return kErrItemDisabled;
    std::string title;
    {
        std::lock_guard<std::mutex> lock(gViewsMutex);
        auto it = gViews.find(areaRef);
        if (it == gViews.end() || it->second->printing) return kErrItemDisabled;  // offscreen, or not shown
        if (it->second->fullWindow) {
            // Return to Form: close the dialog (as validated).
            if (gFullWindowDialog) PA_Dial4DCancelValidate(gFullWindowDialog, 0);
            return kOK;
        }
        title = it->second->name.empty() ? std::string("4D Chart") : it->second->name;
    }
    if (gFullWindowDialog) {
        // One full window at a time; 1012 on the area it shows returns to the form.
        if (areaRef != gFullWindowArea) return kErrItemDisabled;
        PA_Dial4DCancelValidate(gFullWindowDialog, 0);
        return kOK;
    }
    std::u16string form = u"chart_window", caption = utf16(title);
    gFullWindowSource = areaRef;
    gFullWindowProcess = currentProcess();
    PA_Dial4D dialog = PA_NewDialog();
    dialog = PA_OpenDialog(dialog, reinterpret_cast<PA_Unichar*>(form.data()), reinterpret_cast<PA_Unichar*>(caption.data()), 1);
    gFullWindowSource = 0;
    if (tracing()) std::fprintf(stderr, "CT full window open dialog=%p err=%d\n", static_cast<void*>(dialog), int(PA_GetLastError()));
    if (!dialog) {
        gFullWindowProcess = 0;
        return kErrItemDisabled;
    }
    gFullWindowDialog = dialog;
    gFullWindowArea = areaRef;
    PA_Unichar variable[256] = {0};
    while (PA_ModalDialog(dialog, variable) == 0) {
    }
    PA_CloseDialog(dialog);
    gFullWindowDialog = nullptr;
    gFullWindowArea = 0;
    gFullWindowProcess = 0;
    return kOK;
}

std::string areaName(int32_t areaRef) {
    std::lock_guard<std::mutex> lock(gViewsMutex);
    auto it = gViews.find(areaRef);
    return it == gViews.end() ? std::string() : it->second->name;
}

int32_t openAreaPanel(int32_t areaRef, int32_t command) {
    std::lock_guard<std::mutex> lock(gViewsMutex);
    auto it = gViews.find(areaRef);
    if (it == gViews.end() || it->second->printing) return kErrItemDisabled;
    AreaView& v = *it->second;
    bool opened;
    {
        std::lock_guard<std::mutex> areaLock(v.area->mutex);
        opened = v.editor->openPanel(command);
    }
    return opened ? kOK : kErrItemDisabled;
}

void processClosed(int32_t process) { api::clearProcess(process); }

void pluginDeinit() {
    {
        std::lock_guard<std::mutex> lock(gViewsMutex);
        gViews.clear();
    }
    api::Registry::shared().clear();
}

}  // namespace ct::plugin

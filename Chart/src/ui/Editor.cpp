#include "Editor.h"

#include "ImGuiSkia.h"

#include "../core/Color.h"
#include "../core/Format.h"
#include "../render/SkiaRenderer.h"

#include "imgui.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPathEffect.h"
#include "include/effects/SkDashPathEffect.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace ct::ui {

namespace {

constexpr double kHandle = 3.5;
constexpr int32_t kEvActivated = 4, kEvDeactivated = 8, kEvCreated = 16, kEvDeleted = 32, kEvCommandClick = 64,
                  kEvMoved = 128, kEvResized = 256, kEvSelection = 1024, kEvDoubleClick = 2048;

bool display(const Document& d, int32_t item) {
    auto it = d.settings.display.find(item);
    return it != d.settings.display.end() && it->second != 0;
}

std::array<Point, 8> handles(const Rect& r) {
    double mx = (r.l + r.r) / 2, my = (r.t + r.b) / 2;
    return {Point{r.l, r.t}, {mx, r.t}, {r.r, r.t}, {r.r, my}, {r.r, r.b}, {mx, r.b}, {r.l, r.b}, {r.l, my}};
}

ObjectId topObjectAt(Document& doc, Point p) {
    for (size_t i = doc.objects.size(); i-- > 0;) {
        const Object& o = doc.objects[i];
        Rect b = o.bounds.normalized().inset(-3, -3);
        if (b.contains(p)) return o.id;
    }
    return 0;
}

size_t byteOffset(const std::string& s, int32_t chars) {
    size_t i = 0;
    for (int32_t k = 0; k < chars && i < s.size(); ++k) {
        unsigned char c = (unsigned char)s[i];
        i += c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
    }
    return std::min(i, s.size());
}

std::string encodeUtf8(uint32_t cp) {
    std::string out;
    if (cp < 0x80) out += char(cp);
    else if (cp < 0x800) { out += char(0xC0 | (cp >> 6)); out += char(0x80 | (cp & 0x3F)); }
    else if (cp < 0x10000) { out += char(0xE0 | (cp >> 12)); out += char(0x80 | ((cp >> 6) & 0x3F)); out += char(0x80 | (cp & 0x3F)); }
    else { out += char(0xF0 | (cp >> 18)); out += char(0x80 | ((cp >> 12) & 0x3F)); out += char(0x80 | ((cp >> 6) & 0x3F)); out += char(0x80 | (cp & 0x3F)); }
    return out;
}

ImVec4 swatch(Color c) { return ImVec4(red(c) / 255.f, green(c) / 255.f, blue(c) / 255.f, 1.f); }

}  // namespace

Editor::Editor(std::shared_ptr<api::Area> area) : area_(std::move(area)) {
    ImGuiContext* previous = ImGui::GetCurrentContext();
    imgui_ = ImGui::CreateContext();
    ImGui::SetCurrentContext(imgui_);
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.BackendRendererName = "4d-chart-skia";
    io.ConfigWindowsMoveFromTitleBarOnly = true;
#if defined(__APPLE__)
    io.ConfigMacOSXBehaviors = true;
#endif
    loadPlatformFont(13.0f);
    ImGui::StyleColorsLight();
    ImGui::SetCurrentContext(previous);
}

Editor::~Editor() {
    ImGuiContext* previous = ImGui::GetCurrentContext();
    ImGui::DestroyContext(imgui_);
    if (previous != imgui_) ImGui::SetCurrentContext(previous);
}

void Editor::setViewport(double width, double height, double scale) {
    if (width != width_ || height != height_ || scale != scale_) framesWanted_ = std::max(framesWanted_, 2);
    width_ = std::max(1.0, width);
    height_ = std::max(1.0, height);
    scale_ = scale > 0 ? scale : 1;
}

void Editor::setDarkMode(bool dark) {
    if (dark == dark_) return;
    dark_ = dark;
    framesWanted_ = std::max(framesWanted_, 2);
}

double Editor::chromeHeight() const {
    const Document& d = area_->doc;
    double h = 0;
    if (display(d, 1)) h += 24;
    if (display(d, 2) || display(d, 3)) h += 30;
    return enterable_ ? h : 0;
}

Point Editor::toDocument(double x, double y) const {
    return {x + scrollX_, y - chromeHeight() + scrollY_};
}

std::vector<int32_t> Editor::takeMenuCommands() {
    std::vector<int32_t> out;
    out.swap(menuQueue_);
    return out;
}

bool Editor::wantsFrames() const { return framesWanted_ > 0; }

void Editor::emit(int32_t event) {
    Document& d = area_->doc;
    area_->lastEvent = event;
    if (d.settings.eventFilter == -1 || (d.settings.eventFilter & event)) area_->pending.push_back(event);
}

void Editor::runCommand(int32_t command) {
    // The host calls the CT ON MENU method, or carries out the commands that need system
    // dialogs or printing (Page Setup, Print) itself.
    if (!area_->menuMethod.empty() || command == api::kCommandPageSetup || command == api::kCommandPrint) {
        menuQueue_.push_back(command);
        return;
    }
    size_t before = area_->doc.objects.size();
    if (api::doCommand(*area_, command) == kOK) {
        size_t after = area_->doc.objects.size();
        if (after > before) emit(kEvCreated);
        if (after < before) emit(kEvDeleted);
        if (command >= 24001 && command <= 24006) emit(kEvMoved);
    }
}

// ---------------------------------------------------------------------------------------------
// Input

bool Editor::handle(const InputEvent& e) {
    ImGuiContext* previous = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(imgui_);
    ImGuiIO& io = ImGui::GetIO();
    bool consumed = true;
    framesWanted_ = std::max(framesWanted_, 3);
    io.AddKeyEvent(ImGuiMod_Shift, (e.modifiers & kShift) != 0);
    io.AddKeyEvent(ImGuiMod_Ctrl, (e.modifiers & kControl) != 0);
    io.AddKeyEvent(ImGuiMod_Alt, (e.modifiers & kAlt) != 0);
    io.AddKeyEvent(ImGuiMod_Super, (e.modifiers & kCommand) != 0);
    switch (e.type) {
        case InputEvent::Type::MouseDown:
            io.AddMousePosEvent(float(e.x * scale_), float(e.y * scale_));
            io.AddMouseButtonEvent(0, true);
            if (e.y < chromeHeight() || io.WantCaptureMouse) {
                drag_ = Drag::Chrome;
            } else if (enterable_) {
                mouseDown(e);
            }
            if (!focused_) {
                focused_ = true;
                emit(kEvActivated);
            }
            break;
        case InputEvent::Type::MouseMove:
            io.AddMousePosEvent(float(e.x * scale_), float(e.y * scale_));
            if (drag_ != Drag::None && drag_ != Drag::Chrome) mouseDrag(e);
            else {
                tip_.clear();
                Point p = toDocument(e.x, e.y);
                Document& d = area_->doc;
                for (size_t i = d.objects.size(); i-- > 0;) {
                    const Object& o = d.objects[i];
                    if (o.type != ObjectType::Chart || !o.chart || o.chart->tips.contents == 0) continue;
                    if (!o.bounds.normalized().contains(p)) continue;
                    int32_t pt = 0, ps = 0;
                    if (hitTestChart(o, p, sharedMeasurer(), pt, ps) && pt == kPartSeries) {
                        int32_t s = ps / 100 - 1;
                        const ChartData& data = o.chart->data;
                        if (s >= 0 && s < data.seriesCount()) tip_ = data.series[size_t(s)];
                        tipAt_ = {e.x, e.y};
                    }
                    break;
                }
            }
            break;
        case InputEvent::Type::MouseUp:
            io.AddMousePosEvent(float(e.x * scale_), float(e.y * scale_));
            io.AddMouseButtonEvent(0, false);
            if (drag_ != Drag::None && drag_ != Drag::Chrome) mouseUp(e);
            drag_ = Drag::None;
            break;
        case InputEvent::Type::Wheel:
            io.AddMouseWheelEvent(float(e.wheelX), float(e.wheelY));
            if (!io.WantCaptureMouse) {
                Document& d = area_->doc;
                double viewH = height_ - chromeHeight(), viewW = width_;
                scrollY_ = std::clamp(scrollY_ - e.wheelY * 20, 0.0, std::max(0.0, d.settings.height - viewH + 20));
                scrollX_ = std::clamp(scrollX_ - e.wheelX * 20, 0.0, std::max(0.0, d.settings.width - viewW + 20));
            }
            break;
        case InputEvent::Type::Char:
            if (io.WantTextInput) io.AddInputCharacter(e.codepoint);
            else if (area_->doc.editing && enterable_) insertText(encodeUtf8(e.codepoint));
            else consumed = false;
            break;
        case InputEvent::Type::Key:
            consumed = keyDown(e);
            break;
        case InputEvent::Type::FocusIn:
            focused_ = true;
            io.AddFocusEvent(true);
            emit(kEvActivated);
            break;
        case InputEvent::Type::FocusOut:
            focused_ = false;
            io.AddFocusEvent(false);
            if (area_->doc.editing) {
                area_->doc.editing = 0;
                area_->doc.highlightFirst = area_->doc.highlightLast = kUndefined;
            }
            emit(kEvDeactivated);
            break;
    }
    ImGui::SetCurrentContext(previous);
    return consumed;
}

int Editor::hitHandle(Point p) const {
    const Document& d = area_->doc;
    for (const auto& o : d.objects) {
        if (!o.selected) continue;
        auto hs = handles(o.bounds.normalized());
        for (int i = 0; i < 8; ++i)
            if (std::fabs(p.x - hs[size_t(i)].x) <= kHandle + 1 && std::fabs(p.y - hs[size_t(i)].y) <= kHandle + 1) return i;
    }
    return -1;
}

void Editor::mouseDown(const InputEvent& e) {
    Document& d = area_->doc;
    Point p = toDocument(e.x, e.y);
    dragStart_ = dragLast_ = p;
    int tool = area_->tool;
    if (tool == 1) {
        if (e.modifiers & kCommand) emit(kEvCommandClick);
        int h = hitHandle(p);
        if (h >= 0) {
            for (auto* o : d.selection()) {
                dragObject_ = o->id;
                originalBounds_ = o->bounds.normalized();
            }
            handle_ = h;
            d.checkpoint();
            drag_ = Drag::Resize;
            return;
        }
        ObjectId hit = topObjectAt(d, p);
        Object* o = hit ? d.find(hit) : nullptr;
        if (e.clicks >= 2 && o) {
            emit(kEvDoubleClick);
            if (o->type == ObjectType::Text) {
                d.deselectAll();
                o->selected = true;
                d.editing = o->id;
                int32_t n = int32_t(utf8Length(o->content));
                d.highlightFirst = d.highlightLast = n;
            } else if (o->type == ObjectType::Chart) {
                int32_t pt = 0, ps = 0;
                hitTestChart(*o, p, sharedMeasurer(), pt, ps);
                o->chart->selectedPartType = pt;
                o->chart->selectedPartSpecifics = ps;
            }
            d.touch();
            return;
        }
        if (d.editing && (!o || o->id != d.editing)) {
            d.editing = 0;
            d.highlightFirst = d.highlightLast = kUndefined;
        }
        if (o) {
            bool wasSelected = o->selected;
            if (e.modifiers & kShift) o->selected = !o->selected;
            else if (!o->selected) {
                d.deselectAll();
                o->selected = true;
            }
            if (o->type == ObjectType::Chart && o->chart) {
                int32_t pt = 0, ps = 0;
                hitTestChart(*o, p, sharedMeasurer(), pt, ps);
                o->chart->selectedPartType = pt;
                o->chart->selectedPartSpecifics = ps;
            }
            if (wasSelected != o->selected) emit(kEvSelection);
            d.checkpoint();
            drag_ = Drag::Move;
        } else {
            if (!(e.modifiers & kShift) && !d.selection().empty()) {
                d.deselectAll();
                emit(kEvSelection);
            }
            drag_ = Drag::RubberBand;
        }
        d.touch();
        return;
    }
    if (tool == 7) {  // polygon: click adds vertices, double-click finishes
        if (e.clicks >= 2 && polygon_.size() >= 2) {
            polygon_.push_back(p);
            std::vector<double> h, v;
            for (auto q : polygon_) { h.push_back(q.x); v.push_back(q.y); }
            d.checkpoint();
            ObjectId id;
            if (api::drawPolygon(d, h, v, id) == kOK) {
                d.deselectAll();
                d.find(id)->selected = true;
                emit(kEvCreated);
            }
            polygon_.clear();
            area_->tool = 1;
        } else {
            polygon_.push_back(p);
        }
        d.touch();
        return;
    }
    drag_ = Drag::Create;
}

void Editor::mouseDrag(const InputEvent& e) {
    Document& d = area_->doc;
    Point p = toDocument(e.x, e.y);
    if (drag_ == Drag::Move) {
        double dx = p.x - dragLast_.x, dy = p.y - dragLast_.y;
        if (dx != 0 || dy != 0) {
            for (auto* o : d.selection()) o->moveBy(dx, dy);
            d.touch();
        }
    } else if (drag_ == Drag::Resize) {
        if (Object* o = d.find(dragObject_)) {
            Rect r = originalBounds_;
            double dx = p.x - dragStart_.x, dy = p.y - dragStart_.y;
            switch (handle_) {
                case 0: r.l += dx; r.t += dy; break;
                case 1: r.t += dy; break;
                case 2: r.r += dx; r.t += dy; break;
                case 3: r.r += dx; break;
                case 4: r.r += dx; r.b += dy; break;
                case 5: r.b += dy; break;
                case 6: r.l += dx; r.b += dy; break;
                case 7: r.l += dx; break;
            }
            r = r.normalized();
            if (r.width() >= 4 && r.height() >= 4) {
                Rect b = o->bounds.normalized();
                o->moveBy(r.l - b.l, r.t - b.t);
                o->resizeTo(r.width(), r.height());
                d.touch();
            }
        }
    } else {
        d.touch();
    }
    dragLast_ = p;
}

void Editor::mouseUp(const InputEvent& e) {
    Document& d = area_->doc;
    Point p = toDocument(e.x, e.y);
    if (drag_ == Drag::Move) {
        if (std::fabs(p.x - dragStart_.x) > 0.5 || std::fabs(p.y - dragStart_.y) > 0.5) emit(kEvMoved);
    } else if (drag_ == Drag::Resize) {
        emit(kEvResized);
    } else if (drag_ == Drag::RubberBand) {
        Rect band = Rect{dragStart_.x, dragStart_.y, p.x, p.y}.normalized();
        bool changed = false;
        for (auto& o : d.objects) {
            Rect b = o.bounds.normalized();
            if (b.l >= band.l && b.r <= band.r && b.t >= band.t && b.b <= band.b && !o.selected) {
                o.selected = true;
                changed = true;
            }
        }
        if (changed) emit(kEvSelection);
    } else if (drag_ == Drag::Create) {
        Rect r = Rect{dragStart_.x, dragStart_.y, p.x, p.y}.normalized();
        if (r.width() < 4 && r.height() < 4) r = {dragStart_.x, dragStart_.y, dragStart_.x + 120, dragStart_.y + 40};
        d.checkpoint();
        ObjectId id = 0;
        switch (area_->tool) {
            case 2: api::drawText(d, r, "", id); break;
            case 3: api::drawLine(d, Rect{dragStart_.x, dragStart_.y, p.x, p.y}, -1, id); break;
            case 4: api::drawRectangle(d, r, 0, id); break;
            case 5: api::drawRectangle(d, r, 10, id); break;
            case 6: api::drawOval(d, r, id); break;
            default: break;
        }
        if (id) {
            d.deselectAll();
            Object* o = d.find(id);
            o->selected = true;
            if (o->type == ObjectType::Text) {
                d.editing = id;
                d.highlightFirst = d.highlightLast = 0;
            }
            emit(kEvCreated);
        }
        area_->tool = 1;
    }
    d.touch();
}

void Editor::insertText(const std::string& utf8) {
    Document& d = area_->doc;
    Object* o = d.find(d.editing);
    if (!o) return;
    int32_t n = int32_t(utf8Length(o->content));
    int32_t first = std::clamp(d.highlightFirst, 0, n), last = std::clamp(d.highlightLast, first, n);
    size_t a = byteOffset(o->content, first), b = byteOffset(o->content, last);
    o->content = o->content.substr(0, a) + utf8 + o->content.substr(b);
    int32_t caret = first + int32_t(utf8Length(utf8));
    d.highlightFirst = d.highlightLast = caret;
    d.touch();
}

bool Editor::caretInDocument(const Object& o, int32_t caret, double& x, double& y, double& lineHeight) const {
    // References are measured as displayed: map the caret into the displayed text.
    bool values = area_->doc.settings.showValues != 0;
    if (!o.references.empty())
        caret = int32_t(utf8Length(displayText(utf8Substr(o.content, 0, size_t(std::max(0, caret))), o, values)));
    Rect b = o.bounds.normalized();
    auto lines = wrapText(displayText(o, values), std::max(1.0, b.width() - 4), o.text, sharedMeasurer());
    double lh = sharedMeasurer().lineHeight(o.text);
    int32_t seen = 0;
    x = b.l + 2;
    y = b.t + 2;
    lineHeight = lh;
    for (size_t i = 0; i < lines.size(); ++i) {
        int32_t len = int32_t(utf8Length(lines[i]));
        if (caret <= seen + len || i + 1 == lines.size()) {
            std::string before = utf8Substr(lines[i], 0, size_t(std::max(0, caret - seen)));
            double lineW = sharedMeasurer().width(lines[i], o.text);
            double x0 = o.text.justification == kJustCenter ? (b.l + b.r - lineW) / 2
                        : o.text.justification == kJustRight ? b.r - 2 - lineW : b.l + 2;
            x = x0 + sharedMeasurer().width(before, o.text);
            y = b.t + 2 + lh * double(i);
            return true;
        }
        seen += len + 1;
    }
    return true;
}

bool Editor::isEditingText() const {
    const Document& d = area_->doc;
    return d.editing != 0 && d.find(d.editing) != nullptr;
}

void Editor::setMarkedText(const std::string& utf8, int32_t caretInMarked) {
    marked_ = isEditingText() ? utf8 : std::string();
    markedCaret_ = std::clamp(caretInMarked, 0, int32_t(utf8Length(marked_)));
    framesWanted_ = std::max(framesWanted_, 2);
}

void Editor::commitText(const std::string& utf8) {
    marked_.clear();
    if (!utf8.empty() && isEditingText()) insertText(utf8);
    framesWanted_ = std::max(framesWanted_, 2);
}

bool Editor::textKey(Key key, uint32_t modifiers) {
    InputEvent e{InputEvent::Type::Key};
    e.key = key;
    e.modifiers = modifiers;
    bool consumed = handle(e);
    if (!isEditingText()) marked_.clear();
    return consumed;
}

bool Editor::caretRect(Rect& out) const {
    const Document& d = area_->doc;
    const Object* o = d.editing ? d.find(d.editing) : nullptr;
    if (!o) return false;
    double x = 0, y = 0, lh = 0;
    caretInDocument(*o, std::max(0, d.highlightFirst), x, y, lh);
    double top = chromeHeight();
    out = {x - scrollX_, y + top - scrollY_, x - scrollX_ + 1, y + top - scrollY_ + lh};
    return true;
}

bool Editor::keyDown(const InputEvent& e) {
    ImGuiIO& io = ImGui::GetIO();
    Document& d = area_->doc;
    auto imKey = [](Key k) {
        switch (k) {
            case Key::Backspace: return ImGuiKey_Backspace;
            case Key::Delete: return ImGuiKey_Delete;
            case Key::Left: return ImGuiKey_LeftArrow;
            case Key::Right: return ImGuiKey_RightArrow;
            case Key::Up: return ImGuiKey_UpArrow;
            case Key::Down: return ImGuiKey_DownArrow;
            case Key::Home: return ImGuiKey_Home;
            case Key::End: return ImGuiKey_End;
            case Key::Enter: return ImGuiKey_Enter;
            case Key::Escape: return ImGuiKey_Escape;
            case Key::Tab: return ImGuiKey_Tab;
            default: return ImGuiKey_None;
        }
    };
    if (io.WantTextInput) {
        ImGuiKey k = imKey(e.key);
        if (k != ImGuiKey_None) {
            io.AddKeyEvent(k, true);
            io.AddKeyEvent(k, false);
        }
        return true;
    }
    if (!enterable_) return false;
    if (e.key == Key::Tab) return false;  // let 4D move the focus
    if (d.editing) {
        Object* o = d.find(d.editing);
        if (!o) return false;
        int32_t n = int32_t(utf8Length(o->content));
        int32_t& f = d.highlightFirst;
        int32_t& l = d.highlightLast;
        f = std::clamp(f, 0, n);
        l = std::clamp(l, f, n);
        switch (e.key) {
            case Key::Backspace:
                if (f == l && f > 0) --f;
                insertText("");
                return true;
            case Key::Delete:
                if (f == l && l < n) ++l;
                insertText("");
                return true;
            case Key::Left: f = l = std::max(0, (f == l ? f - 1 : f)); d.touch(); return true;
            case Key::Right: f = l = std::min(n, (f == l ? l + 1 : l)); d.touch(); return true;
            case Key::Home: f = l = 0; d.touch(); return true;
            case Key::End: f = l = n; d.touch(); return true;
            case Key::Enter: insertText("\n"); return true;
            case Key::Escape:
                d.editing = 0;
                f = l = kUndefined;
                d.touch();
                return true;
            default: return false;
        }
    }
    double step = (e.modifiers & kShift) ? 10 : 1;
    switch (e.key) {
        case Key::Backspace:
        case Key::Delete:
            if (d.selection().empty()) return false;
            runCommand(2006);
            return true;
        case Key::Left:
        case Key::Right:
        case Key::Up:
        case Key::Down: {
            auto sel = d.selection();
            if (sel.empty()) return false;
            double dx = e.key == Key::Left ? -step : e.key == Key::Right ? step : 0;
            double dy = e.key == Key::Up ? -step : e.key == Key::Down ? step : 0;
            d.checkpoint();
            for (auto* o : sel) o->moveBy(dx, dy);
            d.touch();
            emit(kEvMoved);
            return true;
        }
        case Key::Escape:
            if (!polygon_.empty()) {
                polygon_.clear();
                area_->tool = 1;
                return true;
            }
            return false;
        default: return false;
    }
}

// ---------------------------------------------------------------------------------------------
// Chrome

void Editor::menuBar() {
    Document& d = area_->doc;
    auto item = [&](const char* label, int32_t command, const char* shortcut = nullptr) {
        api::MenuItem s = api::menuStatus(*area_, command);
        if (ImGui::MenuItem(label, shortcut, s.checked, s.available)) runCommand(command);
    };
    if (!ImGui::BeginMenuBar()) return;
    if (ImGui::BeginMenu("File")) {
        item("New", 1001);
        ImGui::Separator();
        item("Page Setup...", api::kCommandPageSetup);
        item("Print...", api::kCommandPrint);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Edit")) {
        item("Undo", 2001, "Ctrl+Z");
        if (ImGui::MenuItem("Redo", "Ctrl+Shift+Z", false, d.canRedo())) d.redo();
        ImGui::Separator();
        item("Cut", 2003, "Ctrl+X");
        item("Copy", 2004, "Ctrl+C");
        item("Paste", 2005, "Ctrl+V");
        item("Clear", 2006);
        item("Duplicate", 2007, "Ctrl+D");
        item("Select All", 2009, "Ctrl+A");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Chart")) {
        if (ImGui::BeginMenu("2D")) {
            item("Area", 12001); item("Column", 12002); item("Line", 12003); item("Scatter", 12004);
            item("Pie", 12005); item("Picture", 12006); item("Polar", 12007); item("XY", 12008);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("3D")) {
            item("Column", 13001); item("Line", 13002); item("Area", 13003); item("Surface", 13004);
            item("Triangle", 13005); item("Spike", 13006);
            ImGui::EndMenu();
        }
        ImGui::Separator();
        item("Category grid", 15001);
        item("Values grid", 15002);
        Object* chart = nullptr;
        for (auto* o : d.selection())
            if (o->type == ObjectType::Chart) chart = o;
        bool legend = chart && chart->chart->legend.display;
        if (ImGui::MenuItem("Legend", nullptr, legend, chart != nullptr)) {
            d.checkpoint();
            chart->chart->legend.display = legend ? 0 : 1;
            d.touch();
        }
        bool values = chart && chart->chart->values.position != 0;
        if (ImGui::MenuItem("Values", nullptr, values, chart != nullptr)) {
            d.checkpoint();
            chart->chart->values.position = values ? 0 : 1;
            d.touch();
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Object")) {
        if (ImGui::BeginMenu("Fill color")) {
            for (int i = 1; i <= 256; ++i) {
                ImGui::PushID(i);
                if (ImGui::ColorButton("##fill", swatch(indexToColor(i)), ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14)))
                    runCommand(19000 + i);
                ImGui::PopID();
                if (i % 16) ImGui::SameLine(0, 1);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Line color")) {
            for (int i = 1; i <= 256; ++i) {
                ImGui::PushID(1000 + i);
                if (ImGui::ColorButton("##line", swatch(indexToColor(i)), ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14)))
                    runCommand(21000 + i);
                ImGui::PopID();
                if (i % 16) ImGui::SameLine(0, 1);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Fill pattern")) {
            item("None", 18001); item("Background", 18002); item("Solid", 18003);
            for (int p = 4; p <= 36; ++p) item(("Pattern " + std::to_string(p)).c_str(), 18000 + p);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Line width")) {
            item("0.25 pt", 22001); item("1 pt", 22002); item("2 pt", 22003); item("4 pt", 22004); item("6 pt", 22005);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Arrowheads")) {
            item("None", 23001); item("Start", 23002); item("End", 23003); item("Both", 23004);
            ImGui::EndMenu();
        }
        item("Round corners", 5010);
        if (ImGui::BeginMenu("Text style")) {
            item("Plain", 9001); item("Bold", 9002); item("Italic", 9003); item("Underline", 9004);
            item("Outline", 9005); item("Shadow", 9006);
            ImGui::Separator();
            item("Left", 11001); item("Center", 11002); item("Right", 11003);
            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Arrange")) {
        item("Bring to Front", 24001); item("Send to Back", 24002);
        item("Move Forward", 24003); item("Move Backward", 24004);
        ImGui::Separator();
        item("Group", 24008); item("Ungroup", 24009);
        ImGui::EndMenu();
    }
    ImGui::EndMenuBar();
}

void Editor::toolRow() {
    Document& d = area_->doc;
    if (display(d, 3)) {
        static const char* tools[] = {"Select", "Text", "Line", "Rect", "Round", "Oval", "Polygon"};
        for (int i = 0; i < 7; ++i) {
            bool active = area_->tool == i + 1;
            if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
            if (ImGui::SmallButton(tools[i])) runCommand(i + 1);
            if (active) ImGui::PopStyleColor();
            ImGui::SameLine();
        }
    }
    if (display(d, 2)) {
        if (display(d, 3)) {
            ImGui::TextDisabled("|");
            ImGui::SameLine();
        }
        static const std::pair<const char*, int32_t> charts[] = {
            {"Column", 12002}, {"Line", 12003}, {"Area", 12001}, {"Pie", 12005},
            {"XY", 12008}, {"Polar", 12007}, {"3D", 13001}};
        for (const auto& [label, command] : charts) {
            api::MenuItem s = api::menuStatus(*area_, command);
            ImGui::BeginDisabled(!s.available);
            if (ImGui::SmallButton(label)) runCommand(command);
            ImGui::EndDisabled();
            ImGui::SameLine();
        }
    }
    ImGui::BeginDisabled(!d.canUndo());
    if (ImGui::SmallButton("Undo")) runCommand(2001);
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!d.canRedo());
    if (ImGui::SmallButton("Redo")) d.redo();
    ImGui::EndDisabled();
}

void Editor::drawChrome() {
    double h = chromeHeight();
    if (h <= 0) return;
    Document& d = area_->doc;
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(float(width_ * scale_), float(h * scale_)));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_NoBringToFrontOnFocus;
    if (display(d, 1)) flags |= ImGuiWindowFlags_MenuBar;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(float(6 * scale_), float(4 * scale_)));
    if (ImGui::Begin("##chart-chrome", nullptr, flags)) {
        if (display(d, 1)) menuBar();
        if (display(d, 2) || display(d, 3)) toolRow();
    }
    ImGui::End();
    ImGui::PopStyleVar(2);
    if (!tip_.empty()) {
        ImGui::SetNextWindowPos(ImVec2(float((tipAt_.x + 12) * scale_), float((tipAt_.y + 12) * scale_)));
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(tip_.c_str());
        ImGui::EndTooltip();
    }
}

// ---------------------------------------------------------------------------------------------
// Rendering

bool Editor::render(void* pixels, int width, int height, size_t rowBytes) {
    Document& d = area_->doc;
    if (framesWanted_ > 0) --framesWanted_;
    // 1. Document (Skia)
    SkImageInfo info = SkImageInfo::Make(width, height, kBGRA_8888_SkColorType, kPremul_SkAlphaType);
    std::unique_ptr<SkCanvas> canvas = SkCanvas::MakeRasterDirect(info, pixels, rowBytes);
    if (!canvas) return false;
    canvas->clear(dark_ ? SkColorSetRGB(0x2B, 0x2B, 0x2E) : SkColorSetRGB(0xE6, 0xE6, 0xE8));
    double top = chromeHeight();
    canvas->save();
    canvas->scale(SkScalar(scale_), SkScalar(scale_));
    canvas->translate(SkScalar(-scrollX_), SkScalar(top - scrollY_));
    SkPaint page;
    page.setColor(SK_ColorWHITE);
    canvas->drawRect(SkRect::MakeWH(SkScalar(d.settings.width), SkScalar(d.settings.height)), page);
    // The IME composition is drawn in place but never stored: splice it into the edited text for
    // this frame only, and restore the content and selection when render returns.
    Object* markedObject = (!marked_.empty() && d.editing) ? d.find(d.editing) : nullptr;
    int32_t markedStart = 0;
    struct Restore {
        Document& doc;
        Object* object;
        std::string content;
        int32_t first, last;
        ~Restore() {
            if (!object) return;
            object->content = content;
            doc.highlightFirst = first;
            doc.highlightLast = last;
        }
    } restore{d, markedObject, markedObject ? markedObject->content : std::string(), d.highlightFirst, d.highlightLast};
    if (markedObject) {
        const std::string& content = restore.content;
        int32_t n = int32_t(utf8Length(content));
        int32_t first = std::clamp(d.highlightFirst, 0, n), last = std::clamp(d.highlightLast, first, n);
        markedStart = first;
        markedObject->content = content.substr(0, byteOffset(content, first)) + marked_ + content.substr(byteOffset(content, last));
        d.highlightFirst = d.highlightLast = first + markedCaret_;
    }
    Scene scene;
    buildDocumentScene(d, scene, sharedMeasurer());
    renderScene(scene, canvas.get());

    // 2. Selection, caret, drag feedback
    SkPaint handle;
    handle.setColor(SkColorSetRGB(0x00, 0x66, 0xCC));
    handle.setAntiAlias(true);
    SkPaint outline;
    outline.setStyle(SkPaint::kStroke_Style);
    outline.setColor(SkColorSetARGB(0x99, 0x00, 0x66, 0xCC));
    outline.setStrokeWidth(SkScalar(1 / scale_));
    for (const auto& o : d.objects) {
        if (!o.selected) continue;
        Rect b = o.bounds.normalized();
        canvas->drawRect(SkRect::MakeLTRB(SkScalar(b.l), SkScalar(b.t), SkScalar(b.r), SkScalar(b.b)), outline);
        for (auto p : handles(b))
            canvas->drawRect(SkRect::MakeXYWH(SkScalar(p.x - kHandle), SkScalar(p.y - kHandle), SkScalar(2 * kHandle),
                                              SkScalar(2 * kHandle)),
                             handle);
        if (o.type == ObjectType::Chart && o.chart && o.chart->selectedPartType) {
            Scene parts;
            layoutChart(o, parts, sharedMeasurer());
            SkPaint partPaint = outline;
            partPaint.setColor(SkColorSetARGB(0xCC, 0xFF, 0x7F, 0x00));
            partPaint.setStrokeWidth(SkScalar(1.5 / scale_));
            for (const auto& op : parts.ops) {
                if (op.partType != o.chart->selectedPartType || op.partSpecifics / 100 != o.chart->selectedPartSpecifics / 100 ||
                    op.kind == DrawOp::Kind::Text)
                    continue;
                Rect r = op.kind == DrawOp::Kind::Line ? Rect{op.a.x, op.a.y, op.b.x, op.b.y}.normalized() : op.rect;
                if (op.kind == DrawOp::Kind::Path && !op.path.empty()) {
                    r = {op.path[0].p.x, op.path[0].p.y, op.path[0].p.x, op.path[0].p.y};
                    for (const auto& c : op.path)
                        if (c.verb != PathCommand::Close) r = {std::min(r.l, c.p.x), std::min(r.t, c.p.y), std::max(r.r, c.p.x), std::max(r.b, c.p.y)};
                }
                canvas->drawRect(SkRect::MakeLTRB(SkScalar(r.l - 1), SkScalar(r.t - 1), SkScalar(r.r + 1), SkScalar(r.b + 1)), partPaint);
            }
        }
    }
    if (d.editing) {
        if (const Object* o = d.find(d.editing)) {
            double cx = 0, cy = 0, lh = 0;
            caretInDocument(*o, std::max(0, d.highlightLast), cx, cy, lh);
            if (markedObject) {
                // Underline the composition, line by line.
                double sx = 0, sy = 0, ex = 0, ey = 0, l1 = 0, l2 = 0;
                caretInDocument(*o, markedStart, sx, sy, l1);
                caretInDocument(*o, markedStart + int32_t(utf8Length(marked_)), ex, ey, l2);
                SkPaint underline;
                underline.setColor(SK_ColorBLACK);
                underline.setStrokeWidth(SkScalar(1.5 / scale_));
                Rect b = o->bounds.normalized();
                double step = l1 > 0 ? l1 : 1;
                for (double y = sy; y <= ey + 0.5; y += step) {
                    double x1 = std::abs(y - sy) < 0.5 ? sx : b.l + 2;
                    double x2 = std::abs(y - ey) < 0.5 ? ex : b.r - 2;
                    canvas->drawLine(SkScalar(x1), SkScalar(y + l1 - 1), SkScalar(x2), SkScalar(y + l1 - 1), underline);
                }
            }
            SkPaint caretPaint;
            caretPaint.setColor(SK_ColorBLACK);
            caretPaint.setStrokeWidth(SkScalar(1.2 / scale_));
            canvas->drawLine(SkScalar(cx), SkScalar(cy), SkScalar(cx), SkScalar(cy + lh), caretPaint);
        }
    }
    if (drag_ == Drag::RubberBand || drag_ == Drag::Create) {
        Rect r = Rect{dragStart_.x, dragStart_.y, dragLast_.x, dragLast_.y}.normalized();
        SkPaint band = outline;
        float dash[2] = {float(3 / scale_), float(3 / scale_)};
        band.setPathEffect(SkDashPathEffect::Make(SkSpan<const float>(dash, 2), 0));
        if (area_->tool == 3 && drag_ == Drag::Create)
            canvas->drawLine(SkScalar(dragStart_.x), SkScalar(dragStart_.y), SkScalar(dragLast_.x), SkScalar(dragLast_.y), band);
        else if (area_->tool == 6 && drag_ == Drag::Create)
            canvas->drawOval(SkRect::MakeLTRB(SkScalar(r.l), SkScalar(r.t), SkScalar(r.r), SkScalar(r.b)), band);
        else
            canvas->drawRect(SkRect::MakeLTRB(SkScalar(r.l), SkScalar(r.t), SkScalar(r.r), SkScalar(r.b)), band);
    }
    for (size_t i = 1; i < polygon_.size(); ++i)
        canvas->drawLine(SkScalar(polygon_[i - 1].x), SkScalar(polygon_[i - 1].y), SkScalar(polygon_[i].x),
                         SkScalar(polygon_[i].y), outline);
    canvas->restore();

    // 3. Chrome (Dear ImGui, device pixels)
    if (chromeHeight() > 0 || !tip_.empty()) {
        ImGuiContext* previous = ImGui::GetCurrentContext();
        ImGui::SetCurrentContext(imgui_);
        ImGuiIO& io = ImGui::GetIO();
        static auto last = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();
        io.DeltaTime = std::max(1.0f / 240, std::chrono::duration<float>(now - last).count());
        last = now;
        io.DisplaySize = ImVec2(float(width), float(height));
        // ImGui's style sizes are device pixels. Scale them with the display so that the chrome has
        // the same layout in points at every scale: ImGui's defaults at 2x (Retina, 200%), where
        // the toolbar row fits a 600 pt area. Unscaled, 100% got twice the padding and spacing in
        // points and the row overflowed.
        ImGuiStyle style;
        if (dark_) ImGui::StyleColorsDark(&style);
        else ImGui::StyleColorsLight(&style);
        const ImGuiStyle unscaled = style;
        style.ScaleAllSizes(float(scale_ / 2));
        // ScaleAllSizes truncates borders: below 2x they would vanish. Keep at least one pixel.
        for (auto border : {&ImGuiStyle::WindowBorderSize, &ImGuiStyle::ChildBorderSize, &ImGuiStyle::PopupBorderSize,
                            &ImGuiStyle::FrameBorderSize, &ImGuiStyle::ImageBorderSize, &ImGuiStyle::TabBorderSize,
                            &ImGuiStyle::TabBarBorderSize})
            style.*border = std::max(style.*border, unscaled.*border);
        style.FontScaleDpi = float(scale_);
        style.FontSizeBase = 13.0f;
        ImGui::GetStyle() = style;
        ImGui::NewFrame();
        drawChrome();
        ImGui::Render();
        renderImGui(ImGui::GetDrawData(), canvas.get());
        if (io.WantCaptureMouse || io.WantTextInput) framesWanted_ = std::max(framesWanted_, 1);
        ImGui::SetCurrentContext(previous);
    }
    area_->shownRevision = d.revision();
    return true;
}

}  // namespace ct::ui

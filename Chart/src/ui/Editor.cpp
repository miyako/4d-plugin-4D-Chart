#include "Editor.h"

#include "../core/Strings.h"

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
constexpr double kDegreesPerPoint = 0.5;  // Option/Alt-drag on a 3D chart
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
    if (display(d, 2) || display(d, 3)) h += 30 + 18 * (toolRows_ - 1);
    return enterable_ ? h : 0;
}

double Editor::rulerSize() const {
    return enterable_ && buttonTitle_.empty() && display(area_->doc, 9) ? 16 : 0;
}

Point Editor::toDocument(double x, double y) const {
    double r = rulerSize();
    return {x - r + scrollX_, y - chromeHeight() - r + scrollY_};
}

void Editor::buildRulers(Scene& scene) const {
    double r = rulerSize();
    if (r <= 0) return;
    const Document& d = area_->doc;
    double top = chromeHeight();
    // Inches (8 divisions) in English, centimetres (2 divisions) otherwise.
    bool inches = language() == i18n::kEnglish;
    double unit = inches ? 72.0 : 72.0 / 2.54, step = unit / (inches ? 8 : 2);
    Color band = dark_ ? 0x38383C : 0xF4F4F6, ink = dark_ ? 0xC8C8CC : 0x55555A, mark = 0x0066CC;
    auto rect = [&](Rect box, Color fill) {
        DrawOp op;
        op.kind = DrawOp::Kind::Rect;
        op.rect = box;
        op.hasFill = true;
        op.fill.color = fill;
        scene.add(op);
    };
    auto line = [&](Point a, Point b, Color color) {
        DrawOp op;
        op.kind = DrawOp::Kind::Line;
        op.a = a;
        op.b = b;
        op.hasStroke = true;
        op.stroke.color = color;
        op.stroke.width = 0.5;
        scene.add(op);
    };
    auto label = [&](const std::string& text, Point at, double rotation) {
        DrawOp op;
        op.kind = DrawOp::Kind::Text;
        op.text = text;
        op.textStyle.size = 8;
        op.textStyle.color = ink;
        op.anchor = at;
        op.hAlign = 0;
        op.vAlign = 0;
        op.rotation = rotation;
        scene.add(op);
    };
    rect({0, top, width_, top + r}, band);
    rect({0, top, r, height_}, band);
    // The selection's extent, shaded.
    bool any = false;
    Rect sel{};
    for (const auto& o : d.objects) {
        if (!o.selected) continue;
        Rect b = o.bounds.normalized();
        sel = any ? Rect{std::min(sel.l, b.l), std::min(sel.t, b.t), std::max(sel.r, b.r), std::max(sel.b, b.b)} : b;
        any = true;
    }
    double x0 = r - scrollX_, y0 = top + r - scrollY_;  // the document origin in the view
    if (any) {
        Color shade = dark_ ? 0x2C4A6A : 0xD6E6F8;
        rect({std::max(r, x0 + sel.l), top, std::max(r, x0 + sel.r), top + r}, shade);
        rect({0, std::max(top + r, y0 + sel.t), r, std::max(top + r, y0 + sel.b)}, shade);
    }
    // Ticks: whole units long and labelled, halves (inches) medium, the rest short.
    int perUnit = inches ? 8 : 2;
    for (int i = int(std::floor(scrollX_ / step)); x0 + i * step <= width_; ++i) {
        double x = x0 + i * step;
        if (x < r) continue;
        double len = i % perUnit == 0 ? r : (inches && i % (perUnit / 2) == 0) ? r * 0.5 : r * 0.3;
        line({x, top + r - len}, {x, top + r}, ink);
        if (i % perUnit == 0) label(std::to_string(i / perUnit), {x + 2, top + 1}, 0);
    }
    for (int i = int(std::floor(scrollY_ / step)); y0 + i * step <= height_; ++i) {
        double y = y0 + i * step;
        if (y < top + r) continue;
        double len = i % perUnit == 0 ? r : (inches && i % (perUnit / 2) == 0) ? r * 0.5 : r * 0.3;
        line({r - len, y}, {r, y}, ink);
        if (i % perUnit == 0) label(std::to_string(i / perUnit), {1, y + 2}, 0);
    }
    line({0, top + r}, {width_, top + r}, ink);
    line({r, top}, {r, height_}, ink);
    // The pointer's position.
    if (pointer_.x >= r && pointer_.y >= top + r) {
        line({pointer_.x, top}, {pointer_.x, top + r}, mark);
        line({0, pointer_.y}, {r, pointer_.y}, mark);
    }
    rect({0, top, r, top + r}, band);  // the corner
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
    if (!area_->menuMethod.empty() || command == api::kCommandPageSetup || command == api::kCommandPrint ||
        command == api::kCommandSaveTemplate || command == api::kCommandFullWindow ||
        api::isFileCommand(command) || api::alertFor(*area_, command) != api::Alert::None) {
        // Alerts (chart type change, unsaved changes) use 4D dialogs: the host asks first.
        menuQueue_.push_back(command);
        return;
    }
    if (hasPanel(command)) {
        openPanel(command);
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
            if (e.y < chromeHeight() + rulerSize() || e.x < rulerSize() || io.WantCaptureMouse || panelOpen()) {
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
            if (rulerSize() > 0) {
                pointer_ = {e.x, e.y};
                framesWanted_ = std::max(framesWanted_, 1);
            }
            if (drag_ != Drag::None && drag_ != Drag::Chrome) mouseDrag(e);
            else if (panelOpen()) {
                tip_.clear();
            } else {
                tip_.clear();
                Point p = toDocument(e.x, e.y);
                Document& d = area_->doc;
                for (size_t i = d.objects.size(); i-- > 0;) {
                    const Object& o = d.objects[i];
                    if (o.type != ObjectType::Chart || !o.chart) continue;
                    // Tips status: 0 off, 1 always, 2 on request (the Command or Ctrl key held).
                    int32_t status = o.chart->tips.status;
                    if (status == 0 || (status == 2 && !(e.modifiers & kCommand))) continue;
                    if (!o.bounds.normalized().contains(p)) continue;
                    int32_t pt = 0, ps = 0, category = -1;
                    if (hitTestChart(o, p, sharedMeasurer(), pt, ps, &category, i18n::languageFor(d)) && pt == kPartSeries) {
                        // Series parts are series x 100; a pie's slices are categories x 100.
                        int32_t n = ps / 100 - 1;
                        const ChartData& data = o.chart->data;
                        int32_t type = o.chart->type;
                        if (type == kWaterfall || type == kStock || type == kBubble) {
                            // Their colours mean increase/decrease/total, up/down, or a series pair.
                            auto names = legendDefaults(*o.chart, i18n::languageFor(d));
                            if (n >= 0 && n < int32_t(names.size())) tip_ = names[size_t(n)];
                        } else {
                            const auto& names = type == kPie ? data.categories : data.series;
                            // With the category (3D charts) the tip shows the value too.
                            if (n >= 0 && n < int32_t(names.size()))
                                tip_ = category >= 0 && type != kPie ? chartTipText(*o.chart, n, category) : names[size_t(n)];
                        }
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
            if (!io.WantCaptureMouse && !panelOpen()) {
                Document& d = area_->doc;
                double viewH = height_ - chromeHeight() - rulerSize(), viewW = width_ - rulerSize();
                scrollY_ = std::clamp(scrollY_ - e.wheelY * 20, 0.0, std::max(0.0, d.settings.height - viewH + 20));
                scrollX_ = std::clamp(scrollX_ - e.wheelX * 20, 0.0, std::max(0.0, d.settings.width - viewW + 20));
            }
            break;
        case InputEvent::Type::Char:
            if (io.WantTextInput) io.AddInputCharacter(e.codepoint);
            else if (panelOpen()) break;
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
                d.highlightFirst = d.highlightLast = textAnchor_ = caretAt(*o, p);
                drag_ = Drag::Text;
            } else if (o->type == ObjectType::Chart) {
                int32_t pt = 0, ps = 0;
                hitTestChart(*o, p, sharedMeasurer(), pt, ps, nullptr, i18n::languageFor(d));
                o->chart->selectedPartType = pt;
                o->chart->selectedPartSpecifics = ps;
            }
            d.touch();
            return;
        }
        if (d.editing && o && o->id == d.editing) {
            // In the text being edited: place the caret (Shift extends the selection) and drag
            // to select.
            int32_t at = caretAt(*o, p);
            if (!(e.modifiers & kShift) || d.highlightFirst < 0) textAnchor_ = at;
            d.highlightFirst = std::min(textAnchor_, at);
            d.highlightLast = std::max(textAnchor_, at);
            drag_ = Drag::Text;
            d.touch();
            return;
        }
        if (d.editing && (!o || o->id != d.editing)) {
            d.editing = 0;
            d.highlightFirst = d.highlightLast = kUndefined;
        }
        if (o && o->type == ObjectType::Chart && o->chart && is3D(o->chart->type) && (e.modifiers & kAlt) &&
            !(e.modifiers & kShift)) {
            // Option/Alt-drag turns (left-right) and tilts (up-down) a 3D chart, previewed live;
            // the whole drag is one undo step. The values are whole degrees, as in the 3D View
            // panel: rotation 0-359, elevation 0-90.
            if (!o->selected) {
                d.deselectAll();
                o->selected = true;
                emit(kEvSelection);
            }
            d.checkpoint();
            dragObject_ = o->id;
            rotateFrom_ = o->chart->rotation;
            elevateFrom_ = o->chart->elevation;
            drag_ = Drag::Rotate;
            d.touch();
            return;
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
                hitTestChart(*o, p, sharedMeasurer(), pt, ps, nullptr, i18n::languageFor(d));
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
    if (drag_ == Drag::Text) {
        if (const Object* o = d.editing ? d.find(d.editing) : nullptr) {
            int32_t at = caretAt(*o, p);
            d.highlightFirst = std::min(textAnchor_, at);
            d.highlightLast = std::max(textAnchor_, at);
            d.touch();
        }
        return;
    }
    if (drag_ == Drag::Rotate) {
        if (Object* o = d.find(dragObject_); o && o->chart) {
            double r = std::fmod(std::round(rotateFrom_ + (p.x - dragStart_.x) * kDegreesPerPoint), 360.0);
            o->chart->rotation = r < 0 ? r + 360 : r;
            o->chart->elevation = std::clamp(std::round(elevateFrom_ + (p.y - dragStart_.y) * kDegreesPerPoint), 0.0, 90.0);
            d.touch();
        }
    } else if (drag_ == Drag::Move) {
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
    if (drag_ == Drag::Rotate) {
        // A click without a turn leaves no undo step.
        if (const Object* o = d.find(dragObject_); o && o->chart && o->chart->rotation == rotateFrom_ &&
                                                   o->chart->elevation == elevateFrom_)
            d.discardCheckpoint();
    } else if (drag_ == Drag::Move) {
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
    editRuns(*o, first, last, int32_t(utf8Length(utf8)));
    int32_t caret = first + int32_t(utf8Length(utf8));
    d.highlightFirst = d.highlightLast = caret;
    d.touch();
}

std::vector<StyledLine> Editor::textLines(const Object& o) const {
    bool values = area_->doc.settings.showValues != 0;
    Rect b = o.bounds.normalized();
    return layoutStyledText(displayText(o, values), displayRuns(o, values), o.text, std::max(1.0, b.width() - 4),
                            sharedMeasurer());
}

int32_t Editor::toDisplay(const Object& o, int32_t contentIndex) const {
    if (o.references.empty()) return contentIndex;
    bool values = area_->doc.settings.showValues != 0;
    return int32_t(utf8Length(displayText(utf8Substr(o.content, 0, size_t(std::max(0, contentIndex))), o, values)));
}

int32_t Editor::toContent(const Object& o, int32_t displayIndex) const {
    if (o.references.empty()) return displayIndex;
    int32_t n = int32_t(utf8Length(o.content));
    for (int32_t i = 0; i <= n; ++i)
        if (toDisplay(o, i) >= displayIndex) return i;
    return n;
}

double Editor::xInLine(const Object& o, const StyledLine& line, int32_t index) const {
    Rect b = o.bounds.normalized();
    double x = o.text.justification == kJustCenter ? (b.l + b.r - line.width) / 2
               : o.text.justification == kJustRight ? b.r - 2 - line.width : b.l + 2;
    for (const auto& span : line.spans) {
        if (index >= span.start + span.length) {
            x += span.width;
            continue;
        }
        if (index > span.start)
            x += sharedMeasurer().width(utf8Substr(span.text, 0, size_t(index - span.start)), span.style);
        break;
    }
    return x;
}

bool Editor::caretInDocument(const Object& o, int32_t caret, double& x, double& y, double& lineHeight) const {
    int32_t at = toDisplay(o, caret);
    auto lines = textLines(o);
    Rect b = o.bounds.normalized();
    double top = b.t + 2;
    for (size_t i = 0; i < lines.size(); ++i) {
        const StyledLine& line = lines[i];
        // The caret belongs to this line up to its end, unless the next line starts there.
        bool last = i + 1 == lines.size();
        if (at <= line.start + line.length && (last || at < line.next || line.next > line.start + line.length)) {
            x = xInLine(o, line, std::max(at, line.start));
            y = top;
            lineHeight = line.height;
            return true;
        }
        top += line.height;
    }
    x = b.l + 2;
    y = b.t + 2;
    lineHeight = sharedMeasurer().lineHeight(o.text);
    return true;
}

int32_t Editor::caretAt(const Object& o, Point p) const {
    auto lines = textLines(o);
    Rect b = o.bounds.normalized();
    double top = b.t + 2;
    for (size_t i = 0; i < lines.size(); ++i) {
        const StyledLine& line = lines[i];
        if (p.y < top + line.height || i + 1 == lines.size()) {
            // The nearest boundary between characters.
            int32_t best = line.start;
            double bestDistance = 1e9;
            for (int32_t k = line.start; k <= line.start + line.length; ++k) {
                double d = std::fabs(xInLine(o, line, k) - p.x);
                if (d < bestDistance) bestDistance = d, best = k;
            }
            return toContent(o, best);
        }
        top += line.height;
    }
    return 0;
}

std::vector<Rect> Editor::highlightRects(const Object& o, int32_t first, int32_t last) const {
    std::vector<Rect> out;
    int32_t a = toDisplay(o, first), z = toDisplay(o, last);
    if (a >= z) return out;
    Rect b = o.bounds.normalized();
    double top = b.t + 2;
    for (const auto& line : textLines(o)) {
        int32_t s = std::max(a, line.start), e = std::min(z, line.start + line.length);
        bool through = z > line.start + line.length && a <= line.start + line.length;  // the line break too
        if (s < e || (through && s <= e)) {
            double x1 = xInLine(o, line, s), x2 = xInLine(o, line, e) + (through ? 4 : 0);
            out.push_back({x1, top, x2, top + line.height});
        }
        top += line.height;
    }
    return out;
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
    double top = chromeHeight() + rulerSize(), left = rulerSize();
    out = {x + left - scrollX_, y + top - scrollY_, x + left - scrollX_ + 1, y + top - scrollY_ + lh};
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
    if (io.WantTextInput || panelOpen()) {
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
            case Key::Left:
            case Key::Right:
            case Key::Home:
            case Key::End: {
                if (e.modifiers & kShift) {
                    // Extend the selection: its moving end goes, the anchor stays.
                    if (f == l || (textAnchor_ != f && textAnchor_ != l)) textAnchor_ = f;
                    int32_t moving = textAnchor_ == f ? l : f;
                    moving = e.key == Key::Left ? moving - 1 : e.key == Key::Right ? moving + 1 : e.key == Key::Home ? 0 : n;
                    moving = std::clamp(moving, 0, n);
                    f = std::min(textAnchor_, moving);
                    l = std::max(textAnchor_, moving);
                } else if (e.key == Key::Left) {
                    f = l = std::max(0, (f == l ? f - 1 : f));
                } else if (e.key == Key::Right) {
                    f = l = std::min(n, (f == l ? l + 1 : l));
                } else {
                    f = l = e.key == Key::Home ? 0 : n;
                }
                d.touch();
                return true;
            }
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

std::string Editor::tr(const char* key) const { return i18n::tr(key, language()); }

int32_t Editor::language() const { return i18n::languageFor(area_->doc); }

void Editor::menuBar() {
    Document& d = area_->doc;
    // Labels come from the string table; "###<command>" keeps ImGui IDs stable across languages.
    auto item = [&](const std::string& label, int32_t command, const char* shortcut = nullptr) {
        api::MenuItem s = api::menuStatus(*area_, command);
        std::string id = label + "###" + std::to_string(command);
        if (ImGui::MenuItem(id.c_str(), shortcut, s.checked, s.available)) runCommand(command);
    };
    auto cmd = [&](int32_t command) { return tr(("cmd." + std::to_string(command)).c_str()); };
    // Commands that open a dialog end with an ellipsis.
    auto dialog = [&](int32_t command) { return i18n::tr("menu.ellipsis", language(), "label", cmd(command)); };
    auto menu = [&](const char* key) { return ImGui::BeginMenu((tr(key) + "###" + key).c_str()); };
    if (!ImGui::BeginMenuBar()) return;
    if (menu("menu.file")) {
        item(cmd(1001), 1001);
        item(dialog(api::kCommandOpen), api::kCommandOpen);
        item(dialog(api::kCommandImport), api::kCommandImport);
        ImGui::Separator();
        item(cmd(api::kCommandSave), api::kCommandSave);
        item(dialog(api::kCommandSaveAs), api::kCommandSaveAs);
        item(cmd(api::kCommandSaveTemplate), api::kCommandSaveTemplate);
        ImGui::Separator();
        item(dialog(api::kCommandExport), api::kCommandExport);
        item(dialog(api::kCommandExportSelection), api::kCommandExportSelection);
        ImGui::Separator();
        item(fullWindow_ ? tr("cmd.1012.return") : cmd(api::kCommandFullWindow), api::kCommandFullWindow);
        ImGui::Separator();
        item(dialog(api::kCommandPageSetup), api::kCommandPageSetup);
        item(dialog(api::kCommandPrint), api::kCommandPrint);
        item(dialog(1010), 1010);
        ImGui::EndMenu();
    }
    if (menu("menu.edit")) {
        item(cmd(2001), 2001, "Ctrl+Z");
        if (ImGui::MenuItem((tr("menu.redo") + "###redo").c_str(), "Ctrl+Shift+Z", false, d.canRedo())) d.redo();
        ImGui::Separator();
        item(cmd(2003), 2003, "Ctrl+X");
        item(cmd(2004), 2004, "Ctrl+C");
        item(cmd(2005), 2005, "Ctrl+V");
        item(cmd(2006), 2006);
        item(cmd(2007), 2007, "Ctrl+D");
        item(cmd(2009), 2009, "Ctrl+A");
        ImGui::Separator();
        item(dialog(2011), 2011);
        if (menu("menu.display")) {
            for (int c = 17001; c <= 17005; ++c) item(cmd(c), c);
            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }
    if (menu("menu.chart")) {
        item(dialog(4002), 4002);
        ImGui::Separator();
        if (menu("menu.2d")) {
            item(tr("type.area"), 12001); item(tr("type.column"), 12002); item(tr("type.line"), 12003);
            item(tr("type.scatter"), 12004); item(tr("type.pie"), 12005); item(tr("type.picture"), 12006);
            item(tr("type.polar"), 12007); item(tr("type.xy"), 12008);
            ImGui::Separator();  // extension types (docs/chart-extensions.md)
            item(tr("type.bubble"), 12009); item(tr("type.waterfall"), 12010); item(tr("type.stock"), 12011);
            item(tr("type.histogram"), 12012); item(tr("type.boxplot"), 12013); item(tr("type.heatmap"), 12014);
            ImGui::EndMenu();
        }
        if (menu("menu.3d")) {
            item(tr("type.column"), 13001); item(tr("type.line"), 13002); item(tr("type.area"), 13003);
            item(tr("type.surface"), 13004); item(tr("type.triangle"), 13005); item(tr("type.spike"), 13006);
            ImGui::EndMenu();
        }
        ImGui::Separator();
        item(dialog(4010), 4010);
        // Axis, Grid Lines and Titles: names follow the chart (series axis for 3D).
        auto axisMenu = [&](const char* key, int32_t base, bool dialogs) {
            if (!menu(key)) return;
            for (int32_t c = base + 1; c <= base + 3; ++c) {
                api::MenuItem s = api::menuStatus(*area_, c);
                if (c == base + 3 && !s.available) continue;
                item(dialogs ? i18n::tr("menu.ellipsis", language(), "label", s.name) : s.name, c);
            }
            ImGui::EndMenu();
        };
        axisMenu("menu.axis", 14000, true);
        axisMenu("menu.gridLines", 15000, false);
        axisMenu("menu.titles", 16000, true);
        item(dialog(4007), 4007);
        item(dialog(4009), 4009);
        item(dialog(4017), 4017);
        item(dialog(4012), 4012);
        ImGui::Separator();
        Object* chart = nullptr;
        for (auto* o : d.selection())
            if (o->type == ObjectType::Chart) chart = o;
        bool legend = chart && chart->chart->legend.display;
        if (ImGui::MenuItem((tr("menu.legend") + "###legend").c_str(), nullptr, legend, chart != nullptr)) {
            d.checkpoint();
            chart->chart->legend.display = legend ? 0 : 1;
            d.touch();
        }
        bool values = chart && chart->chart->values.position != 0;
        if (ImGui::MenuItem((tr("menu.values") + "###values").c_str(), nullptr, values, chart != nullptr)) {
            d.checkpoint();
            chart->chart->values.position = values ? 0 : 1;
            d.touch();
        }
        ImGui::EndMenu();
    }
    if (menu("menu.object")) {
        if (menu("menu.fillColor")) {
            for (int i = 1; i <= 256; ++i) {
                ImGui::PushID(i);
                if (ImGui::ColorButton("##fill", swatch(indexToColor(i)), ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14)))
                    runCommand(19000 + i);
                ImGui::PopID();
                if (i % 16) ImGui::SameLine(0, 1);
            }
            ImGui::EndMenu();
        }
        if (menu("menu.lineColor")) {
            for (int i = 1; i <= 256; ++i) {
                ImGui::PushID(1000 + i);
                if (ImGui::ColorButton("##line", swatch(indexToColor(i)), ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14)))
                    runCommand(21000 + i);
                ImGui::PopID();
                if (i % 16) ImGui::SameLine(0, 1);
            }
            ImGui::EndMenu();
        }
        if (menu("menu.fillPattern")) {
            item(tr("pattern.none"), 18001); item(tr("pattern.background"), 18002); item(tr("pattern.solid"), 18003);
            for (int p = 4; p <= 36; ++p) item(i18n::tr("pattern.n", language(), "n", std::to_string(p)), 18000 + p);
            ImGui::EndMenu();
        }
        if (menu("menu.lineWidth")) {
            static const char* const widths[] = {"0.25", "1", "2", "4", "6"};
            for (int i = 0; i < 5; ++i) item(i18n::tr("unit.points", language(), "n", widths[i]), 22001 + i);
            ImGui::Separator();
            item(dialog(api::kCommandOtherWidth), api::kCommandOtherWidth);
            ImGui::EndMenu();
        }
        if (menu("menu.arrowheads")) {
            item(tr("arrow.none"), 23001); item(tr("arrow.start"), 23002); item(tr("arrow.end"), 23003);
            item(tr("arrow.both"), 23004);
            ImGui::EndMenu();
        }
        item(cmd(5010), 5010);
        if (menu("menu.textStyle")) {
            for (int c = 9001; c <= 9006; ++c) item(cmd(c), c);
            ImGui::Separator();
            for (int c = 11001; c <= 11003; ++c) item(cmd(c), c);
            ImGui::EndMenu();
        }
        if (menu("menu.textSize")) {
            for (int c = 8001; c <= 8009; ++c) item(api::menuStatus(*area_, c).name, c);
            ImGui::Separator();
            item(dialog(api::kCommandOtherSize), api::kCommandOtherSize);
            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }
    if (menu("menu.database")) {
        item(dialog(6001), 6001);
        item(dialog(6002), 6002);
        item(cmd(6003), 6003);
        item(cmd(6004), 6004);
        ImGui::Separator();
        item(api::menuStatus(*area_, api::kCommandShowValues).name, api::kCommandShowValues);
        ImGui::EndMenu();
    }
    if (menu("menu.arrange")) {
        for (int c = 24001; c <= 24004; ++c) item(cmd(c), c);
        ImGui::Separator();
        item(dialog(24006), 24006);
        ImGui::Separator();
        item(cmd(24008), 24008); item(cmd(24009), 24009);
        ImGui::EndMenu();
    }
    ImGui::EndMenuBar();
}

void Editor::toolRow() {
    Document& d = area_->doc;
    // Buttons flow onto further rows when the area is too narrow for them (translated labels are
    // often longer than the English ones); chromeHeight() follows the row count.
    int rows = 1;
    bool first = true;
    auto place = [&](const std::string& label) {
        if (first) {
            first = false;
            return;
        }
        ImGui::SameLine();
        float width = ImGui::CalcTextSize(label.c_str(), nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2;
        if (ImGui::GetContentRegionAvail().x < width) {
            ImGui::NewLine();
            ++rows;
        }
    };
    if (display(d, 3)) {
        for (int i = 0; i < 7; ++i) {
            bool active = area_->tool == i + 1;
            std::string label = tr(("tool." + std::to_string(i + 1)).c_str()) + "###tool" + std::to_string(i + 1);
            place(label);
            if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
            if (ImGui::SmallButton(label.c_str())) runCommand(i + 1);
            if (active) ImGui::PopStyleColor();
        }
    }
    if (display(d, 2)) {
        if (display(d, 3)) {
            place("|");
            ImGui::TextDisabled("|");
        }
        static const std::pair<const char*, int32_t> charts[] = {
            {"type.column", 12002}, {"type.line", 12003}, {"type.area", 12001}, {"type.pie", 12005},
            {"type.xy", 12008}, {"type.polar", 12007}, {"type.3d", 13001}};
        for (const auto& [key, command] : charts) {
            api::MenuItem s = api::menuStatus(*area_, command);
            std::string label = tr(key) + "###chart" + std::to_string(command);
            place(label);
            ImGui::BeginDisabled(!s.available);
            if (ImGui::SmallButton(label.c_str())) runCommand(command);
            ImGui::EndDisabled();
        }
    }
    std::string undo = tr("cmd.2001") + "###undo", redo = tr("menu.redo") + "###redo";
    place(undo);
    ImGui::BeginDisabled(!d.canUndo());
    if (ImGui::SmallButton(undo.c_str())) runCommand(2001);
    ImGui::EndDisabled();
    place(redo);
    ImGui::BeginDisabled(!d.canRedo());
    if (ImGui::SmallButton(redo.c_str())) d.redo();
    ImGui::EndDisabled();
    if (rows != toolRows_) {
        toolRows_ = rows;
        framesWanted_ = std::max(framesWanted_, 2);  // the chrome height changed: lay out again
    }
}

// ---------------------------------------------------------------------------------------------
// Panels (dialogs)

// hasPanel, openPanel, closePanel and drawPanel are in Panels.cpp.

void Editor::drawChrome() {
    double h = chromeHeight();
    if (h <= 0 && !panelOpen()) return;
    Document& d = area_->doc;
    if (h > 0) {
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
    }
    drawPanel();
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
    if (!buttonTitle_.empty()) {
        // Button mode: a push button filling the area (inset by 2 points), titled with the
        // area's name; a click opens the full window.
        Scene button;
        DrawOp face;
        face.kind = DrawOp::Kind::RoundRect;
        face.rect = Rect{2, 2, std::max(3.0, width_ - 2), std::max(3.0, height_ - 2)};
        face.radius = 6;
        face.hasFill = true;
        face.fill.color = dark_ ? (buttonPressed_ ? 0x5A5A5E : 0x48484C) : (buttonPressed_ ? 0xC8C8CC : 0xFFFFFF);
        face.hasStroke = true;
        face.stroke.color = dark_ ? 0x6A6A6E : 0xA8A8AC;
        button.add(face);
        DrawOp title;
        title.kind = DrawOp::Kind::Text;
        title.text = buttonTitle_;
        title.textStyle.size = 13;
        title.textStyle.color = dark_ ? 0xF2F2F2 : 0x1C1C1E;
        title.anchor = Point{width_ / 2, height_ / 2};
        title.hAlign = 1;
        title.vAlign = 1;
        button.add(title);
        canvas->scale(SkScalar(scale_), SkScalar(scale_));
        renderScene(button, canvas.get());
        return true;
    }
    double top = chromeHeight() + rulerSize(), left = rulerSize();
    canvas->save();
    canvas->scale(SkScalar(scale_), SkScalar(scale_));
    canvas->translate(SkScalar(left - scrollX_), SkScalar(top - scrollY_));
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
        std::vector<StyleRun> runs;
        ~Restore() {
            if (!object) return;
            object->content = content;
            object->runs = runs;
            doc.highlightFirst = first;
            doc.highlightLast = last;
        }
    } restore{d, markedObject, markedObject ? markedObject->content : std::string(), d.highlightFirst, d.highlightLast,
              markedObject ? markedObject->runs : std::vector<StyleRun>{}};
    if (markedObject) {
        const std::string& content = restore.content;
        int32_t n = int32_t(utf8Length(content));
        int32_t first = std::clamp(d.highlightFirst, 0, n), last = std::clamp(d.highlightLast, first, n);
        markedStart = first;
        markedObject->content = content.substr(0, byteOffset(content, first)) + marked_ + content.substr(byteOffset(content, last));
        editRuns(*markedObject, first, last, int32_t(utf8Length(marked_)));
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
            parts.language = scene.language;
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
    if (d.editing && !markedObject && d.highlightFirst < d.highlightLast) {
        if (const Object* o = d.find(d.editing)) {
            SkPaint band;
            band.setColor(SkColorSetARGB(0x55, 0x33, 0x88, 0xFF));
            for (const Rect& r : highlightRects(*o, d.highlightFirst, d.highlightLast))
                canvas->drawRect(SkRect::MakeLTRB(SkScalar(r.l), SkScalar(r.t), SkScalar(r.r), SkScalar(r.b)), band);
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
    if (rulerSize() > 0) {
        Scene rulers;
        buildRulers(rulers);
        canvas->save();
        canvas->scale(SkScalar(scale_), SkScalar(scale_));
        renderScene(rulers, canvas.get());
        canvas->restore();
    }

    // 3. Chrome (Dear ImGui, device pixels)
    if (chromeHeight() > 0 || !tip_.empty() || panelOpen()) {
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
        if (io.WantCaptureMouse || io.WantTextInput || panelOpen()) framesWanted_ = std::max(framesWanted_, 1);
        ImGui::SetCurrentContext(previous);
    }
    area_->shownRevision = d.revision();
    return true;
}

}  // namespace ct::ui

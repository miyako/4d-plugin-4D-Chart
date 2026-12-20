// The editor's dialogs, drawn as modal Dear ImGui panels inside the area: Other Size and Other
// Width, Properties, and the chart dialogs (Options, Axis, Titles, Legends, Values, Tips, View)
// and Align Objects. A panel edits a copy (PanelState); OK applies it as one undo step.
#include "Editor.h"

#include "../core/Strings.h"

#include "imgui.h"

#include <algorithm>
#include <cstring>

namespace ct::ui {

namespace {

constexpr double kZero = 0, kNinety = 90, kFullTurn = 360;

Object* findChart(Document& d, ObjectId id) {
    Object* o = id ? d.find(id) : nullptr;
    return o && o->type == ObjectType::Chart && o->chart ? o : nullptr;
}

Object* selectedChart(Document& d) {
    for (auto* o : d.selection())
        if (o->type == ObjectType::Chart && o->chart) return o;
    return nullptr;
}

// One option element of the Options panel: a choice, a number range or a check box.
struct OptionSpec {
    size_t element;
    const char* label;
    std::vector<const char*> choices;  // empty: a number from lo to hi (a check box for 0-1)
    int32_t lo = 0, hi = 1;
    int32_t bit = 0;  // non-zero: a check box for this bit of the element (a bit mask)
};

std::vector<OptionSpec> legacyOptions(int32_t type) {
    const std::vector<const char*> orientation{"o.vertical", "o.horizontal"};
    const std::vector<const char*> stacking{"o.normal", "o.stacked", "o.proportional"};
    const std::vector<const char*> of{"o.ofWidth", "o.ofGap"};
    switch (type) {
        case kArea:
        case kScatter:
            return {{1, "o.orientation", orientation}, {2, "o.stacking", stacking}};
        case kColumn:
            return {{1, "o.orientation", orientation}, {2, "o.stacking", stacking}, {3, "o.overlap", {}, 0, 100},
                    {4, "o.gap", {}, 0, 100}};
        case kLine:
            return {{1, "o.orientation", orientation}, {2, "o.stacking", stacking}, {3, "o.points", {}, 0, 1}};
        case kPie:
            return {{1, "o.startAngle", {}, 0, 360}};
        case kPictureChart:
            return {{1, "o.orientation", orientation},
                    {2, "o.stacking", stacking},
                    {3, "o.overlap", {}, 0, 100},
                    {4, "o.gap", {}, 0, 100},
                    {5, "o.hAlign", {"pos.2", "al.centers", "pos.4"}},
                    {6, "o.vAlign", {"pos.1", "al.centers", "pos.3"}},
                    {7, "o.hDisplay", {"o.clipped", "o.stretched", "o.repeated"}},
                    {8, "o.vDisplay", {"o.clipped", "o.stretched", "o.repeated"}}};
        case kXY:
            return {{1, "o.pointForm", {"o.none", "o.circles", "o.squares", "o.stars"}},
                    {2, "o.lines", {"o.none", "o.straight", "o.arrows"}},
                    {3, "o.regression", {}, 0, 1}};
        case k3DColumn:
            return {{1, "o.categoryOf", of}, {2, "o.seriesOf", of}, {3, "o.categoryPercent", {}, 0, 100},
                    {4, "o.seriesPercent", {}, 0, 100}, {5, "o.sides", {"o.all", "o.topsOnly"}}};
        case k3DLine:
        case k3DArea:
            return {{1, "o.seriesOf", of}, {2, "o.seriesPercent", {}, 0, 100}};
        case k3DSurface:
            return {{1, "o.sides", {"o.all", "o.topsOnly"}}};
        case k3DTriangle:
            return {{1, "o.flipped", {}, 0, 1}, {2, "o.zeros", {}, 0, 1}, {3, "o.seriesOf", of},
                    {4, "o.seriesPercent", {}, 0, 100}};
        case k3DSpike:
            return {{1, "o.spikeHead", {"o.oval", "o.square"}}};
        // Extension types (docs/chart-extensions.md)
        case kBubble:
            return {{1, "o.bubbleSize", {}, 1, 100}, {2, "o.negative", {"o.hide", "o.hollow"}}};
        case kWaterfall:
            return {{1, "o.orientation", orientation}, {2, "o.total", {}, 0, 1}, {3, "o.gap", {}, 0, 100}};
        case kStock:
            return {{1, "o.stockStyle", {"o.candlestick", "o.ohlc", "o.highLow"}}};
        case kHistogram:
            return {{1, "o.bins", {}, 0, 200}, {2, "o.cumulative", {}, 0, 1}, {3, "o.binsAs", {"o.counts", "o.percent"}}};
        case kBoxPlot:
            return {{1, "o.whiskers", {"o.minMax", "o.iqr"}}, {2, "o.outliers", {}, 0, 1}, {3, "o.mean", {}, 0, 1}};
        case kHeatMap:
            return {{1, "o.scale", {"o.sequential", "o.diverging"}}, {2, "o.cellValues", {}, 0, 1}};
        default:
            return {};
    }
}

// The extension elements (docs/chart-extensions.md) that apply to a type.
std::vector<OptionSpec> extensionOptions(int32_t type, int32_t trend) {
    auto in = [&](std::initializer_list<int32_t> types) { return std::find(types.begin(), types.end(), type) != types.end(); };
    std::vector<OptionSpec> out;
    out.push_back({ChartSpec::kOptionPalette, "o.palette", {"palette.0", "palette.1", "palette.2", "palette.3", "palette.4"}});
    if (in({kArea, kColumn, kLine, kScatter, kPictureChart, kXY})) out.push_back({21, "o.log", {}, 0, 1});
    if (in({kLine, kArea, kXY})) out.push_back({23, "o.lineShape", {"o.straight", "o.smooth", "o.step"}});
    if (in({kLine, kScatter, kArea}))
        out.push_back({24, "o.markers", {"o.markerDefault", "o.none", "o.circle", "o.square", "o.diamond", "o.triangle"}});
    if (in({kArea, kColumn, kLine, kScatter})) {
        out.push_back({25, "o.trend", {"o.none", "o.linear", "o.movingAverage"}});
        if (trend == 2) out.push_back({26, "o.period", {}, 0, 100});
    }
    if (type == kPie) {
        out.push_back({27, "o.donut", {}, 0, 90});
        out.push_back({29, "o.leaders", {}, 0, 1});
    }
    if (in({kColumn, kWaterfall, kHistogram})) out.push_back({28, "o.corner", {}, 0, 20});
    if (is3D(type)) {
        out.push_back({ChartSpec::kOption3DLighting, "o.lighting", {}, 0, 1});
        out.push_back({ChartSpec::kOption3DProjection, "o.perspective", {}, 0, 1});
    }
    if (type == k3DColumn) out.push_back({ChartSpec::kOption3DShape, "o.shape", {"o.box", "o.cylinder", "o.cone", "o.pyramid"}});
    if (type == k3DSurface) {
        out.push_back({ChartSpec::kOption3DSurfaceColors, "o.surfaceColors", {"o.shades", "o.valueBands"}});
        out.push_back({ChartSpec::kOption3DSmoothing, "o.smoothing", {}, 0, 3});
        out.push_back({ChartSpec::kOption3DSurfaceExtras, "o.contours", {}, 0, 1, 1});
        out.push_back({ChartSpec::kOption3DSurfaceExtras, "o.floorMap", {}, 0, 1, 2});
        out.push_back({ChartSpec::kOption3DSurfaceExtras, "o.colorScale", {}, 0, 1, 4});
    }
    if (type == k3DColumn || type == k3DTriangle || type == k3DSpike)
        out.push_back({ChartSpec::kOption3DShadow, "o.shadow", {}, 0, 1});
    return out;
}

}  // namespace

std::vector<Editor::HostRequest> Editor::takeHostRequests() {
    std::vector<HostRequest> out;
    out.swap(hostRequests_);
    return out;
}

bool Editor::hasPanel(int32_t command) {
    return command == api::kCommandOtherSize || command == api::kCommandOtherWidth || api::isPanelCommand(command);
}

bool Editor::openPanel(int32_t command) {
    if (!hasPanel(command) || panelOpen()) return false;
    if (!api::menuStatus(*area_, command).available) return false;
    Document& d = area_->doc;
    panel_ = PanelState{};
    panel_.command = command;
    if (command == api::kCommandOtherSize) panel_.number = api::selectionTextSize(d);
    else if (command == api::kCommandOtherWidth) panel_.number = api::selectionLineWidth(d);
    else if (command == 2011) panel_.settings = d.settings;
    else if (command == 6001 || command == 4002 || command == 1010) {
        panel_.tables = api::structure();
        if (panel_.tables.empty()) return panel_ = PanelState{}, false;
    } else if (command == 6002) {
        Reference* r = api::selectedReference(d);
        if (!r) return panel_ = PanelState{}, false;
        panel_.format = r->format;
    } else if (command != 24006) {
        Object* chart = selectedChart(d);
        if (!chart) return panel_ = PanelState{}, false;
        panel_.chartId = chart->id;
        panel_.chart = *chart->chart;
        if ((command >= 14001 && command <= 14003) || (command >= 16001 && command <= 16003))
            panel_.axis = api::axisForCommand(command, chart->chart->type);
        if (command == 4010) {
            // Elements 1-40: the type's legacy elements as set (or their defaults), then the
            // extension block.
            panel_.options = ChartSpec::defaultOptions(chart->chart->type);
            for (size_t i = 0; i < panel_.options.size() && i < chart->chart->options.size(); ++i)
                panel_.options[i] = chart->chart->options[i];
            panel_.options.resize(ChartSpec::kExtensionLast, 0);
            for (size_t e = ChartSpec::kExtensionFirst; e <= ChartSpec::kExtensionLast; ++e)
                panel_.options[e - 1] = chart->chart->option(e, 0);
        }
    }
    framesWanted_ = std::max(framesWanted_, 3);
    return true;
}

int32_t Editor::closePanel(bool apply) {
    if (!panelOpen()) return kOK;
    int32_t err = kOK;
    if (apply) {
        Document& d = area_->doc;
        int32_t c = panel_.command;
        if (c == api::kCommandOtherSize) err = api::setSelectionTextSize(d, panel_.number);
        else if (c == api::kCommandOtherWidth) err = api::setSelectionLineWidth(d, panel_.number);
        else if (c == 2011) {
            const DocumentSettings& s = panel_.settings;
            if (s.width <= 0 || s.width > kMaxDocumentSize || s.height <= 0 || s.height > kMaxDocumentSize) {
                err = kErrObjectSize;
            } else {
                d.checkpoint();
                d.settings.printOrder = s.printOrder;
                d.settings.changeAlert = s.changeAlert;
                d.settings.saveAlert = s.saveAlert;
                d.settings.width = s.width;
                d.settings.height = s.height;
                d.touch();
            }
        } else if (c == 6001) {
            const api::TableInfo& t = panel_.tables[panel_.table];
            if (panel_.field >= t.fields.size()) err = kErrField;
            else if ((err = api::pasteField(d, t, t.fields[panel_.field])) == kOK) hostRequests_.push_back({c});
        } else if (c == 6002) {
            if (Reference* r = api::selectedReference(d)) {
                d.checkpoint();
                api::setReferenceFormat(*r, panel_.format);
                d.touch();
                hostRequests_.push_back({c});
            }
        } else if (c == 4002) {
            const api::TableInfo& t = panel_.tables[panel_.table];
            HostRequest request{c, t.number, panel_.chartType};
            ChartSource& src = request.source;
            src.kind = panel_.dataMode == 0 ? 1 : 2;
            src.table = t.number;
            src.categoryField = panel_.categoryField;
            src.groupCategory = panel_.group ? 1 : 0;
            if (panel_.dataMode == 0) src.valuesFields = panel_.valuesFields;
            else src.seriesField = panel_.seriesField, src.valuesField = panel_.valuesField, src.groupSeries = 1;
            if (!src.categoryField || (src.kind == 1 ? src.valuesFields.empty() : !src.seriesField || !src.valuesField))
                err = kErrField;
            else hostRequests_.push_back(request);
        } else if (c == 1010) {
            hostRequests_.push_back({c, panel_.tables[panel_.table].number});
        } else if (c == 24006) {
            d.checkpoint();
            err = api::align(d, 0, panel_.alignH, panel_.alignV);
        } else if (Object* chart = findChart(d, panel_.chartId)) {
            ChartSpec& spec = panel_.chart;
            if (c == 4012 && (spec.rotation < 0 || spec.rotation > 360 || spec.elevation < 0 || spec.elevation > 90)) {
                err = kErrChartValue;
            } else if (c == 4010) {
                d.checkpoint();
                err = chart->chart->setOptions(panel_.options);
                if (err) d.undo();
                else d.touch();
            } else {
                d.checkpoint();
                // The copy carries only what the panel edits; the data and the selected part
                // stay as they are now.
                spec.data = chart->chart->data;
                spec.source = chart->chart->source;
                spec.selectedPartType = chart->chart->selectedPartType;
                spec.selectedPartSpecifics = chart->chart->selectedPartSpecifics;
                *chart->chart = spec;
                d.touch();
            }
        }
        if (err) {
            panel_.error = err;  // stays open: a value is out of range
            return err;
        }
    }
    panel_ = PanelState{};
    framesWanted_ = std::max(framesWanted_, 2);
    return err;
}

void Editor::drawPanel() {
    if (!panelOpen()) return;
    const char* popup = "###ct-panel";
    if (!panel_.shown) {
        ImGui::OpenPopup(popup);
        panel_.shown = true;
    }
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    std::string title = api::menuStatus(*area_, panel_.command).name;
    if (title.empty()) title = tr(("cmd." + std::to_string(panel_.command)).c_str());
    title += popup;
    if (!ImGui::BeginPopupModal(title.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings))
        return;
    drawPanelBody();
    if (panel_.error) ImGui::TextColored(ImVec4(0.8f, 0.1f, 0.1f, 1), "%s", api::errorMessage(panel_.error).c_str());
    ImGui::Separator();
    bool ok = ImGui::Button((tr("dialog.ok") + "###ok").c_str()) ||
              (!ImGui::IsAnyItemActive() && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter)));
    ImGui::SameLine();
    bool cancel = ImGui::Button((tr("dialog.cancel") + "###cancel").c_str()) || ImGui::IsKeyPressed(ImGuiKey_Escape);
    if (ok && closePanel(true) == kOK) ImGui::CloseCurrentPopup();
    else if (cancel) {
        closePanel(false);
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void Editor::drawPanelBody() {
    const float field = float(140 * scale_);
    // Widgets on int32_t codes, labelled from the string table; IDs stay stable across languages.
    auto label = [&](const char* key, const std::string& id) { return tr(key) + "###" + id; };
    auto check = [&](const char* key, int32_t& v) {
        bool b = v != 0;
        if (ImGui::Checkbox(label(key, key).c_str(), &b)) v = b ? 1 : 0;
    };
    auto checkBool = [&](const char* key, bool& v) { ImGui::Checkbox(label(key, key).c_str(), &v); };
    // A combo over consecutive codes from `first`, or over the given codes.
    auto combo = [&](const char* key, int32_t& v, const std::vector<const char*>& names, const std::vector<int32_t>& codes) {
        size_t at = 0;
        for (size_t i = 0; i < codes.size(); ++i)
            if (codes[i] == v) at = i;
        ImGui::SetNextItemWidth(field * 1.4f);
        if (ImGui::BeginCombo(label(key, key).c_str(), tr(names[at]).c_str())) {
            for (size_t i = 0; i < codes.size(); ++i)
                if (ImGui::Selectable((tr(names[i]) + "###" + std::to_string(i)).c_str(), i == at)) v = codes[i];
            ImGui::EndCombo();
        }
    };
    auto range = [](int32_t first, size_t n) {
        std::vector<int32_t> out;
        for (size_t i = 0; i < n; ++i) out.push_back(first + int32_t(i));
        return out;
    };
    auto number = [&](const char* key, double& v, const char* format = "%.2f") {
        ImGui::SetNextItemWidth(field);
        ImGui::InputDouble(label(key, key).c_str(), &v, 0, 0, format);
    };
    auto integer = [&](const char* key, int32_t& v, int32_t lo, int32_t hi) {
        ImGui::SetNextItemWidth(field);
        ImGui::SliderInt(label(key, key).c_str(), &v, lo, hi);
    };
    auto text = [&](const char* key, std::string& v) {
        char buffer[256];
        std::strncpy(buffer, v.c_str(), sizeof buffer - 1);
        buffer[sizeof buffer - 1] = 0;
        ImGui::SetNextItemWidth(field * 1.6f);
        if (ImGui::InputText(label(key, key).c_str(), buffer, sizeof buffer)) v = buffer;
    };
    static const std::vector<const char*> ticks{"tick.0", "tick.1", "tick.2", "tick.3"};
    static const std::vector<const char*> positions{"pos.0", "pos.1", "pos.2", "pos.3", "pos.4"};
    static const std::vector<const char*> orientations{"orient.0", "orient.1", "orient.2", "orient.3", "orient.4", "orient.5"};

    int32_t c = panel_.command;
    if (c == api::kCommandOtherSize || c == api::kCommandOtherWidth) {
        bool size = c == api::kCommandOtherSize;
        ImGui::TextUnformatted(tr(size ? "dialog.otherSize.label" : "dialog.otherWidth.label").c_str());
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(float(120 * scale_));
        ImGui::InputDouble("##value", &panel_.number, 0, 0, size ? "%.0f" : "%.2f");
        return;
    }
    if (c == 2011) {
        DocumentSettings& s = panel_.settings;
        combo("p.printOrder", s.printOrder, {"p.byRow", "p.byColumn"}, range(0, 2));
        check("p.changeAlert", s.changeAlert);
        check("p.saveAlert", s.saveAlert);
        ImGui::SeparatorText(tr("p.docSize").c_str());
        number("p.width", s.width, "%.0f");
        number("p.height", s.height, "%.0f");
        return;
    }
    if (c == 6001 || c == 4002 || c == 1010) {
        auto& tables = panel_.tables;
        if (panel_.table >= tables.size()) panel_.table = 0;
        ImGui::SetNextItemWidth(field * 1.6f);
        if (ImGui::BeginCombo(label("db.table", "table").c_str(), tables[panel_.table].name.c_str())) {
            for (size_t i = 0; i < tables.size(); ++i)
                if (ImGui::Selectable((tables[i].name + "###t" + std::to_string(i)).c_str(), i == panel_.table)) {
                    panel_.table = i;
                    panel_.field = 0;
                    panel_.categoryField = panel_.seriesField = panel_.valuesField = 0;
                    panel_.valuesFields.clear();
                }
            ImGui::EndCombo();
        }
        const auto& fields = tables[panel_.table].fields;
        if (c == 6001) {
            // Fields, pictures excepted (a reference shows text).
            if (ImGui::BeginListBox(label("db.field", "fields").c_str(), ImVec2(field * 1.6f, float(160 * scale_)))) {
                for (size_t i = 0; i < fields.size(); ++i) {
                    if (fields[i].kind == 3) continue;
                    if (ImGui::Selectable((fields[i].name + "###f" + std::to_string(i)).c_str(), i == panel_.field))
                        panel_.field = i;
                }
                ImGui::EndListBox();
            }
            if (panel_.field < fields.size() && fields[panel_.field].kind == 3) panel_.field = fields.size();
        } else if (c == 1010) {
            ImGui::TextWrapped("%s", tr("pm.note").c_str());
        } else {
            // New chart: type, then which fields give categories, series and values.
            static const std::vector<int32_t> types{12001, 12002, 12003, 12004, 12005, 12007, 12008, 12009, 12010, 12011,
                                                    12012, 12013, 12014, 13001, 13002, 13003, 13004, 13005, 13006};
            auto typeName = [&](int32_t command) {
                static const char* const keys2[] = {"type.area", "type.column", "type.line", "type.scatter", "type.pie",
                                                    "type.picture", "type.polar", "type.xy", "type.bubble",
                                                    "type.waterfall", "type.stock", "type.histogram", "type.boxplot",
                                                    "type.heatmap"};
                static const char* const keys3[] = {"type.column", "type.line", "type.area", "type.surface",
                                                    "type.triangle", "type.spike"};
                return command < 13000 ? tr(keys2[command - 12001]) : tr("type.3d") + " " + tr(keys3[command - 13001]);
            };
            auto typeOf = [](int32_t command) {
                static const int32_t types2[] = {kArea,   kColumn,    kLine,  kScatter,   kPie,    kPictureChart, kPolar,
                                                 kXY,     kBubble,    kWaterfall, kStock, kHistogram, kBoxPlot, kHeatMap};
                return command < 13000 ? types2[command - 12001] : 100 + (command - 13001);
            };
            int32_t shown = types[0];
            for (int32_t t : types)
                if (typeOf(t) == panel_.chartType) shown = t;
            ImGui::SetNextItemWidth(field * 1.6f);
            if (ImGui::BeginCombo(label("nc.type", "type").c_str(), typeName(shown).c_str())) {
                for (int32_t t : types)
                    if (ImGui::Selectable((typeName(t) + "###c" + std::to_string(t)).c_str(), t == shown)) panel_.chartType = typeOf(t);
                ImGui::EndCombo();
            }
            auto fieldCombo = [&](const char* key, int32_t& number, bool numeric) {
                std::string name = "-";
                for (const auto& f : fields)
                    if (f.number == number) name = f.name;
                ImGui::SetNextItemWidth(field * 1.6f);
                if (ImGui::BeginCombo(label(key, key).c_str(), name.c_str())) {
                    for (const auto& f : fields) {
                        if (f.kind == 3 || (numeric && !api::isNumericField(f.kind))) continue;
                        if (ImGui::Selectable((f.name + "###" + std::to_string(f.number)).c_str(), f.number == number))
                            number = f.number;
                    }
                    ImGui::EndCombo();
                }
            };
            fieldCombo("nc.category", panel_.categoryField, false);
            checkBool("nc.group", panel_.group);
            ImGui::SeparatorText(tr("nc.series").c_str());
            ImGui::RadioButton(label("nc.fromFields", "fromFields").c_str(), &panel_.dataMode, 0);
            ImGui::RadioButton(label("nc.fromField", "fromField").c_str(), &panel_.dataMode, 1);
            if (panel_.dataMode == 0) {
                ImGui::TextUnformatted(tr("nc.valuesFields").c_str());
                for (const auto& f : fields) {
                    if (!api::isNumericField(f.kind)) continue;
                    auto at = std::find(panel_.valuesFields.begin(), panel_.valuesFields.end(), f.number);
                    bool on = at != panel_.valuesFields.end();
                    if (ImGui::Checkbox((f.name + "###v" + std::to_string(f.number)).c_str(), &on)) {
                        if (on) panel_.valuesFields.push_back(f.number);
                        else panel_.valuesFields.erase(at);
                    }
                }
            } else {
                fieldCombo("nc.seriesField", panel_.seriesField, false);
                fieldCombo("nc.values", panel_.valuesField, true);
            }
            ImGui::TextDisabled("%s", tr("nc.selection").c_str());
        }
        return;
    }
    if (c == 6002) {
        static const std::vector<std::string> presets{"", "###,##0", "###,##0.00", "$###,##0.00", "0%", "#.#",
                                                      "##/##/##", "##/##/####", "ISO", "Month"};
        bool known = std::find(presets.begin(), presets.end(), panel_.format) != presets.end();
        ImGui::SetNextItemWidth(field * 1.6f);
        if (ImGui::BeginCombo(label("db.preset", "preset").c_str(), known ? (panel_.format.empty() ? "-" : panel_.format.c_str())
                                                                         : tr("db.custom").c_str())) {
            for (size_t i = 0; i < presets.size(); ++i)
                if (ImGui::Selectable(((presets[i].empty() ? std::string("-") : presets[i]) + "###p" + std::to_string(i)).c_str(),
                                      presets[i] == panel_.format))
                    panel_.format = presets[i];
            ImGui::EndCombo();
        }
        text("cmd.6002", panel_.format);
        return;
    }
    if (c == 24006) {
        combo("al.horizontal", panel_.alignH, {"o.none", "al.left", "al.centers", "al.right"}, range(0, 4));
        combo("al.vertical", panel_.alignV, {"o.none", "al.top", "al.centers", "al.bottom"}, range(0, 4));
        return;
    }
    ChartSpec& chart = panel_.chart;
    if (c == 4010) {
        std::vector<int32_t>& o = panel_.options;
        auto edit = [&](const OptionSpec& spec) {
            int32_t& v = o[spec.element - 1];
            if (spec.bit) {
                int32_t on = (v & spec.bit) ? 1 : 0;
                check(spec.label, on);
                v = on ? (v | spec.bit) : (v & ~spec.bit);
            } else if (!spec.choices.empty()) combo(spec.label, v, spec.choices, range(0, spec.choices.size()));
            else if (spec.lo == 0 && spec.hi == 1) check(spec.label, v);
            else integer(spec.label, v, spec.lo, spec.hi);
        };
        auto legacy = legacyOptions(chart.type);
        if (legacy.empty()) ImGui::TextDisabled("%s", tr("o.noOptions").c_str());
        for (const auto& spec : legacy) edit(spec);
        ImGui::SeparatorText(tr("o.more").c_str());
        for (const auto& spec : extensionOptions(chart.type, o[24])) edit(spec);
        // Series on the second values axis (30) and, in a column chart, drawn as lines (31).
        bool second = chart.type == kArea || chart.type == kColumn || chart.type == kLine || chart.type == kScatter;
        int32_t count = std::min<int32_t>(chart.data.seriesCount(), 31);
        if (second && count > 1 && ImGui::BeginTable("##series", chart.type == kColumn ? 3 : 2)) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", tr("o.series").c_str());
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", tr("o.secondAxis").c_str());
            if (chart.type == kColumn) {
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", tr("o.asLine").c_str());
            }
            for (int32_t s = 0; s < count; ++s) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(chart.data.series[size_t(s)].c_str());
                for (size_t element : {size_t(30), size_t(31)}) {
                    if (element == 31 && chart.type != kColumn) continue;
                    ImGui::TableNextColumn();
                    bool on = (o[element - 1] >> s) & 1;
                    if (ImGui::Checkbox(("##" + std::to_string(element) + "." + std::to_string(s)).c_str(), &on))
                        o[element - 1] = on ? (o[element - 1] | (1 << s)) : (o[element - 1] & ~(1 << s));
                }
            }
            ImGui::EndTable();
        }
        return;
    }
    if (c >= 14001 && c <= 14003) {
        AxisSpec& a = chart.axes[panel_.axis];
        // A numeric scale: the values axis, or the category axis of an XY chart.
        if (panel_.axis == 2 || (panel_.axis == 0 && chart.type == kXY)) {
            ImGui::SeparatorText(tr("a.scale").c_str());
            auto limit = [&](const char* key, bool& automatic, double& value) {
                ImGui::PushID(key);
                ImGui::Checkbox((tr("a.auto") + "###auto").c_str(), &automatic);
                ImGui::SameLine();
                ImGui::BeginDisabled(automatic);
                number(key, value, "%g");
                ImGui::EndDisabled();
                ImGui::PopID();
            };
            limit("a.minimum", a.scale.minAuto, a.scale.minimum);
            limit("a.maximum", a.scale.maxAuto, a.scale.maximum);
            limit("a.major", a.scale.majorAuto, a.scale.major);
            limit("a.minor", a.scale.minorAuto, a.scale.minor);
        }
        ImGui::SeparatorText(tr("menu.axis").c_str());
        combo("a.majorTick", a.majorTick, ticks, range(0, 4));
        combo("a.minorTick", a.minorTick, ticks, range(0, 4));
        check("a.reverse", a.reverse);
        checkBool("a.majorGrid", a.majorGrid);
        checkBool("a.minorGrid", a.minorGrid);
        ImGui::SeparatorText(tr("a.labels").c_str());
        combo("a.position", a.labelPosition, positions, range(0, 5));
        combo("a.orientation", a.labelOrientation, orientations, range(0, 6));
        text("a.format", a.labelFormat);
        return;
    }
    if (c >= 16001 && c <= 16003) {
        AxisSpec& a = chart.axes[panel_.axis];
        text("t.text", a.title);
        combo("a.position", a.titlePosition, positions, range(0, 5));
        combo("a.orientation", a.titleOrientation, orientations, range(0, 4));
        return;
    }
    if (c == 4007) {
        LegendSpec& l = chart.legend;
        check("l.show", l.display);
        ImGui::BeginDisabled(!l.display);
        check("l.vertical", l.orientation);
        check("l.reverseOrder", l.reverseOrder);
        check("l.reverseKey", l.reverseKey);
        combo("l.location", l.location, {"loc.0", "loc.1", "loc.2", "loc.3", "loc.4", "loc.5", "loc.6", "loc.7", "loc.8"},
              range(0, 9));
        if (l.location == 0) {
            ImGui::SetNextItemWidth(field);
            int offset[2] = {l.hOffset, l.vOffset};
            if (ImGui::InputInt2(label("l.offset", "l.offset").c_str(), offset)) l.hOffset = offset[0], l.vOffset = offset[1];
        }
        ImGui::EndDisabled();
        return;
    }
    if (c == 4009) {
        ValueLabelSpec& v = chart.values;
        combo("a.position", v.position,
              {"vpos.0", "vpos.1", "vpos.2", "vpos.3", "vpos.4", "vpos.5", "vpos.6", "vpos.8", "vpos.9", "vpos.10"},
              {0, 1, 2, 3, 4, 5, 6, 8, 9, 10});
        ImGui::BeginDisabled(v.position == 0);
        combo("v.show", v.display, {"vdisp.1", "vdisp.2", "vdisp.3", "vdisp.4", "vdisp.5"}, range(1, 5));
        combo("a.orientation", v.orientation, {"vorient.0", "vorient.1", "vorient.2", "vorient.3"}, range(0, 4));
        text("a.format", v.format);
        ImGui::EndDisabled();
        return;
    }
    if (c == 4017) {
        TipsSpec& t = chart.tips;
        combo("tip.status", t.status, {"tipst.0", "tipst.1", "tipst.2"}, range(0, 3));
        ImGui::BeginDisabled(t.status == 0);
        ImGui::TextUnformatted(tr("tip.axes").c_str());
        for (auto [bit, key] : {std::pair<int32_t, const char*>{1, "axis.category"}, {2, "axis.series"}, {4, "axis.values"}}) {
            ImGui::SameLine();
            bool on = (t.axis & bit) != 0;
            if (ImGui::Checkbox(label(key, key).c_str(), &on)) t.axis = on ? (t.axis | bit) : (t.axis & ~bit);
        }
        combo("tip.contents", t.contents, {"tipc.0", "tipc.1", "tipc.2"}, range(0, 3));
        text("a.format", t.format);
        if (chart.type == kXY) text("tip.formatX", t.formatX);
        text("tip.method", t.method);
        ImGui::EndDisabled();
        return;
    }
    if (c == 4012) {
        ImGui::SetNextItemWidth(field);
        ImGui::SliderScalar(label("view.rotation", "rotation").c_str(), ImGuiDataType_Double, &chart.rotation,
                            &kZero, &kFullTurn, "%.0f");
        ImGui::SetNextItemWidth(field);
        ImGui::SliderScalar(label("view.elevation", "elevation").c_str(), ImGuiDataType_Double, &chart.elevation,
                            &kZero, &kNinety, "%.0f");
        return;
    }
}

}  // namespace ct::ui

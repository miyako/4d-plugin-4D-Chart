// CT command handlers: parameter marshalling around the compatibility layer (core/Api).
#include "Commands.h"

#include "Host.h"
#include "Plugin.h"

#include "core/Color.h"
#include "core/Format.h"
#include "core/Strings.h"
#include "ui/Editor.h"
#include "render/SkiaRenderer.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <memory>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>

namespace ct::plugin {

namespace {

using P = PA_PluginParameters;

// Returns kUndefined-filled outputs for failed GET commands.
constexpr int32_t U = kUndefined;

int32_t chartOf(Document& d, int32_t id, ChartSpec*& c) {
    Object* o;
    int32_t err = api::chartObject(d, id, o);
    c = err ? nullptr : o->chart.get();
    return err;
}

// Runs fn on a chart of an area. Errors are reported.
void onChart(P p, const std::function<int32_t(Document&, Object&)>& fn) {
    int32_t err = withDocument(argL(p, 1), [&](Document& d) {
        Object* o;
        if (int32_t e = api::chartObject(d, argL(p, 2), o)) return e;
        int32_t r = fn(d, *o);
        d.touch();
        return r;
    });
    reportError(err);
}

std::filesystem::path fsPath(const std::string& utf8Path) {
    std::string native = host::nativePath(utf8Path);
    return std::filesystem::path(std::u8string(native.begin(), native.end()));
}

bool readFile(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream in(fsPath(path), std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

bool writeFile(const std::string& path, const std::vector<uint8_t>& data) {
    std::ofstream out(fsPath(path), std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
    return bool(out);
}

// Builds a document holding the objects in scope (-2 whole document with settings).
int32_t scopedDocument(Document& d, int32_t scope, Document& out, Rect& area) {
    if (scope == -2 || scope == -1) {
        out = d;
        out.clearHistory();
        if (scope == -1) out.settings = DocumentSettings{};
        std::vector<Object*> all;
        for (auto& o : d.objects) all.push_back(&o);
        area = all.empty() ? Rect{0, 0, d.settings.width, d.settings.height} : d.bounds(all);
        return kOK;
    }
    int32_t err;
    auto list = d.resolve(scope, err);
    if (err) return err;
    out = Document{};
    out.settings = d.settings;
    for (auto* o : list) {
        Object copy = *o;
        copy.selected = false;
        out.add(std::move(copy));
    }
    area = d.bounds(list);
    return kOK;
}

// `language` is the source area's (i18n::languageFor): a scoped document may not keep its settings.
int32_t renderDocument(Document& doc, const Rect& area, ExportFormat format, bool embed, std::vector<uint8_t>& out,
                       int32_t language, double scale = 2.0) {
    RenderOptions render;
    render.language = language;
    Scene scene;
    buildDocumentScene(doc, scene, sharedMeasurer(), render);
    ExportOptions options;
    options.scale = scale;
    options.embedDocument = embed;
    Rect r = area.normalized();
    if (r.empty()) r = {0, 0, 1, 1};
    return exportScene(scene, r, format, options, embed ? doc.serialize() : std::string(), out) ? kOK : kErrPicture;
}

int32_t loadDocumentBytes(Document& d, const std::vector<uint8_t>& bytes, bool append) {
    std::string text;
    Document loaded;
    int32_t err = kErrFileType;
    if (!bytes.empty() && bytes[0] == '{') {
        err = loaded.deserialize(std::string(bytes.begin(), bytes.end()));
    } else if (extractEmbeddedDocument(bytes, text)) {
        err = loaded.deserialize(text);
    }
    if (err) return err;
    if (append) return api::areaToArea(loaded, d, 2);
    DocumentSettings keep = d.settings;
    d.objects = std::move(loaded.objects);
    d.nextId = loaded.nextId;
    d.settings = loaded.settings;
    (void)keep;
    d.editing = 0;
    d.touch();
    return kOK;
}

std::string fieldText(short table, short field, const std::string& format, double* number, int* kindOut) {
    PA_FieldKind kind = eFK_InvalidFieldKind;
    short len = 0;
    char indexed = 0;
    PA_long32 attributes = 0;
    PA_GetFieldProperties(table, field, &kind, &len, &indexed, &attributes);
    if (kindOut) *kindOut = int(kind);
    switch (kind) {
        case eFK_AlphaField:
        case eFK_TextField: {
            PA_Unistring u = PA_GetStringField(table, field);
            std::string s = utf8(PA_GetUnistring(&u), PA_GetUnistringLength(&u));
            PA_DisposeUnistring(&u);
            return s;
        }
        case eFK_RealField:
        case eFK_FloatField:
        case eFK_Long8: {
            double v = PA_GetRealField(table, field);
            if (number) *number = v;
            return formatNumber(v, format);
        }
        case eFK_IntegerField: {
            double v = PA_GetIntegerField(table, field);
            if (number) *number = v;
            return formatNumber(v, format);
        }
        case eFK_LongintField: {
            double v = PA_GetLongintField(table, field);
            if (number) *number = v;
            return formatNumber(v, format);
        }
        case eFK_TimeField: {
            double v = PA_GetTimeField(table, field);
            if (number) *number = v;
            return formatNumber(v, format);
        }
        case eFK_BooleanField: {
            bool b = PA_GetBooleanField(table, field) != 0;
            if (number) *number = b ? 1 : 0;
            return b ? "True" : "False";
        }
        case eFK_DateField: {
            short dd = 0, mm = 0, yy = 0;
            PA_GetDateField(table, field, &dd, &mm, &yy);
            double day = (dd || mm || yy) ? double(dayNumber(yy, mm, dd)) : 0;
            if (number) *number = day;
            return formatDate(day, format.empty() ? "" : format);
        }
        default: return {};
    }
}

std::string fieldName(short table, short field) {
    PA_Unichar name[256] = {0};
    PA_GetFieldName(table, field, name);
    PA_long32 n = 0;
    while (n < 255 && name[n]) ++n;
    return utf8(name, n);
}

bool validField(short table, short field) {
    if (table < 1 || table > PA_CountTables()) return false;
    return field >= 1 && field <= PA_CountFields(table);
}

// Reads the current selection of `table` into chart data.
int32_t dataFromSelection(const ChartSource& src, ChartData& data) {
    short table = short(src.table);
    if (table < 1 || table > PA_CountTables()) return kErrTable;
    if (!validField(table, short(src.categoryField))) return kErrField;
    PA_long32 n = PA_RecordsInSelection(table);
    if (n <= 0) return kErrNoRecords;
    std::vector<int32_t> valueFields = src.kind == 1 ? src.valuesFields : std::vector<int32_t>{src.valuesField};
    for (int32_t f : valueFields)
        if (!validField(table, short(f))) return kErrField;
    if (src.kind == 2 && !validField(table, short(src.seriesField))) return kErrField;
    int catKind = -1;
    std::map<std::string, int32_t> catIndex, serIndex;
    std::vector<std::string> categories, series;
    std::vector<double> catValues;
    struct Cell { int32_t c, s; double v; };
    std::vector<Cell> cells;
    if (src.kind == 1)
        for (int32_t f : valueFields) {
            serIndex[fieldName(table, short(f))] = int32_t(series.size());
            series.push_back(fieldName(table, short(f)));
        }
    // Keep the caller's current record (PA_SelectedRecordNumber is 0-based, the goto 1-based).
    PA_long32 current = PA_SelectedRecordNumber(table);
    struct RestoreRecord {
        short table;
        PA_long32 current, count;
        ~RestoreRecord() {
            if (current >= 0 && current < count) PA_GotoSelectedRecord(table, current + 1);
        }
    } restoreRecord{table, current, n};
    for (PA_long32 r = 1; r <= n; ++r) {
        PA_GotoSelectedRecord(table, r);
        double cnum = 0;
        std::string cat = fieldText(table, short(src.categoryField), "", &cnum, &catKind);
        int32_t ci;
        auto it = catIndex.find(cat);
        if (src.groupCategory && it != catIndex.end()) {
            ci = it->second;
        } else {
            ci = int32_t(categories.size());
            catIndex[cat] = ci;
            categories.push_back(cat);
            catValues.push_back(cnum);
        }
        if (src.kind == 1) {
            for (size_t k = 0; k < valueFields.size(); ++k) {
                double v = 0;
                fieldText(table, short(valueFields[k]), "", &v, nullptr);
                cells.push_back({ci, int32_t(k), v});
            }
        } else {
            double v = 0, snum = 0;
            std::string ser = fieldText(table, short(src.seriesField), "", &snum, nullptr);
            fieldText(table, short(src.valuesField), "", &v, nullptr);
            int32_t si;
            auto st = serIndex.find(ser);
            if (st != serIndex.end() && (src.groupSeries || true)) {
                si = st->second;
            } else {
                si = int32_t(series.size());
                serIndex[ser] = si;
                series.push_back(ser);
            }
            cells.push_back({ci, si, v});
        }
    }
    if (categories.size() > size_t(kMaxCategories)) return kErrManyCategories;
    if (series.size() > size_t(kMaxSeries)) return kErrManySeries;
    data = ChartData{};
    data.categories = categories;
    if (catKind == eFK_DateField) data.categoryKind = ChartData::Kind::Date;
    else if (catKind == eFK_RealField || catKind == eFK_IntegerField || catKind == eFK_LongintField ||
             catKind == eFK_FloatField || catKind == eFK_Long8)
        data.categoryKind = ChartData::Kind::Number;
    if (data.categoryKind != ChartData::Kind::Text) data.categoryValues = catValues;
    data.series = series;
    data.values.assign(categories.size() * series.size(), 0);
    data.present.assign(data.values.size(), 0);
    for (const auto& cell : cells) {
        size_t i = size_t(cell.s) * categories.size() + size_t(cell.c);
        data.values[i] += cell.v;
        data.present[i] = 1;
    }
    return kOK;
}

// =============================================================================================
// Area Control

int32_t printAreaImpl(int32_t areaRef, bool cancellable, bool dialog);
int32_t pageSetupImpl(int32_t areaRef);
void refreshReferencesImpl(int32_t areaRef);

void CT_DO_COMMAND(P p) {
    int32_t command = argL(p, 2);
    if (ui::Editor::hasPanel(command)) {
        // A dialog drawn in the area: only for an area on screen, not from a preemptive process.
        if (!inCooperativeProcess()) return reportError(kErrItemDisabled);
        return reportError(openAreaPanel(argL(p, 1), command));
    }
    if (command == api::kCommandFullWindow) return reportError(goToFullWindow(argL(p, 1)));
    if (api::isFileCommand(command)) return reportError(fileCommand(argL(p, 1), command));
    if (command == api::kCommandSaveTemplate) {
        if (!inCooperativeProcess()) return reportError(kErrItemDisabled);
        bool available = false;
        int32_t err = withArea(argL(p, 1), [&](api::Area& a) {
            available = api::menuStatus(a, command).available;
            return kOK;
        });
        if (err) return reportError(err);
        if (!available) return reportError(kErrItemDisabled);
        return reportError(saveTemplate(argL(p, 1), areaName(argL(p, 1))));
    }
    if (command == api::kCommandPrint || command == api::kCommandPageSetup) {
        if (!inCooperativeProcess()) return reportError(kErrItemDisabled);  // dialogs and printing are UI, not preemptive
        bool available = false;
        int32_t err = withArea(argL(p, 1), [&](api::Area& a) {
            available = api::menuStatus(a, command).available;
            return kOK;
        });
        if (err) return reportError(err);
        if (!available) return reportError(kErrItemDisabled);
        if (command == api::kCommandPageSetup) return reportError(pageSetupImpl(argL(p, 1)));
        return reportError(printAreaImpl(argL(p, 1), true, true));
    }
    int32_t err = withArea(argL(p, 1), [&](api::Area& a) { return api::doCommand(a, command); });
    if (!err && (command == api::kCommandShowValues || command == 6003)) refreshReferencesImpl(argL(p, 1));
    reportError(err);
}

void CT_MENU_STATUS(P p) {
    api::MenuItem m;
    int32_t err = withArea(argL(p, 1), [&](api::Area& a) {
        m = api::menuStatus(a, argL(p, 3));
        return kOK;
    });
    outL(p, 2, m.checked ? 1 : 0);
    outL(p, 4, m.available ? 1 : 0);
    outT(p, 5, m.name);
    reportError(err);
}

void CT_ON_ERROR(P p) {
    setErrorMethod(argT(p, 1));
    api::setError(currentProcess(), 0);
}

void CT_ON_EVENT(P p) {
    setEventMethod(argT(p, 1));
    api::setError(currentProcess(), 0);
}

void CT_ON_MENU(P p) {
    std::string method = argT(p, 2);
    reportError(withArea(argL(p, 1), [&](api::Area& a) {
        a.menuMethod = method;
        return kOK;
    }));
}

void CT_Error(P p) {
    int32_t code = api::lastError(currentProcess());
    outT(p, 1, api::errorMessage(code));
    PA_ReturnLong(p, code);
}

void CT_EVENT_FILTER(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        d.settings.eventFilter = argL(p, 2);
        return kOK;
    }));
}

void CT_EXPERT_COMMAND(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        int32_t command = argL(p, 2), status = argL(p, 3);
        if (status) d.settings.expertDisabled.insert(command);
        else d.settings.expertDisabled.erase(command);
        return kOK;
    }));
}

void CT_EXPERT_MODE(P p) {
    int32_t mode = argL(p, 2);
    int32_t current = 0;
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        if (mode == -1) current = d.settings.expertMode;
        else d.settings.expertMode = mode ? 1 : 0;
        d.touch();
        return kOK;
    }));
    if (mode == -1) outL(p, 2, current);
}

void CT_Last_event(P p) {
    int32_t event = 0;
    reportError(withArea(argL(p, 1), [&](api::Area& a) {
        event = a.lastEvent;
        return kOK;
    }));
    PA_ReturnLong(p, event);
}

void CT_SET_ENTERABLE(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        d.settings.enterable = argL(p, 2) ? 1 : 0;
        d.settings.buttonMode = argL(p, 3);
        d.touch();
        return kOK;
    }));
}

bool validDisplayItem(int32_t item) { return item == 1 || item == 2 || item == 3 || item == 6 || item == 9; }

void CT_Get_display(P p) {
    int32_t value = 0;
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        int32_t item = argL(p, 2);
        if (!validDisplayItem(item)) return int32_t(kErrDisplayItem);
        value = d.settings.display[item] ? 1 : 0;
        return int32_t(kOK);
    }));
    PA_ReturnLong(p, value);
}

void CT_SET_DISPLAY(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        int32_t item = argL(p, 2), code = argL(p, 3);
        if (!validDisplayItem(item)) return int32_t(kErrDisplayItem);
        int32_t& v = d.settings.display[item];
        v = code == 2 ? !v : (code ? 1 : 0);
        d.touch();
        return int32_t(kOK);
    }));
}

void CT_GET_DOCUMENT_SIZE(P p) {
    double w = U, h = U;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) {
        w = d.settings.width;
        h = d.settings.height;
        return kOK;
    });
    outR(p, 2, w);
    outR(p, 3, h);
    reportError(err);
}

void CT_SET_DOCUMENT_SIZE(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        double w = argR(p, 2), h = argR(p, 3);
        if ((w != -1 && (w <= 0 || w > kMaxDocumentSize)) || (h != -1 && (h <= 0 || h > kMaxDocumentSize)))
            return int32_t(kErrObjectSize);
        if (w != -1) d.settings.width = w;
        if (h != -1) d.settings.height = h;
        d.touch();
        return int32_t(kOK);
    }));
}

void CT_GET_PROPERTIES(P p) {
    DocumentSettings s;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) {
        s = d.settings;
        return kOK;
    });
    outL(p, 2, err ? U : s.printOrder);
    outL(p, 3, err ? U : s.changeAlert);
    outL(p, 4, err ? U : s.hotlinkType);
    outL(p, 5, err ? U : s.saveAlert);
    reportError(err);
}

void CT_SET_PROPERTIES(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        if (argL(p, 2) != -1) d.settings.printOrder = argL(p, 2);
        if (argL(p, 3) != -1) d.settings.changeAlert = argL(p, 3);
        if (argL(p, 5) != -1) d.settings.saveAlert = argL(p, 5);
        return kOK;
    }));
}

// Properties 0 and 1 (client/server templates, 2004 reference) and 100, the interface language
// (an extension: 0 follows 4D, 1 English, 2 Japanese, 3 French, 4 German, 5 Spanish).
bool validAreaProperty(int32_t prop) { return prop == 0 || prop == 1 || prop == i18n::kLanguageProperty; }

// Unset template properties (0 saving, 1 loading) mean the server, the default the 2004
// reference states ("By default, the templates are saved and read on the server machine").
int32_t areaPropertyValue(const Document& d, int32_t prop) {
    auto it = d.settings.areaProperties.find(prop);
    if (it != d.settings.areaProperties.end()) return it->second;
    return (prop == 0 || prop == 1) ? 1 : 0;
}

void CT_GET_AREA_PROPERTY(P p) {
    int32_t value = U;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) {
        int32_t prop = argL(p, 2);
        if (!validAreaProperty(prop)) return int32_t(kErrScope);
        value = areaPropertyValue(d, prop);
        return int32_t(kOK);
    });
    outL(p, 3, value);
    reportError(err);
}

void CT_SET_AREA_PROPERTY(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        int32_t prop = argL(p, 2), value = argL(p, 3);
        if (!validAreaProperty(prop)) return int32_t(kErrScope);
        if (prop == i18n::kLanguageProperty && (value < i18n::kFollow4D || value > i18n::kSpanish))
            return int32_t(kErrNoAttribute);
        d.settings.areaProperties[prop] = value;
        d.touch();  // the interface redraws in the new language
        return int32_t(kOK);
    }));
}

// =============================================================================================
// Objects

Rect argRect(P p, short first) { return {argR(p, first), argR(p, short(first + 1)), argR(p, short(first + 2)), argR(p, short(first + 3))}; }

void returnId(P p, int32_t err, ObjectId id) {
    PA_ReturnLong(p, err ? U : id);
    reportError(err);
}

void CT_Draw_text(P p) {
    ObjectId id = 0;
    std::string text = argT(p, 6);
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::drawText(d, argRect(p, 2), text, id); });
    returnId(p, err, id);
}

void CT_Draw_line(P p) {
    ObjectId id = 0;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::drawLine(d, argRect(p, 2), argL(p, 6), id); });
    returnId(p, err, id);
}

void CT_Draw_rectangle(P p) {
    ObjectId id = 0;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::drawRectangle(d, argRect(p, 2), argR(p, 6), id); });
    returnId(p, err, id);
}

void CT_Draw_oval(P p) {
    ObjectId id = 0;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::drawOval(d, argRect(p, 2), id); });
    returnId(p, err, id);
}

void CT_Array_to_polygon(P p) {
    ObjectId id = 0;
    ArrayValues h, v;
    int32_t err = kErrArrayType;
    if (argArray(p, 2, h) && argArray(p, 3, v) && h.kind == ArrayValues::Kind::Number && v.kind == ArrayValues::Kind::Number)
        err = withDocument(argL(p, 1), [&](Document& d) { return api::drawPolygon(d, h.numbers, v.numbers, id); });
    returnId(p, err, id);
}

bool decodablePicture(PA_Picture pict, std::vector<uint8_t>& bytes, int32_t& w, int32_t& h) {
    if (!pictureBytes(pict, bytes)) return false;
    if (imageDimensions(bytes, w, h)) return true;
    std::vector<uint8_t> png;
    if (normalizeImage(bytes, png) && imageDimensions(png, w, h)) {
        bytes = std::move(png);
        return true;
    }
    return false;
}

void CT_Place_picture(P p) {
    ObjectId id = 0;
    std::vector<uint8_t> bytes;
    int32_t w = 0, h = 0;
    int32_t err = kErrPicture;
    if (decodablePicture(PA_GetPictureParameter(p, 2), bytes, w, h))
        err = withDocument(argL(p, 1), [&](Document& d) { return api::placePicture(d, bytes, w, h, argR(p, 3), argR(p, 4), id); });
    returnId(p, err, id);
}

void CT_Get_ID(P p) {
    ObjectId id = 0;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::getId(d, argL(p, 2), argL(p, 3), id); });
    returnId(p, err, id);
}

void CT_Get_object_type(P p) {
    int32_t type = 0;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::objectType(d, argL(p, 2), type); });
    returnId(p, err, type);
}

void CT_Get_refnum(P p) {
    int32_t r = 0;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::getRefnum(d, argL(p, 2), r); });
    returnId(p, err, r);
}

void CT_SET_REFNUM(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::setRefnum(d, argL(p, 2), argL(p, 3)); }));
}

void CT_GET_BOUNDARY(P p) {
    Rect r{double(U), double(U), double(U), double(U)};
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::boundary(d, argL(p, 2), r); });
    outR(p, 3, r.l);
    outR(p, 4, r.t);
    outR(p, 5, r.r);
    outR(p, 6, r.b);
    reportError(err);
}

void CT_GET_TEXT_ATTRIBUTES(P p) {
    TextStyle s;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::getText(d, argL(p, 2), s); });
    if (err) s = {U, U, U, U, U};
    outL(p, 3, s.font);
    outL(p, 4, s.size);
    outL(p, 5, s.style);
    outL(p, 6, s.color);
    outL(p, 7, s.justification);
    reportError(err);
}

void CT_SET_TEXT_ATTRIBUTES(P p) {
    TextStyle s{argL(p, 3), argL(p, 4), argL(p, 5), argL(p, 6), argL(p, 7)};
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::setText(d, argL(p, 2), s); }));
}

void CT_GET_LINE_ATTRIBUTES(P p) {
    LineStyle s;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::getLine(d, argL(p, 2), s); });
    if (err) s = {U, U, double(U)};
    outL(p, 3, s.pattern);
    outL(p, 4, s.color);
    outR(p, 5, s.width);
    reportError(err);
}

void CT_SET_LINE_ATTRIBUTES(P p) {
    LineStyle s{argL(p, 3), argL(p, 4), argR(p, 5)};
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::setLine(d, argL(p, 2), s); }));
}

void CT_GET_FILL_ATTRIBUTES(P p) {
    FillStyle s;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::getFill(d, argL(p, 2), s); });
    if (err) s = {U, U};
    outL(p, 3, s.pattern);
    outL(p, 4, s.color);
    reportError(err);
}

void CT_SET_FILL_ATTRIBUTES(P p) {
    FillStyle s{argL(p, 3), argL(p, 4)};
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::setFill(d, argL(p, 2), s); }));
}

void CT_SELECT(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::select(d, argL(p, 2), argL(p, 3)); }));
}

void CT_MOVE(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::move(d, argL(p, 2), argR(p, 3), argR(p, 4)); }));
}

void CT_SIZE(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::size(d, argL(p, 2), argR(p, 3), argR(p, 4)); }));
}

void CT_Count(P p) {
    int32_t n = 0;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::count(d, argL(p, 2), n); });
    returnId(p, err, n);
}

void CT_ALIGN(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::align(d, argL(p, 2), argL(p, 3), argL(p, 4)); }));
}

void CT_GET_HIGHLIGHT(P p) {
    int32_t first = U, last = U;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return api::getHighlight(d, first, last); });
    outL(p, 2, first);
    outL(p, 3, last);
    reportError(err);
}

void CT_SET_HIGHLIGHT(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::setHighlight(d, argL(p, 2), argL(p, 3), argL(p, 4)); }));
}

std::string tableName(short table) {
    PA_Unichar name[256] = {0};
    PA_GetTableName(table, name);
    size_t n = 0;
    while (n < 255 && name[n]) ++n;
    return utf8(name, n);
}

// Runs a project method and formats its result (CT INSERT EXPRESSION).
std::string evaluateExpression(const std::string& expression, const std::string& format) {
    std::string text = expression;
    std::u16string name = utf16(expression);
    PA_long32 id = PA_GetMethodID(reinterpret_cast<PA_Unichar*>(const_cast<char16_t*>(name.c_str())));
    if (id <= 0) return text;
    PA_Variable result = PA_ExecuteMethodByID(id, nullptr, 0);
    switch (PA_GetVariableKind(result)) {
        case eVK_Unistring:
        case eVK_Text: {
            PA_Unistring u = PA_GetStringVariable(result);
            text = utf8(PA_GetUnistring(&u), PA_GetUnistringLength(&u));
            break;
        }
        case eVK_Real: text = formatNumber(PA_GetRealVariable(result), format); break;
        case eVK_Longint:
        case eVK_Integer: text = formatNumber(PA_GetLongintVariable(result), format); break;
        case eVK_Boolean: text = PA_GetBooleanVariable(result) ? "True" : "False"; break;
        case eVK_Date: {
            short d = 0, m = 0, y = 0;
            PA_GetDateVariable(result, &d, &m, &y);
            text = formatDate(double(dayNumber(y, m, d)), format);
            break;
        }
        default: break;
    }
    PA_ClearVariable(&result);
    return text;
}

// The current value of a reference. Calls 4D: only from a 4D process on the main thread.
std::string evaluateReference(const Reference& r) {
    if (r.kind == Reference::Kind::Expression) return evaluateExpression(r.expression, r.format);
    short table = short(r.table), field = short(r.field);
    if (!validField(table, field)) return std::string();
    return fieldText(table, field, r.format, nullptr, nullptr);
}

void collectReferences(std::vector<Object>& objects, std::vector<Reference*>& out) {
    for (auto& o : objects) {
        for (auto& r : o.references) out.push_back(&r);
        collectReferences(o.children, out);
    }
}

// Re-evaluates every reference of an area's document. 4D is called outside the area lock (an
// expression may itself call CT commands); the values are written back under the lock.
void refreshReferencesImpl(int32_t areaRef) {
    if (!inCooperativeProcess()) return;
    std::vector<Reference> refs;
    withDocument(areaRef, [&](Document& d) {
        std::vector<Reference*> all;
        collectReferences(d.objects, all);
        for (auto* r : all) refs.push_back(*r);
        return kOK;
    });
    if (refs.empty()) return;
    std::vector<std::string> values;
    values.reserve(refs.size());
    for (const auto& r : refs) values.push_back(evaluateReference(r));
    withDocument(areaRef, [&](Document& d) {
        std::vector<Reference*> all;
        collectReferences(d.objects, all);
        if (all.size() != values.size()) return kOK;  // changed meanwhile: keep the old values
        bool changed = false;
        for (size_t i = 0; i < all.size(); ++i) {
            if (all[i]->value != values[i]) {
                all[i]->value = values[i];
                changed = true;
            }
        }
        if (changed) d.touch();
        return kOK;
    });
}

void CT_INSERT_FIELD(P p) {
    short table = short(argL(p, 5)), field = short(argL(p, 6));
    if (table < 1 || table > PA_CountTables()) return reportError(kErrTable);
    if (!validField(table, field)) return reportError(kErrField);
    Reference r;
    r.kind = Reference::Kind::Field;
    r.table = table;
    r.field = field;
    r.format = argT(p, 7);
    r.label = "«[" + tableName(table) + "]" + fieldName(table, field) + "»";
    r.value = evaluateReference(r);
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::insertReference(d, argL(p, 2), argL(p, 3), argL(p, 4), r); }));
}

void CT_INSERT_EXPRESSION(P p) {
    Reference r;
    r.kind = Reference::Kind::Expression;
    r.expression = argT(p, 5);
    r.format = argT(p, 6);
    r.label = "«" + r.expression + "»";
    r.value = evaluateReference(r);
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::insertReference(d, argL(p, 2), argL(p, 3), argL(p, 4), r); }));
}

void CT_SET_LINES_ATTRIBUTES(P p) {
    ArrayValues ids, patterns, colors, widths;
    if (!argArray(p, 2, ids) || !argArray(p, 3, patterns) || !argArray(p, 4, colors) || !argArray(p, 5, widths))
        return reportError(kErrArrayType);
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        for (size_t i = 0; i < ids.numbers.size(); ++i) {
            LineStyle s{i < patterns.numbers.size() ? int32_t(patterns.numbers[i]) : -1,
                        i < colors.numbers.size() ? int32_t(colors.numbers[i]) : -1,
                        i < widths.numbers.size() ? widths.numbers[i] : -1};
            if (int32_t e = api::setLine(d, int32_t(ids.numbers[i]), s)) return e;
        }
        return int32_t(kOK);
    }));
}

void CT_SET_FILLS_ATTRIBUTES(P p) {
    ArrayValues ids, patterns, colors;
    if (!argArray(p, 2, ids) || !argArray(p, 3, patterns) || !argArray(p, 4, colors)) return reportError(kErrArrayType);
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        for (size_t i = 0; i < ids.numbers.size(); ++i) {
            FillStyle s{i < patterns.numbers.size() ? int32_t(patterns.numbers[i]) : -1,
                        i < colors.numbers.size() ? int32_t(colors.numbers[i]) : -1};
            if (int32_t e = api::setFill(d, int32_t(ids.numbers[i]), s)) return e;
        }
        return int32_t(kOK);
    }));
}

// =============================================================================================
// Area

void CT_AREA_TO_AREA(P p) {
    int32_t src = argL(p, 1), dst = argL(p, 2), code = argL(p, 3);
    if (src == dst) return reportError(kErrSameArea);
    Document copy;
    int32_t err = withDocument(src, [&](Document& d) {
        copy = d;
        return kOK;
    });
    if (!err) err = withDocument(dst, [&](Document& d) { return api::areaToArea(copy, d, code); });
    reportError(err);
}

void CT_AREA_TO_FIELD(P p) {
    short table = short(argL(p, 3)), field = short(argL(p, 4));
    int32_t option = argL(p, 5);
    if (table < 1 || table > PA_CountTables()) return reportError(kErrTable);
    if (!validField(table, field)) return reportError(kErrField);
    PA_FieldKind kind = eFK_InvalidFieldKind;
    short len;
    char indexed;
    PA_long32 attr;
    PA_GetFieldProperties(table, field, &kind, &len, &indexed, &attr);
    if (kind != eFK_PictureField) return reportError(kErrFieldType);
    std::vector<uint8_t> png;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) {
        Document scoped;
        Rect area;
        if (int32_t e = scopedDocument(d, argL(p, 2), scoped, area)) return e;
        return renderDocument(scoped, area, ExportFormat::PNG, option != 1, png, i18n::languageFor(d), option == 2 ? 0.25 : 2.0);
    });
    if (!err) {
        PA_Picture pict = makePicture(png);
        PA_SetPictureField(table, field, pict);
        PA_DisposePicture(pict);
    }
    reportError(err);
}

void CT_FIELD_TO_AREA(P p) {
    short table = short(argL(p, 2)), field = short(argL(p, 3));
    if (table < 1 || table > PA_CountTables()) return reportError(kErrTable);
    if (!validField(table, field)) return reportError(kErrField);
    PA_Picture pict = PA_GetPictureField(table, field);
    std::vector<uint8_t> bytes;
    if (!pict || !pictureBytes(pict, bytes)) return reportError(kOK);  // empty field: ignored
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        int32_t e = loadDocumentBytes(d, bytes, false);
        if (e == kErrFileType) {
            int32_t w, h;
            if (!imageDimensions(bytes, w, h)) return int32_t(kErrPicture);
            d.objects.clear();
            ObjectId id;
            return api::placePicture(d, bytes, w, h, 0, 0, id);
        }
        return e;
    }));
}

void CT_Area_to_picture(P p) {
    std::vector<uint8_t> png;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) {
        Document scoped;
        Rect area;
        if (int32_t e = scopedDocument(d, argL(p, 2), scoped, area)) return e;
        return renderDocument(scoped, area, ExportFormat::PNG, true, png, i18n::languageFor(d));
    });
    if (!err) PA_ReturnPicture(p, makePicture(png));
    reportError(err);
}

void CT_PICTURE_TO_AREA(P p) {
    std::vector<uint8_t> bytes;
    PA_Picture pict = PA_GetPictureParameter(p, 2);
    if (!pict || !pictureBytes(pict, bytes)) return reportError(kOK);  // empty picture: ignored
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        int32_t e = loadDocumentBytes(d, bytes, false);
        if (e == kErrFileType) {
            int32_t w, h;
            std::vector<uint8_t> img = bytes;
            if (!imageDimensions(img, w, h)) {
                std::vector<uint8_t> png;
                if (!normalizeImage(img, png) || !imageDimensions(png, w, h)) return int32_t(kErrPicture);
                img = png;
            }
            d.objects.clear();
            ObjectId id;
            return api::placePicture(d, img, w, h, 0, 0, id);
        }
        return e;
    }));
}

void CT_NEW_DOCUMENT(P p) {
    Document defaults = api::Registry::shared().defaults();
    reportError(withDocument(argL(p, 1), [&](Document& d) {
        d.objects.clear();
        d.settings = defaults.settings;
        d.editing = 0;
        d.clearHistory();
        d.touch();
        return kOK;
    }));
}

void CT_OPEN_DOCUMENT(P p) {
    std::string path = argT(p, 2);
    if (path.empty()) return reportError(kErrCanceled);
    std::vector<uint8_t> bytes;
    if (!readFile(path, bytes)) return reportError(kErrFileType);
    reportError(withDocument(argL(p, 1), [&](Document& d) { return loadDocumentBytes(d, bytes, argL(p, 3) == 1); }));
}

// The bytes CT SAVE DOCUMENT writes: type "" / "4DCT" / "JSON" (the native document), "PNG",
// "JPEG", "PDF" or "SVG"; scope as CT SAVE DOCUMENT (0 selected, -1 all).
int32_t encodeDocument(Document& d, std::string type, int32_t scope, std::vector<uint8_t>& out) {
    std::transform(type.begin(), type.end(), type.begin(), [](unsigned char c) { return char(std::toupper(c)); });
    Document scoped;
    Rect area;
    if (int32_t e = scopedDocument(d, scope == 0 && type.empty() ? -2 : scope, scoped, area)) return e;
    if (type.empty() || type == "4DCT" || type == "JSON") {
        std::string s = scoped.serialize();
        out.assign(s.begin(), s.end());
        return int32_t(kOK);
    }
    int32_t language = i18n::languageFor(d);
    if (type == "PNG") return renderDocument(scoped, area, ExportFormat::PNG, true, out, language);
    if (type == "JPEG" || type == "JPG") return renderDocument(scoped, area, ExportFormat::JPEG, false, out, language);
    if (type == "PDF") return renderDocument(scoped, area, ExportFormat::PDF, false, out, language);
    if (type == "SVG") return renderDocument(scoped, area, ExportFormat::SVG, true, out, language);
    return int32_t(kErrFileType);
}

void CT_SAVE_DOCUMENT(P p) {
    std::string path = argT(p, 2), type = argT(p, 3);
    int32_t scope = argL(p, 4);
    if (path.empty()) return reportError(kErrCanceled);
    std::vector<uint8_t> out;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) { return encodeDocument(d, type, scope, out); });
    if (!err && !writeFile(path, out)) err = kErrFileType;
    reportError(err);
}

void CT_New_offscreen_area(P p) {
    int32_t id = api::Registry::shared().create(true);
    PA_ReturnLong(p, id);
    reportError(kOK);
}

void CT_DELETE_OFFSCREEN_AREA(P p) {
    int32_t id = argL(p, 1);
    auto area = api::Registry::shared().get(id);
    if (!area || !area->offscreen) return reportError(kErrArea);
    api::Registry::shared().destroy(id);
    reportError(kOK);
}

void CT_GET_AREA_BOUNDARY(P p) {
    Rect r{double(U), double(U), double(U), double(U)};
    int32_t code = argL(p, 2);
    int32_t err = withArea(argL(p, 1), [&](api::Area& a) {
        if (code == 1 && !a.offscreen && a.viewWidth > 0) r = {0, 0, a.viewWidth, a.viewHeight};
        else r = {0, 0, a.doc.settings.width, a.doc.settings.height};
        return kOK;
    });
    outR(p, 3, r.l);
    outR(p, 4, r.t);
    outR(p, 5, r.r);
    outR(p, 6, r.b);
    reportError(err);
}

// =============================================================================================
// Chart

ChartData::Kind kindOf(const ArrayValues& a) {
    switch (a.kind) {
        case ArrayValues::Kind::Number: return ChartData::Kind::Number;
        case ArrayValues::Kind::Date: return ChartData::Kind::Date;
        default: return ChartData::Kind::Text;
    }
}

std::vector<std::string> labels(const ArrayValues& a) {
    std::vector<std::string> out;
    if (a.kind == ArrayValues::Kind::Text) return a.text;
    for (double v : a.numbers) {
        if (a.kind == ArrayValues::Kind::Date) out.push_back(formatDate(v, ""));
        else if (a.kind == ArrayValues::Kind::Boolean) out.push_back(v ? "True" : "False");
        else out.push_back(formatNumber(v, ""));
    }
    return out;
}

void CT_Chart_arrays(P p) {
    ArrayValues cats, sers, vals;
    ObjectId id = 0;
    int32_t err = kOK;
    if (!argArray(p, 4, cats)) err = kErrCategoryType;
    else if (!argArray(p, 5, sers)) err = kErrArrayType;
    else if (!argArray(p, 6, vals)) err = kErrValuesType;
    else if (vals.kind != ArrayValues::Kind::Number && vals.kind != ArrayValues::Kind::Date) err = kErrValuesType;
    if (!err) {
        ChartData data;
        data.categories = labels(cats);
        data.categoryKind = kindOf(cats);
        if (data.categoryKind != ChartData::Kind::Text) data.categoryValues = cats.numbers;
        data.series = labels(sers);
        data.seriesKind = kindOf(sers);
        data.values = vals.numbers;
        data.valuesAreDates = vals.kind == ArrayValues::Kind::Date;
        if (data.values.size() < data.categories.size() * data.series.size()) err = kErrArrayType;
        else data.values.resize(data.categories.size() * data.series.size());
        if (!err)
            err = withDocument(argL(p, 1), [&](Document& d) {
                return api::chartFromData(d, argL(p, 2), argL(p, 3), data, {}, id);
            });
    }
    returnId(p, err, id);
}

void CT_Chart_selection(P p) {
    ChartSource src;
    src.kind = 1;
    src.groupCategory = argL(p, 4);
    src.table = argL(p, 5);
    src.categoryField = argL(p, 6);
    ArrayValues fields;
    if (!argArray(p, 7, fields) || fields.kind != ArrayValues::Kind::Number) return returnId(p, kErrArrayType, 0);
    for (double f : fields.numbers) src.valuesFields.push_back(int32_t(f));
    ChartData data;
    int32_t err = dataFromSelection(src, data);
    ObjectId id = 0;
    if (!err) err = withDocument(argL(p, 1), [&](Document& d) { return api::chartFromData(d, argL(p, 2), argL(p, 3), data, src, id); });
    returnId(p, err, id);
}

void CT_Chart_data(P p) {
    ChartSource src;
    src.kind = 2;
    src.groupCategory = argL(p, 4);
    src.groupSeries = argL(p, 5);
    src.table = argL(p, 6);
    src.categoryField = argL(p, 7);
    src.seriesField = argL(p, 8);
    src.valuesField = argL(p, 9);
    ChartData data;
    int32_t err = dataFromSelection(src, data);
    ObjectId id = 0;
    if (!err) err = withDocument(argL(p, 1), [&](Document& d) { return api::chartFromData(d, argL(p, 2), argL(p, 3), data, src, id); });
    returnId(p, err, id);
}

void partOp(P p, const std::function<int32_t(api::PartStyles&)>& fn) {
    onChart(p, [&](Document&, Object& o) {
        api::PartStyles ps;
        if (int32_t e = api::partStyles(*o.chart, argL(p, 3), argL(p, 4), ps)) return e;
        return fn(ps);
    });
}

void CT_GET_CHART_FILL_ATTRIBUTES(P p) {
    FillStyle s{U, U};
    partOp(p, [&](api::PartStyles& ps) {
        if (!ps.fill) return int32_t(kErrNoAttribute);
        s = *ps.fill;
        return int32_t(kOK);
    });
    outL(p, 5, s.pattern);
    outL(p, 6, s.color);
}

void CT_SET_CHART_FILL_ATTRIBUTES(P p) {
    partOp(p, [&](api::PartStyles& ps) {
        if (!ps.fill) return int32_t(kErrNoAttribute);
        if (argL(p, 5) != -1) ps.fill->pattern = argL(p, 5);
        if (argL(p, 6) != -1) ps.fill->color = argL(p, 6);
        return int32_t(kOK);
    });
}

void CT_GET_CHART_TEXT_ATTRIBUTES(P p) {
    TextStyle s{U, U, U, U, U};
    partOp(p, [&](api::PartStyles& ps) {
        if (!ps.text) return int32_t(kErrNoAttribute);
        s = *ps.text;
        return int32_t(kOK);
    });
    outL(p, 5, s.font);
    outL(p, 6, s.size);
    outL(p, 7, s.style);
    outL(p, 8, s.color);
}

void CT_SET_CHART_TEXT_ATTRIBUTES(P p) {
    partOp(p, [&](api::PartStyles& ps) {
        if (!ps.text) return int32_t(kErrNoAttribute);
        if (argL(p, 5) != -1) ps.text->font = argL(p, 5);
        if (argL(p, 6) != -1) ps.text->size = std::max(1, argL(p, 6));
        if (argL(p, 7) != -1) ps.text->style = argL(p, 7);
        if (argL(p, 8) != -1) ps.text->color = argL(p, 8);
        return int32_t(kOK);
    });
}

void CT_GET_CHART_LINE_ATTRIBUTES(P p) {
    LineStyle s{U, U, double(U)};
    partOp(p, [&](api::PartStyles& ps) {
        if (!ps.line) return int32_t(kErrNoAttribute);
        s = *ps.line;
        return int32_t(kOK);
    });
    outL(p, 5, s.pattern);
    outL(p, 6, s.color);
    outR(p, 7, s.width);
}

void CT_SET_CHART_LINE_ATTRIBUTES(P p) {
    partOp(p, [&](api::PartStyles& ps) {
        if (!ps.line) return int32_t(kErrNoAttribute);
        if (argL(p, 5) != -1) ps.line->pattern = argL(p, 5);
        if (argL(p, 6) != -1) ps.line->color = argL(p, 6);
        if (argR(p, 7) != -1) ps.line->width = argR(p, 7);
        return int32_t(kOK);
    });
}

void CT_GET_VALUE_ATTRIBUTES(P p) {
    ValueLabelSpec v{U, U, U, ""};
    onChart(p, [&](Document&, Object& o) {
        v = o.chart->values;
        return kOK;
    });
    outL(p, 3, v.position);
    outL(p, 4, v.display);
    outL(p, 5, v.orientation);
    outT(p, 6, v.format);
}

void CT_SET_VALUE_ATTRIBUTES(P p) {
    std::string format = argT(p, 6);
    onChart(p, [&](Document&, Object& o) {
        auto& v = o.chart->values;
        if (argL(p, 3) != -1) v.position = argL(p, 3);
        if (argL(p, 4) != -1) v.display = argL(p, 4);
        if (argL(p, 5) != -1) v.orientation = argL(p, 5);
        v.format = format;
        return kOK;
    });
}

void CT_SHOW_GRID_LINES(P p) {
    onChart(p, [&](Document&, Object& o) {
        int32_t axis = argL(p, 3), grid = argL(p, 4);
        if (axis < 0 || axis > 3) return int32_t(kErrAxis);
        if (grid < 0 || grid > 1) return int32_t(kErrGrid);
        (grid ? o.chart->axes[size_t(axis)].majorGrid : o.chart->axes[size_t(axis)].minorGrid) = argL(p, 5) != 0;
        return int32_t(kOK);
    });
}

void CT_GET_AXIS_ATTRIBUTES(P p) {
    AxisSpec a;
    int32_t minor = U, major = U, reverse = U;
    double location = U;
    onChart(p, [&](Document&, Object& o) {
        int32_t axis = argL(p, 3);
        if (axis < 0 || axis > 3) return int32_t(kErrAxis);
        a = o.chart->axes[size_t(axis)];
        minor = a.minorTick, major = a.majorTick, location = a.location, reverse = a.reverse;
        return int32_t(kOK);
    });
    outL(p, 4, minor);
    outL(p, 5, major);
    outR(p, 6, location);
    outL(p, 7, reverse);
}

void CT_SET_AXIS_ATTRIBUTES(P p) {
    onChart(p, [&](Document&, Object& o) {
        int32_t axis = argL(p, 3);
        if (axis < 0 || axis > 3) return int32_t(kErrAxis);
        auto& a = o.chart->axes[size_t(axis)];
        if (argL(p, 4) != -1) a.minorTick = argL(p, 4);
        if (argL(p, 5) != -1) a.majorTick = argL(p, 5);
        a.location = argR(p, 6);
        if (argL(p, 7) != -1) a.reverse = argL(p, 7);
        return int32_t(kOK);
    });
}

// frequency (7th, optional): the values axis has none and returns -32000.
void CT_GET_LABEL_ATTRIBUTES(P p) {
    int32_t position = U, orientation = U, frequency = U;
    std::string format;
    onChart(p, [&](Document&, Object& o) {
        int32_t axis = argL(p, 3);
        if (axis < 0 || axis > 3) return int32_t(kErrAxis);
        const auto& a = o.chart->axes[size_t(axis)];
        position = a.labelPosition, orientation = a.labelOrientation, format = a.labelFormat;
        frequency = axis >= 2 ? int32_t(U) : a.labelFrequency;  // values axes have none
        return int32_t(kOK);
    });
    outL(p, 4, position);
    outL(p, 5, orientation);
    outT(p, 6, format);
    outL(p, 7, frequency);
}

// frequency (7th, optional): one label in n on the category or series axis, 1-255; 0 (also what
// an omitted parameter reads as) means 1; -1 lets the layout choose. Ignored for the values axis.
void CT_SET_LABEL_ATTRIBUTES(P p) {
    std::string format = argT(p, 6);
    int32_t frequency = argL(p, 7);
    onChart(p, [&](Document&, Object& o) {
        int32_t axis = argL(p, 3);
        if (axis < 0 || axis > 3) return int32_t(kErrAxis);
        auto& a = o.chart->axes[size_t(axis)];
        if (argL(p, 4) != -1) a.labelPosition = argL(p, 4);
        if (argL(p, 5) != -1) a.labelOrientation = argL(p, 5);
        a.labelFormat = format;
        if (axis < 2) a.labelFrequency = frequency == -1 ? -1 : std::clamp(frequency == 0 ? 1 : frequency, 1, 255);
        return int32_t(kOK);
    });
}

void CT_GET_TITLE_ATTRIBUTES(P p) {
    int32_t position = U, orientation = U;
    std::string title;
    onChart(p, [&](Document&, Object& o) {
        int32_t axis = argL(p, 3);
        if (axis < 0 || axis > 3) return int32_t(kErrAxis);
        const auto& a = o.chart->axes[size_t(axis)];
        position = a.titlePosition, orientation = a.titleOrientation, title = a.title;
        return int32_t(kOK);
    });
    outL(p, 4, position);
    outL(p, 5, orientation);
    outT(p, 6, title);
}

void CT_SET_TITLE_ATTRIBUTES(P p) {
    std::string title = argT(p, 6);
    onChart(p, [&](Document&, Object& o) {
        int32_t axis = argL(p, 3);
        if (axis < 0 || axis > 3) return int32_t(kErrAxis);
        auto& a = o.chart->axes[size_t(axis)];
        if (argL(p, 4) != -1) a.titlePosition = argL(p, 4);
        if (argL(p, 5) != -1) a.titleOrientation = argL(p, 5);
        a.title = utf8Substr(title, 0, 255);
        return int32_t(kOK);
    });
}

void CT_GET_LEGEND_ATTRIBUTES(P p) {
    LegendSpec l;
    l.display = l.orientation = l.reverseOrder = l.reverseKey = l.location = l.hOffset = l.vOffset = U;
    onChart(p, [&](Document&, Object& o) {
        l = o.chart->legend;
        return kOK;
    });
    outL(p, 3, l.display);
    outL(p, 4, l.orientation);
    outL(p, 5, l.reverseOrder);
    outL(p, 6, l.reverseKey);
    outL(p, 7, l.location);
    outL(p, 8, l.hOffset);
    outL(p, 9, l.vOffset);
}

void CT_SET_LEGEND_ATTRIBUTES(P p) {
    onChart(p, [&](Document&, Object& o) {
        auto& l = o.chart->legend;
        if (argL(p, 3) != -1) l.display = argL(p, 3);
        if (argL(p, 4) != -1) l.orientation = argL(p, 4);
        if (argL(p, 5) != -1) l.reverseOrder = argL(p, 5);
        if (argL(p, 6) != -1) l.reverseKey = argL(p, 6);
        if (argL(p, 7) != -1) l.location = argL(p, 7);
        if (l.location == 0 || argL(p, 7) == 0) {
            l.hOffset = argL(p, 8);
            l.vOffset = argL(p, 9);
        }
        return kOK;
    });
}

void CT_Get_legend_text(P p) {
    std::string text;
    onChart(p, [&](Document& d, Object& o) {
        int32_t item = argL(p, 3);
        const ChartSpec& c = *o.chart;
        std::vector<std::string> items = legendDefaults(c, i18n::languageFor(d));
        if (item < 1 || item > int32_t(items.size())) return int32_t(kErrObjectIndex);
        auto it = c.legend.texts.find(item);
        text = it != c.legend.texts.end() ? it->second : items[size_t(item - 1)];
        return int32_t(kOK);
    });
    returnT(p, text);
}

void CT_SET_LEGEND_TEXT(P p) {
    std::string text = argT(p, 4);
    onChart(p, [&](Document&, Object& o) {
        int32_t item = argL(p, 3);
        const ChartSpec& c = *o.chart;
        if (item < 1 || item > int32_t(legendDefaults(c).size())) return int32_t(kErrObjectIndex);
        o.chart->legend.texts[item] = text;
        return int32_t(kOK);
    });
}

void getRealScale(P p, int axis) {
    ScaleSpec s;
    bool ok = false;
    onChart(p, [&](Document&, Object& o) {
        s = o.chart->axes[size_t(axis)].scale;
        ok = true;
        return kOK;
    });
    outL(p, 3, ok ? (s.minAuto ? 1 : 0) : U);
    outL(p, 4, ok ? (s.maxAuto ? 1 : 0) : U);
    outL(p, 5, ok ? (s.majorAuto ? 1 : 0) : U);
    outL(p, 6, ok ? (s.minorAuto ? 1 : 0) : U);
    outR(p, 7, ok ? s.minimum : U);
    outR(p, 8, ok ? s.maximum : U);
    outR(p, 9, ok ? s.major : U);
    outR(p, 10, ok ? s.minor : U);
}

void setRealScale(P p, int axis) {
    onChart(p, [&](Document&, Object& o) {
        auto& s = o.chart->axes[size_t(axis)].scale;
        if (argL(p, 3) != -1) s.minAuto = argL(p, 3) != 0;
        if (argL(p, 4) != -1) s.maxAuto = argL(p, 4) != 0;
        if (argL(p, 5) != -1) s.majorAuto = argL(p, 5) != 0;
        if (argL(p, 6) != -1) s.minorAuto = argL(p, 6) != 0;
        double mn = argR(p, 7), mx = argR(p, 8);
        if (!s.minAuto && !s.maxAuto && mx <= mn) return int32_t(kErrChartValue);
        s.minimum = mn;
        s.maximum = mx;
        if (argR(p, 9) > 0) s.major = argR(p, 9);
        if (argR(p, 10) > 0) s.minor = argR(p, 10);
        return int32_t(kOK);
    });
}

void getDateScale(P p, int axis) {
    DateScaleSpec s;
    bool ok = false;
    onChart(p, [&](Document&, Object& o) {
        s = o.chart->axes[size_t(axis)].dateScale;
        ok = true;
        return kOK;
    });
    outL(p, 3, ok ? (s.minAuto ? 1 : 0) : U);
    outL(p, 4, ok ? (s.maxAuto ? 1 : 0) : U);
    outL(p, 5, ok ? (s.majorAuto ? 1 : 0) : U);
    outL(p, 6, ok ? (s.minorAuto ? 1 : 0) : U);
    outDate(p, 7, ok ? s.minimum : 0);
    outDate(p, 8, ok ? s.maximum : 0);
    outL(p, 9, ok ? s.majorType : U);
    outL(p, 10, ok ? s.majorIncrement : U);
    outL(p, 11, ok ? s.minorType : U);
    outL(p, 12, ok ? s.minorIncrement : U);
}

void setDateScale(P p, int axis) {
    onChart(p, [&](Document&, Object& o) {
        auto& s = o.chart->axes[size_t(axis)].dateScale;
        if (argL(p, 3) != -1) s.minAuto = argL(p, 3) != 0;
        if (argL(p, 4) != -1) s.maxAuto = argL(p, 4) != 0;
        if (argL(p, 5) != -1) s.majorAuto = argL(p, 5) != 0;
        if (argL(p, 6) != -1) s.minorAuto = argL(p, 6) != 0;
        s.minimum = argDate(p, 7);
        s.maximum = argDate(p, 8);
        if (argL(p, 9) > 0) s.majorType = argL(p, 9);
        if (argL(p, 10) > 0) s.majorIncrement = argL(p, 10);
        if (argL(p, 11) > 0) s.minorType = argL(p, 11);
        if (argL(p, 12) > 0) s.minorIncrement = argL(p, 12);
        return kOK;
    });
}

void CT_GET_REAL_SCALE(P p) { getRealScale(p, 2); }
void CT_SET_REAL_SCALE(P p) { setRealScale(p, 2); }
void CT_GET_X_REAL_SCALE(P p) { getRealScale(p, 0); }
void CT_SET_X_REAL_SCALE(P p) { setRealScale(p, 0); }
void CT_GET_DATE_SCALE(P p) { getDateScale(p, 2); }
void CT_SET_DATE_SCALE(P p) { setDateScale(p, 2); }
void CT_GET_X_DATE_SCALE(P p) { getDateScale(p, 0); }
void CT_SET_X_DATE_SCALE(P p) { setDateScale(p, 0); }

void CT_GET_DEPTH(P p) {
    int32_t h = U, v = U;
    onChart(p, [&](Document&, Object& o) {
        h = o.chart->depthH, v = o.chart->depthV;
        return kOK;
    });
    outL(p, 3, h);
    outL(p, 4, v);
}

void CT_SET_DEPTH(P p) {
    onChart(p, [&](Document&, Object& o) {
        int32_t h = argL(p, 3), v = argL(p, 4);
        if (h <= -32000 || v <= -32000) return int32_t(kErrChartValue);
        if (is3D(o.chart->type)) return int32_t(kErrNotForChart);
        o.chart->depthH = std::clamp(h, 0, 100);
        o.chart->depthV = std::clamp(v, 0, 100);
        return int32_t(kOK);
    });
}

void CT_GET_3D_VIEW(P p) {
    double r = U, e = U;
    onChart(p, [&](Document&, Object& o) {
        r = o.chart->rotation, e = o.chart->elevation;
        return kOK;
    });
    outR(p, 3, r);
    outR(p, 4, e);
}

void CT_SET_3D_VIEW(P p) {
    onChart(p, [&](Document&, Object& o) {
        double r = argR(p, 3), e = argR(p, 4);
        // Rotation 0-360 extends the legacy 0-90 (docs/chart-extensions.md); elevation stays 0-90.
        if (r < 0 || r > 360 || e < 0 || e > 90) return int32_t(kErrChartValue);
        if (!is3D(o.chart->type)) return int32_t(kErrNotForChart);
        o.chart->rotation = r;
        o.chart->elevation = e;
        return int32_t(kOK);
    });
}

void CT_GET_CHART_PART(P p) {
    int32_t type = U, spec = U;
    onChart(p, [&](Document&, Object& o) {
        type = o.chart->selectedPartType, spec = o.chart->selectedPartSpecifics;
        return kOK;
    });
    outL(p, 3, type);
    outL(p, 4, spec);
}

void CT_GET_CHART_OPTIONS(P p) {
    std::vector<int32_t> options;
    onChart(p, [&](Document&, Object& o) {
        options = o.chart->optionsForGet();
        return kOK;
    });
    outIntegerArray(p, 3, options);
}

void CT_SET_CHART_OPTIONS(P p) {
    ArrayValues a;
    if (!argArray(p, 3, a) || a.kind != ArrayValues::Kind::Number) return reportError(kErrArrayType);
    std::vector<int32_t> codes;
    for (double v : a.numbers) codes.push_back(int32_t(v));
    onChart(p, [&](Document&, Object& o) { return o.chart->setOptions(codes); });
}

void CT_Get_chart_type(P p) {
    int32_t type = U;
    onChart(p, [&](Document&, Object& o) {
        type = o.chart->type;
        return kOK;
    });
    PA_ReturnLong(p, type);
}

void CT_SET_CHART_TYPE(P p) {
    reportError(withDocument(argL(p, 1), [&](Document& d) { return api::changeChartType(d, argL(p, 2), argL(p, 3)); }));
}

void CT_UPDATE_CHART(P p) {
    ChartSource src;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) {
        ChartSpec* c;
        if (int32_t e = chartOf(d, argL(p, 2), c)) return e;
        src = c->source;
        return int32_t(kOK);
    });
    if (err) return reportError(err);
    if (src.kind == 0) return reportError(kOK);  // array charts have nothing to update
    ChartData data;
    err = dataFromSelection(src, data);
    if (!err)
        err = withDocument(argL(p, 1), [&](Document& d) {
            ChartSpec* c;
            if (int32_t e = chartOf(d, argL(p, 2), c)) return e;
            if (int32_t e = checkChartData(c->type, data)) return e;  // e.g. an odd series count for bubbles
            c->data = std::move(data);
            if (c->data.present.empty()) c->data.present.assign(c->data.values.size(), 1);
            c->ensureSeriesStyles();
            d.touch();
            return int32_t(kOK);
        });
    reportError(err);
}

void CT_Get_chart_picture(P p) {
    std::vector<uint8_t> bytes;
    int32_t err = withDocument(argL(p, 1), [&](Document& d) {
        Object* o;
        if (int32_t e = api::chartObject(d, argL(p, 2), o)) return e;
        int32_t type = argL(p, 3), spec = argL(p, 4);
        if (type == kPartSeries) {
            int32_t s = spec / 100;
            if (s >= 1 && size_t(s) <= o->chart->series.size() && !o->chart->series[size_t(s - 1)].picture.empty()) {
                bytes = o->chart->series[size_t(s - 1)].picture;
                return int32_t(kOK);
            }
        }
        Document single;
        single.settings = d.settings;
        Object copy = *o;
        copy.selected = false;
        single.add(copy);
        return renderDocument(single, o->bounds, ExportFormat::PNG, false, bytes, i18n::languageFor(d));
    });
    if (!err) PA_ReturnPicture(p, makePicture(bytes));
    reportError(err);
}

void CT_SET_CHART_PICTURE(P p) {
    std::vector<uint8_t> bytes;
    int32_t w, h;
    if (!decodablePicture(PA_GetPictureParameter(p, 5), bytes, w, h)) return reportError(kErrPicture);
    onChart(p, [&](Document&, Object& o) {
        int32_t type = argL(p, 3), spec = argL(p, 4);
        if (type != kPartSeries) return int32_t(kErrNoAttribute);
        o.chart->ensureSeriesStyles();
        int32_t s = spec / 100;
        if (s < 1 || size_t(s) > o.chart->series.size()) return int32_t(kErrObjectIndex);
        o.chart->series[size_t(s - 1)].picture = bytes;
        return int32_t(kOK);
    });
}

void CT_EXPLODE_PIE(P p) {
    onChart(p, [&](Document&, Object& o) {
        if (o.chart->type != kPie) return int32_t(kErrNotForChart);
        int32_t category = argL(p, 3), pct = std::clamp(argL(p, 4), 0, 100);
        if (category == 0 || category == -1) {
            for (int32_t i = 1; i <= o.chart->data.categoryCount(); ++i) o.chart->explode[i] = pct;
        } else {
            if (category < 1 || category > o.chart->data.categoryCount()) return int32_t(kErrObjectIndex);
            o.chart->explode[category] = pct;
        }
        return int32_t(kOK);
    });
}

void CT_GET_TIPS_ATTRIBUTES(P p) {
    TipsSpec t{U, U, U, U, "", "", ""};
    onChart(p, [&](Document&, Object& o) {
        t = o.chart->tips;
        return kOK;
    });
    outL(p, 3, t.axis);
    outL(p, 4, t.toolbar);
    outL(p, 5, t.status);
    outL(p, 6, t.contents);
    outT(p, 7, t.format);
    outT(p, 8, t.formatX);
    outT(p, 9, t.method);
}

void CT_SET_TIPS_ATTRIBUTES(P p) {
    std::string f = argT(p, 7), fx = argT(p, 8), m = argT(p, 9);
    onChart(p, [&](Document&, Object& o) {
        auto& t = o.chart->tips;
        if (argL(p, 3) != -1) t.axis = argL(p, 3);
        if (argL(p, 4) != -1) t.toolbar = argL(p, 4);
        if (argL(p, 5) != -1) t.status = argL(p, 5);
        if (argL(p, 6) != -1) t.contents = argL(p, 6);
        t.format = f;
        t.formatX = fx;
        t.method = m;
        return kOK;
    });
}

void CT_GET_CHART_COORDINATES(P p) {
    Rect r{double(U), double(U), double(U), double(U)};
    onChart(p, [&](Document& d, Object& o) {
        r = chartPlotRect(o, sharedMeasurer(), i18n::languageFor(d));
        return kOK;
    });
    outL(p, 3, int32_t(std::lround(r.l)));
    outL(p, 4, int32_t(std::lround(r.t)));
    outL(p, 5, int32_t(std::lround(r.r)));
    outL(p, 6, int32_t(std::lround(r.b)));
}

void CT_SET_CHART_COORDINATES(P p) {
    onChart(p, [&](Document&, Object& o) {
        Rect r{double(argL(p, 3)), double(argL(p, 4)), double(argL(p, 5)), double(argL(p, 6))};
        r = r.normalized();
        if (r.width() < 4 || r.height() < 4) return int32_t(kErrCoordinates);
        Rect b = o.bounds.normalized();
        o.chart->customPlot = true;
        o.chart->plotRect = r.offset(-b.l, -b.t);
        return int32_t(kOK);
    });
}

// =============================================================================================
// Printing

// 4D's current print destination: GET PRINT OPTION(Destination option; type; path).
void printDestination(int32_t& type, std::string& path) {
    constexpr PA_long32 kGetPrintOption = 734;
    constexpr int32_t kDestinationOption = 9;
    PA_Variable v[3];
    v[0] = PA_CreateVariable(eVK_Longint);
    PA_SetLongintVariable(&v[0], kDestinationOption);
    v[1] = PA_CreateVariable(eVK_Longint);
    PA_SetLongintVariable(&v[1], 0);
    v[2] = PA_CreateVariable(eVK_Unistring);
    PA_Unistring empty = PA_CreateUnistring(reinterpret_cast<PA_Unichar*>(const_cast<char16_t*>(u"")));
    PA_SetStringVariable(&v[2], &empty);
    PA_Variable result = PA_ExecuteCommandByID(kGetPrintOption, v, 3);
    PA_ClearVariable(&result);
    switch (PA_GetVariableKind(v[1])) {
        case eVK_Longint: type = PA_GetLongintVariable(v[1]); break;
        case eVK_Real: type = int32_t(PA_GetRealVariable(v[1])); break;
        default: type = 0; break;
    }
    if (PA_GetVariableKind(v[2]) == eVK_Unistring) {
        PA_Unistring u = PA_GetStringVariable(v[2]);
        path = utf8(PA_GetUnistring(&u), PA_GetUnistringLength(&u));
    }
    for (auto& var : v) PA_ClearVariable(&var);
}

// 4D's current printer (Get current printer); empty when 4D reports none.
std::string currentPrinter() {
    constexpr PA_long32 kGetCurrentPrinter = 788;
    PA_Variable result = PA_ExecuteCommandByID(kGetCurrentPrinter, nullptr, 0);
    std::string name;
    if (PA_GetVariableKind(result) == eVK_Unistring) {
        PA_Unistring u = PA_GetStringVariable(result);
        name = utf8(PA_GetUnistring(&u), PA_GetUnistringLength(&u));
    }
    PA_ClearVariable(&result);
    return name;
}

// Applies 4D's print settings to the job. A "PDF file" destination (3, macOS only) is written
// directly: returns true with the error in `err`. Otherwise the job goes to 4D's current printer;
// a "file" destination (2) with a path sends the printer's output to that file, which with
// Microsoft Print to PDF is a PDF (used by Windows only, which then shows no print dialog).
bool applyPrintSettings(host::PrintJob& job, int32_t& err) {
    int32_t type = 0;
    std::string path;
    printDestination(type, path);
    constexpr int32_t kFile = 2, kPDFFile = 3;
    if (type == kPDFFile && !path.empty()) {
        err = writeFile(path, job.pdf) ? kOK : kErrCanceled;
        return true;
    }
    job.printer = currentPrinter();
    if (type == kFile && !path.empty()) job.outputPath = host::nativePath(path);
    return false;
}

// Page Setup prints each page on that paper at 100%; otherwise the page is the document.
void setPaper(host::PrintJob& job, const Document& d, const Rect& page) {
    job.pageWidth = page.width();
    job.pageHeight = page.height();
    job.paper = d.settings.page.valid();
    job.orientation = d.settings.page.orientation;
}

// Runs a 4D command with numeric parameters; returns the values 4D left in them (output
// parameters), or an empty vector when `outputs` is 0.
std::vector<double> run4D(PA_long32 command, std::vector<double> in, size_t outputs, bool real = false) {
    std::vector<PA_Variable> v(in.size());
    for (size_t i = 0; i < in.size(); ++i) {
        v[i] = PA_CreateVariable(real ? eVK_Real : eVK_Longint);
        if (real) PA_SetRealVariable(&v[i], in[i]);
        else PA_SetLongintVariable(&v[i], PA_long32(in[i]));
    }
    PA_Variable result = PA_ExecuteCommandByID(command, v.empty() ? nullptr : v.data(), short(v.size()));
    PA_ClearVariable(&result);
    std::vector<double> out;
    for (size_t i = v.size() - std::min(outputs, v.size()); i < v.size(); ++i) {
        switch (PA_GetVariableKind(v[i])) {
            case eVK_Longint: out.push_back(PA_GetLongintVariable(v[i])); break;
            case eVK_Real: out.push_back(PA_GetRealVariable(v[i])); break;
            default: out.push_back(0); break;
        }
    }
    for (auto& var : v) PA_ClearVariable(&var);
    return out;
}

// The page setup of the current 4D process: orientation, and the paper rebuilt from the
// printable area plus the printable margins (both as oriented, in points).
bool currentPageSetup(PageSetup& page) {
    constexpr PA_long32 kGetPrintOption = 734, kGetPrintableMargin = 711, kGetPrintableArea = 703;
    constexpr double kOrientationOption = 2;
    auto orientation = run4D(kGetPrintOption, {kOrientationOption, 0}, 1);
    auto margins = run4D(kGetPrintableMargin, {0, 0, 0, 0}, 4);
    auto area = run4D(kGetPrintableArea, {0, 0}, 2);  // height, width
    if (orientation.size() != 1 || margins.size() != 4 || area.size() != 2) return false;
    page.orientation = orientation[0] == 2 ? 2 : 1;
    page.left = margins[0];
    page.top = margins[1];
    page.right = margins[2];
    page.bottom = margins[3];
    page.paperWidth = area[1] + page.left + page.right;
    page.paperHeight = area[0] + page.top + page.bottom;
    return page.valid();
}

// File > Page Setup: 4D's own page setup dialog (PRINT SETTINGS(1)), which starts in the
// document's orientation. The choice is stored in the document (undoable) and the document size
// becomes the printable area. CT_PAGESETUP_SELFTEST in the environment skips the dialog (as if
// confirmed unchanged), for unattended tests.
int32_t pageSetupImpl(int32_t areaRef) {
    if (!inCooperativeProcess()) return kErrItemDisabled;  // a dialog, not preemptive
    constexpr PA_long32 kPrintSettings = 106, kSetPrintOption = 733, kGetPrintOption = 734;
    constexpr double kOrientationOption = 2, kPageSetupDialog = 1;
    PageSetup stored;
    int32_t err = withDocument(areaRef, [&](Document& d) {
        stored = d.settings.page;
        return int32_t(kOK);
    });
    if (err) return err;
    auto previous = run4D(kGetPrintOption, {kOrientationOption, 0}, 1);
    if (stored.valid()) run4D(kSetPrintOption, {kOrientationOption, double(stored.orientation)}, 0);
    bool accepted = true;
    if (!std::getenv("CT_PAGESETUP_SELFTEST")) {
        // The area is not locked while the dialog runs.
        run4D(kPrintSettings, {kPageSetupDialog}, 0);
        PA_Variable ok = PA_GetVariable(reinterpret_cast<PA_Unichar*>(const_cast<char16_t*>(u"OK")));
        accepted = (PA_GetVariableKind(ok) == eVK_Real ? PA_GetRealVariable(ok) : PA_GetLongintVariable(ok)) == 1;
        PA_ClearVariable(&ok);
    }
    if (!accepted) {
        if (stored.valid() && previous.size() == 1) run4D(kSetPrintOption, {kOrientationOption, previous[0]}, 0);
        return kErrCanceled;
    }
    PageSetup page;
    if (!currentPageSetup(page)) return kErrCanceled;
    return withDocument(areaRef, [&](Document& d) {
        api::applyPageSetup(d, page);
        return int32_t(kOK);
    });
}

// The system print dialog and print operation need the main thread.
int32_t printJob(const host::PrintJob& job) {
    int32_t err = 59;
    runOnMainThread([&] { err = host::print(job); });
    return err;
}

// Prints the whole document page. A 4D destination of "PDF file" (SET PRINT OPTION) writes the
// PDF there; otherwise the system print system is used.
int32_t printAreaImpl(int32_t areaRef, bool cancellable, bool dialog) {
    auto shared = std::make_shared<Document>();
    host::PrintJob job;
    job.cancellable = cancellable;
    job.dialog = dialog;
    Rect page;
    int32_t err = withDocument(areaRef, [&](Document& d) {
        Rect unused;
        if (int32_t e = scopedDocument(d, -2, *shared, unused)) return e;
        for (auto& o : shared->objects) o.selected = false;
        page = api::printPageRect(d);
        setPaper(job, d, page);
        return renderDocument(*shared, page, ExportFormat::PDF, false, job.pdf, i18n::languageFor(d));
    });
    if (err) return err;
    if (applyPrintSettings(job, err)) return err;
    job.raster = [shared, page](int, double scale, std::vector<uint8_t>& bgra, int& pw, int& ph) {
        Scene scene;
        buildDocumentScene(*shared, scene, sharedMeasurer());
        pw = std::max(1, int(std::ceil(page.width() * scale)));
        ph = std::max(1, int(std::ceil(page.height() * scale)));
        bgra.assign(size_t(pw) * size_t(ph) * 4, 0);
        return renderToPixels(scene, page, scale, bgra.data(), pw, ph, size_t(pw) * 4);
    };
    return printJob(job);
}

void CT_PRINT(P p) { reportError(printAreaImpl(argL(p, 1), argL(p, 2) == 1, argL(p, 3) == 1)); }
// One page per record of the current selection of `table`, with the text references showing
// that record's values. The area's document is not changed; the current record is restored.
int32_t printMergeImpl(int32_t areaRef, int32_t tableNumber, bool cancellable, bool dialog) {
    if (!inCooperativeProcess()) return kErrItemDisabled;
    if (tableNumber == 0) return kErrItemDisabled;  // the Create Merge Selection dialog is not provided
    short table = short(tableNumber);
    if (table < 1 || table > PA_CountTables()) return kErrTable;
    Document base;
    Rect pageRect;
    host::PrintJob job;
    job.cancellable = cancellable;
    job.dialog = dialog;
    int32_t err = withDocument(areaRef, [&](Document& d) {
        Rect unused;
        if (int32_t e = scopedDocument(d, -2, base, unused)) return e;
        for (auto& o : base.objects) o.selected = false;
        base.settings.showValues = 1;
        pageRect = api::printPageRect(d);
        setPaper(job, d, pageRect);
        return int32_t(kOK);
    });
    if (err) return err;
    PA_long32 count = PA_RecordsInSelection(table);
    if (count <= 0) return kOK;
    // PA_SelectedRecordNumber is 0-based (the engine's value); PA_GotoSelectedRecord is 1-based.
    PA_long32 current = PA_SelectedRecordNumber(table);
    auto scenes = std::make_shared<std::vector<Scene>>();
    scenes->reserve(size_t(count));
    for (PA_long32 i = 1; i <= count; ++i) {
        PA_GotoSelectedRecord(table, i);
        Document page = base;
        std::vector<Reference*> refs;
        collectReferences(page.objects, refs);
        for (auto* r : refs) r->value = evaluateReference(*r);
        Scene scene;
        buildDocumentScene(page, scene, sharedMeasurer());
        scenes->push_back(std::move(scene));
    }
    if (current >= 0 && current < count) PA_GotoSelectedRecord(table, current + 1);

    job.pageCount = int(scenes->size());
    if (!exportPDFPages(*scenes, pageRect, job.pdf)) return kErrPicture;
    if (applyPrintSettings(job, err)) return err;
    job.raster = [scenes, pageRect](int page, double scale, std::vector<uint8_t>& bgra, int& pw, int& ph) {
        if (page < 0 || size_t(page) >= scenes->size()) return false;
        pw = std::max(1, int(std::ceil(pageRect.width() * scale)));
        ph = std::max(1, int(std::ceil(pageRect.height() * scale)));
        bgra.assign(size_t(pw) * size_t(ph) * 4, 0);
        return renderToPixels((*scenes)[size_t(page)], pageRect, scale, bgra.data(), pw, ph, size_t(pw) * 4);
    };
    return printJob(job);
}

void CT_PRINT_MERGE(P p) {
    // Table 0: the Create Merge Selection dialog, in an area shown on a form.
    if (argL(p, 2) == 0) {
        if (!inCooperativeProcess()) return reportError(kErrItemDisabled);
        return reportError(openAreaPanel(argL(p, 1), 1010));
    }
    reportError(printMergeImpl(argL(p, 1), argL(p, 2), argL(p, 3) == 1, argL(p, 4) == 1));
}

// =============================================================================================
// Utilities

void CT_RGB_to_color(P p) {
    int32_t r = argL(p, 1), g = argL(p, 2), b = argL(p, 3);
    if (r < 0 || r > 65535 || g < 0 || g > 65535 || b < 0 || b > 65535) {
        PA_ReturnLong(p, U);
        return reportError(kErrRGB);
    }
    PA_ReturnLong(p, rgbToColor(r, g, b));
    reportError(kOK);
}

void CT_COLOR_TO_RGB(P p) {
    int32_t c = argL(p, 1);
    if (c < 0 || c > 0xFFFFFF) {
        outL(p, 2, U);
        outL(p, 3, U);
        outL(p, 4, U);
        return reportError(kErrColor);
    }
    int32_t r, g, b;
    colorToRgb(c, r, g, b);
    outL(p, 2, r);
    outL(p, 3, g);
    outL(p, 4, b);
    reportError(kOK);
}

void CT_Index_to_color(P p) {
    int32_t i = argL(p, 1);
    if (!isValidIndex(i)) {
        PA_ReturnLong(p, U);
        return reportError(kErrColorIndex);
    }
    PA_ReturnLong(p, indexToColor(i));
    reportError(kOK);
}

void CT_Color_to_index(P p) {
    int32_t c = argL(p, 1);
    if (c < 0 || c > 0xFFFFFF) {
        PA_ReturnLong(p, U);
        return reportError(kErrColor);
    }
    PA_ReturnLong(p, colorToIndex(c));
    reportError(kOK);
}

void CT_Font_name(P p) {
    std::string name = FontTable::shared().name(argL(p, 1));
    returnT(p, name);
    reportError(name.empty() && argL(p, 1) != 0 ? kErrFont : kOK);
}

void CT_Font_number(P p) {
    std::string name = argT(p, 1);
    if (name.empty()) {
        PA_ReturnLong(p, U);
        return reportError(kErrFont);
    }
    PA_ReturnLong(p, FontTable::shared().number(name));
    reportError(kOK);
}

void CT_Clipboard_to_picture(P p) {
    std::vector<uint8_t> png;
    if (!host::readClipboardPicture(png)) return reportError(kErrNoClipboardPicture);
    PA_ReturnPicture(p, makePicture(png));
    reportError(kOK);
}

void CT_PICTURE_TO_CLIPBOARD(P p) {
    std::vector<uint8_t> bytes;
    int32_t w, h;
    if (!decodablePicture(PA_GetPictureParameter(p, 1), bytes, w, h)) return reportError(kErrPicture);
    if (bytes.size() < 8 || bytes[0] != 0x89) {
        std::vector<uint8_t> png;
        if (!normalizeImage(bytes, png)) return reportError(kErrPicture);
        bytes = std::move(png);
    }
    reportError(host::writeClipboardPicture(bytes) ? kOK : kErrPicture);
}

}  // namespace

// ---------------------------------------------------------------------------------------------

using Handler = void (*)(PA_PluginParameters);

bool dispatchCommand(PA_long32 selector, PA_PluginParameters params) {
    static const std::map<PA_long32, Handler> table = {
#define CT_COMMAND(index, ident, name) {index, &ident},
#include "CommandTable.inc"
#undef CT_COMMAND
    };
    auto it = table.find(selector);
    if (it == table.end()) return false;
    it->second(params);
    return true;
}

// =============================================================================================
// Templates (File > Save as Template, 1006)
//
// A template is a document saved as "<area name>_" in the database folder: every new area of that
// name on a form starts with it, ahead of the default area (User Reference, chapter 10). In
// client/server, area properties 0 (saving) and 1 (loading) choose the server (1, the default) or
// the client's own database folder (0). Server templates go through the SDK's server document
// routines, which keep them in the server's database folder.

namespace {

constexpr PA_ulong32 kTemplateType = 0x54455854;     // 'TEXT' (ignored by current 4D versions)
constexpr PA_ulong32 kTemplateCreator = 0x34444354;  // '4DCT'

std::string templateName(const std::string& areaName) { return areaName + "_"; }

// The local folder for templates: Get 4D folder(Database folder), the folder that contains the
// project; on a remote client, Get 4D folder(4D Client database folder), its local copy of the
// database (Database folder there names the server's folder).
std::string databaseFolderPath(const std::string& file) {
    constexpr PA_long32 kGet4DFolder = 485, kClientDatabaseFolder = 3, kDatabaseFolder = 4;
    PA_Variable arg = PA_CreateVariable(eVK_Longint);
    PA_SetLongintVariable(&arg, PA_Is4DClient() ? kClientDatabaseFolder : kDatabaseFolder);
    PA_Variable result = PA_ExecuteCommandByID(kGet4DFolder, &arg, 1);
    std::string folder;
    if (PA_GetVariableKind(result) == eVK_Unistring) {
        PA_Unistring u = PA_GetStringVariable(result);
        folder = utf8(PA_GetUnistring(&u), PA_GetUnistringLength(&u));
    }
    PA_ClearVariable(&result);
    PA_ClearVariable(&arg);
    return folder.empty() ? std::string() : host::nativePath(folder + file);
}

bool onServer(const Document& d, int32_t prop) { return PA_Is4DClient() && areaPropertyValue(d, prop) == 1; }

bool readTemplate(const std::string& name, bool server, std::vector<uint8_t>& out) {
    if (!server) {
        std::string path = databaseFolderPath(name);
        return !path.empty() && readFile(path, out) && !out.empty();
    }
    std::u16string docName = utf16(name);
    auto* unichars = reinterpret_cast<PA_Unichar*>(docName.data());
    if (!PA_DocumentExistOnServer(unichars, kTemplateType, kTemplateCreator)) return false;
    PA_long32 size = PA_ReceiveDocumentFromServer(unichars, nullptr);
    if (size <= 0) return false;
    out.assign(size_t(size), 0);
    PA_long32 got = PA_ReceiveDocumentFromServer(unichars, out.data());
    if (got != size || PA_GetLastError() != eER_NoErr) return false;
    return true;
}

bool writeTemplate(const std::string& name, bool server, const std::string& document) {
    if (!server) {
        std::string path = databaseFolderPath(name);
        return !path.empty() && writeFile(path, std::vector<uint8_t>(document.begin(), document.end()));
    }
    std::u16string docName = utf16(name);
    std::vector<char> buffer(document.begin(), document.end());
    PA_SendDocumentToServer(reinterpret_cast<PA_Unichar*>(docName.data()), buffer.data(), PA_long32(buffer.size()),
                            kTemplateType, kTemplateCreator);
    return PA_GetLastError() == eER_NoErr;
}

}  // namespace

bool loadTemplate(int32_t areaRef, const std::string& areaName) {
    if (areaName.empty() || !inCooperativeProcess()) return false;
    bool server = false;
    withDocument(areaRef, [&](Document& d) {
        server = onServer(d, 1);
        return int32_t(kOK);
    });
    std::vector<uint8_t> bytes;
    if (!readTemplate(templateName(areaName), server, bytes)) return false;
    std::vector<std::pair<ObjectId, ChartSource>> sources;
    int32_t err = withDocument(areaRef, [&](Document& d) {
        // The session's area properties (template location, language) stay the area's own.
        auto properties = d.settings.areaProperties;
        if (int32_t e = loadDocumentBytes(d, bytes, false)) return e;
        d.settings.areaProperties = properties;
        d.clearHistory();
        for (const auto& o : d.objects)
            if (o.type == ObjectType::Chart && o.chart && o.chart->source.kind != 0) sources.push_back({o.id, o.chart->source});
        return int32_t(kOK);
    });
    if (err) return false;
    // Charts made from records are brought up to date, as the original did for each record.
    for (const auto& [id, source] : sources) {
        ChartData data;
        if (dataFromSelection(source, data)) continue;
        withDocument(areaRef, [&](Document& d) {
            ChartSpec* c;
            if (chartOf(d, id, c) || checkChartData(c->type, data)) return int32_t(kOK);
            c->data = std::move(data);
            if (c->data.present.empty()) c->data.present.assign(c->data.values.size(), 1);
            c->ensureSeriesStyles();
            d.touch();
            return int32_t(kOK);
        });
    }
    refreshReferencesImpl(areaRef);
    return true;
}

int32_t saveTemplate(int32_t areaRef, const std::string& areaName) {
    if (!inCooperativeProcess()) return kErrItemDisabled;
    if (areaName.empty()) return kErrItemDisabled;  // only areas on a form have a template
    std::string document;
    bool server = false;
    int32_t err = withDocument(areaRef, [&](Document& d) {
        server = onServer(d, 0);
        Document copy = d;
        for (auto& o : copy.objects) o.selected = false;
        copy.editing = 0;
        document = copy.serialize();
        return int32_t(kOK);
    });
    if (err) return err;
    return writeTemplate(templateName(areaName), server, document) ? kOK : kErrCanceled;
}

namespace {

constexpr PA_long32 kSelectDocument = 905;
constexpr PA_long32 kSelectDocumentFileNameEntry = 8;  // Select document's save mode

// The answers of CT_SELECTDOC_SELFTEST: "|"-separated paths, used one per dialog in order (an
// empty one cancels), so real-4D tests can drive the file commands unattended.
bool selfTestAnswer(std::string& path) {
    static size_t next = 0;
    const char* env = std::getenv("CT_SELECTDOC_SELFTEST");
    if (!env) return false;
    std::vector<std::string> answers;
    std::string s = env;
    for (size_t start = 0;;) {
        size_t bar = s.find('|', start);
        answers.push_back(s.substr(start, bar == std::string::npos ? std::string::npos : bar - start));
        if (bar == std::string::npos) break;
        start = bar + 1;
    }
    path = next < answers.size() ? answers[next++] : std::string();
    return true;
}

PA_Variable textVariable(const std::string& value) {
    std::u16string u = utf16(value);
    PA_Unistring s = PA_CreateUnistring(reinterpret_cast<PA_Unichar*>(u.data()));
    PA_Variable v = PA_CreateVariable(eVK_Unistring);
    PA_SetStringVariable(&v, &s);
    PA_DisposeUnistring(&s);
    return v;
}

// 4D's Select document (command 905): a system path, or "" when cancelled. `defaultPath` is the
// folder to show, ending with the proposed name in save mode; `types` the accepted extensions.
std::string selectDocument(const std::string& defaultPath, const std::string& types, const std::string& title,
                           bool save) {
    std::string answer;
    if (selfTestAnswer(answer)) return answer;
    PA_Variable args[5];
    args[0] = textVariable(defaultPath);
    args[1] = textVariable(types);
    args[2] = textVariable(title);
    args[3] = PA_CreateVariable(eVK_Longint);
    PA_SetLongintVariable(&args[3], save ? kSelectDocumentFileNameEntry : 0);
    args[4] = PA_CreateVariable(eVK_ArrayUnicode);
    PA_Variable result = PA_ExecuteCommandByID(kSelectDocument, args, 5);
    PA_ClearVariable(&result);
    if (PA_GetArrayNbElements(args[4]) >= 1) {
        PA_Unistring u = PA_GetStringInArray(args[4], 1);
        answer = utf8(PA_GetUnistring(&u), PA_GetUnistringLength(&u));
    }
    for (auto& v : args) PA_ClearVariable(&v);
    return answer;
}

std::string extensionOf(const std::string& path) {
    size_t dot = path.find_last_of('.'), sep = path.find_last_of("/\\:");
    if (dot == std::string::npos || (sep != std::string::npos && dot < sep)) return {};
    std::string e = path.substr(dot + 1);
    std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return e;
}

// The folder part of a path (with its separator), or "" for a bare name.
std::string folderOf(const std::string& path) {
    size_t sep = path.find_last_of("/\\:");
    return sep == std::string::npos ? std::string() : path.substr(0, sep + 1);
}

int32_t writeDocument(int32_t areaRef, const std::string& path, const std::string& type, int32_t scope,
                      bool keepPath) {
    std::vector<uint8_t> out;
    int32_t err = withArea(areaRef, [&](api::Area& a) {
        if (int32_t e = encodeDocument(a.doc, type, scope, out)) return e;
        if (keepPath) {
            a.path = path;
            a.doc.dirty = false;
        }
        return int32_t(kOK);
    });
    if (!err && !writeFile(path, out)) err = kErrFileType;
    return err;
}

}  // namespace

int32_t fileCommand(int32_t areaRef, int32_t command) {
    if (!inCooperativeProcess()) return kErrItemDisabled;  // 4D dialogs, not preemptive
    std::string path, name = areaName(areaRef), title;
    bool hasSelection = false;
    int32_t err = withArea(areaRef, [&](api::Area& a) {
        path = a.path;
        hasSelection = !a.doc.selection().empty();
        title = api::menuStatus(a, command).name;
        return int32_t(kOK);
    });
    if (err) return err;
    if (name.empty()) name = "Untitled";
    const std::string documents = ".4dct;.json;.png;.svg", pictures = ".png;.jpg;.pdf;.svg";
    switch (command) {
        case api::kCommandOpen:
        case api::kCommandImport: {
            std::string chosen = selectDocument(folderOf(path), documents, title, false);
            if (chosen.empty()) return kErrCanceled;
            std::vector<uint8_t> bytes;
            if (!readFile(chosen, bytes)) return kErrFileType;
            bool append = command == api::kCommandImport;
            std::string ext = extensionOf(chosen);
            return withArea(areaRef, [&](api::Area& a) {
                a.doc.checkpoint();
                if (int32_t e = loadDocumentBytes(a.doc, bytes, append)) return e;
                if (!append) {
                    // A native document becomes the one Save writes; a picture is only read.
                    a.path = (ext == "4dct" || ext == "json") ? chosen : std::string();
                    a.doc.clearHistory();
                    a.doc.dirty = false;
                }
                return int32_t(kOK);
            });
        }
        case api::kCommandSave:
            if (!path.empty()) return writeDocument(areaRef, path, "4DCT", -2, true);  // with its settings
            [[fallthrough]];
        case api::kCommandSaveAs: {
            std::string proposed = path.empty() ? name + ".4dct" : path;
            std::string chosen = selectDocument(proposed, ".4dct", title, true);
            if (chosen.empty()) return kErrCanceled;
            if (extensionOf(chosen).empty()) chosen += ".4dct";
            return writeDocument(areaRef, chosen, "4DCT", -2, true);
        }
        case api::kCommandExport:
        case api::kCommandExportSelection: {
            bool selection = command == api::kCommandExportSelection;
            if (selection && !hasSelection) return kErrNoSelection;
            std::string chosen = selectDocument(folderOf(path) + name + ".png", pictures, title, true);
            if (chosen.empty()) return kErrCanceled;
            std::string ext = extensionOf(chosen);
            if (ext.empty()) chosen += ".png", ext = "png";
            std::string type = ext == "jpg" || ext == "jpeg" ? "JPEG" : ext == "pdf" ? "PDF" : ext == "svg" ? "SVG"
                               : ext == "png" ? "PNG" : "";
            if (type.empty()) return kErrFileType;
            return writeDocument(areaRef, chosen, type, selection ? 0 : -1, false);
        }
        default:
            return kErrItemDisabled;
    }
}

int32_t printArea(int32_t areaRef, bool cancellable, bool dialog) {
    return printAreaImpl(areaRef, cancellable, dialog);
}

int32_t pageSetupArea(int32_t areaRef) { return pageSetupImpl(areaRef); }

void refreshReferences(int32_t areaRef) { refreshReferencesImpl(areaRef); }

void loadStructure() {
    std::vector<api::TableInfo> tables;
    short count = PA_CountTables();
    for (short t = 1; t <= count; ++t) {
        api::TableInfo table;
        table.number = t;
        table.name = tableName(t);
        if (table.name.empty()) continue;  // deleted
        short fields = PA_CountFields(t);
        for (short f = 1; f <= fields; ++f) {
            api::FieldInfo info;
            info.number = f;
            info.name = fieldName(t, f);
            if (info.name.empty()) continue;
            PA_FieldKind kind = eFK_InvalidFieldKind;
            short length = 0;
            char indexed = 0;
            PA_long32 attributes = 0;
            PA_GetFieldProperties(t, f, &kind, &length, &indexed, &attributes);
            info.kind = int32_t(kind);
            table.fields.push_back(std::move(info));
        }
        tables.push_back(std::move(table));
    }
    api::setStructure(std::move(tables));
}

int32_t newChartFromSelection(int32_t areaRef, int32_t chartType, const ChartSource& source) {
    ChartData data;
    if (int32_t err = dataFromSelection(source, data)) return err;
    return withDocument(areaRef, [&](Document& d) {
        d.checkpoint();
        ObjectId id = 0;
        if (int32_t e = api::chartFromData(d, chartType, 1, data, source, id)) return e;
        d.deselectAll();
        if (Object* o = d.find(id)) o->selected = true;
        d.touch();
        return int32_t(kOK);
    });
}

int32_t printMergeTable(int32_t areaRef, int32_t table) { return printMergeImpl(areaRef, table, true, true); }

}  // namespace ct::plugin

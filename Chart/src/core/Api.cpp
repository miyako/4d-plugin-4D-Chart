#include "Api.h"
#include "Strings.h"

#include "Color.h"

#include <algorithm>
#include <functional>
#include <mutex>
#include <cmath>

namespace ct::api {

// ---------------------------------------------------------------------------------------------
// Registry

Registry& Registry::shared() {
    static Registry r;
    return r;
}

int32_t Registry::create(bool offscreen) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto area = std::make_shared<Area>();
    area->id = next_++;
    area->offscreen = offscreen;
    area->doc.settings = defaults_.settings;
    areas_[area->id] = area;
    return area->id;
}

int32_t Registry::alias(int32_t id) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = areas_.find(id);
    if (it == areas_.end()) return 0;
    int32_t key = next_++;
    areas_[key] = it->second;
    return key;
}

std::shared_ptr<Area> Registry::get(int32_t id) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = areas_.find(id);
    return it == areas_.end() ? nullptr : it->second;
}

bool Registry::destroy(int32_t id) {
    std::lock_guard<std::mutex> lock(mutex_);
    return areas_.erase(id) != 0;
}

Document Registry::defaults() {
    std::lock_guard<std::mutex> lock(mutex_);
    return defaults_;
}

void Registry::updateDefaults(const std::function<void(Document&)>& fn) {
    std::lock_guard<std::mutex> lock(mutex_);
    fn(defaults_);
}

std::vector<int32_t> Registry::ids() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<int32_t> out;
    for (const auto& [id, a] : areas_) out.push_back(id);
    return out;
}

void Registry::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    areas_.clear();
}

// ---------------------------------------------------------------------------------------------
// Errors

namespace {
std::mutex gErrorMutex;
std::map<int32_t, int32_t> gErrors;
}  // namespace

void setError(int32_t process, int32_t code) {
    std::lock_guard<std::mutex> lock(gErrorMutex);
    gErrors[process] = code;
}

int32_t lastError(int32_t process) {
    std::lock_guard<std::mutex> lock(gErrorMutex);
    auto it = gErrors.find(process);
    return it == gErrors.end() ? 0 : it->second;
}

void clearProcess(int32_t process) {
    std::lock_guard<std::mutex> lock(gErrorMutex);
    gErrors.erase(process);
}

std::string errorMessage(int32_t code) {
    static const std::map<int32_t, const char*> messages = {
        {0, ""},
        {1, "Invalid 4D Chart area reference."},
        {2, "Unable to load segment to complete operation."},
        {3, "Invalid command number."},
        {4, "Item disabled."},
        {5, "Hot link was not found."},
        {6, "Invalid 4D table number."},
        {7, "Invalid 4D field number."},
        {8, "Picture was not created."},
        {9, "Invalid scope in CT AREA TO AREA."},
        {10, "Source and destination areas must be different."},
        {11, "Invalid scope."},
        {12, "Invalid object ID."},
        {13, "This operation cannot be performed on this type of object."},
        {14, "Invalid object index."},
        {15, "There are no selected objects."},
        {16, "There are no objects in this document."},
        {17, "Invalid file type."},
        {18, "The version of this 4D Chart document is no longer supported."},
        {19, "This 4D Chart document was created with a later version."},
        {20, "User canceled the dialog box."},
        {21, "Invalid hot link type."},
        {22, "Adding to this hot link would generate recursion in the hot link chain."},
        {23, "This operation would cause objects to be moved outside the document."},
        {24, "There are no 4D tables."},
        {25, "Bitmapped image too large."},
        {26, "This operation would cause the maximum number of objects to be exceeded."},
        {27, "There are not enough categories to create a chart."},
        {28, "There are too many categories to create a chart."},
        {29, "There are not enough series to create a chart."},
        {30, "There are too many series to create a chart."},
        {31, "Invalid chart type."},
        {32, "Invalid chart sizing."},
        {33, "Invalid field type for category."},
        {34, "Invalid field type for values."},
        {35, "Invalid array type."},
        {36, "Multiple values."},
        {37, "A hot link with that name and type already exists."},
        {38, "Need at least one character."},
        {39, "Invalid object boundary."},
        {40, "Invalid corner rounding amount."},
        {41, "Invalid RGB value."},
        {42, "Invalid color value."},
        {43, "Invalid color index."},
        {44, "The Clipboard does not contain a picture."},
        {45, "All values are out of range."},
        {46, "Not in text editing mode."},
        {47, "Invalid axis index."},
        {48, "Invalid grid index."},
        {49, "Invalid number of vertices for polygon."},
        {50, "Invalid coordinate(s)."},
        {51, "Invalid object size."},
        {52, "Object(s) specified do not have this attribute."},
        {53, "File pathname exceeds 255 characters."},
        {54, "Invalid field type."},
        {55, "Does not apply to this kind of chart."},
        {56, "Invalid value from the Clipboard."},
        {57, "Invalid dimensions from the Clipboard."},
        {58, "Invalid selection values."},
        {59, "Could not initialize printer resources."},
        {60, "Insufficient memory to allocate an offscreen area."},
        {61, "Insufficient memory to use color resources."},
        {62, "Invalid display item number."},
        {63, "Insufficient memory to copy a text object."},
        {64, "Invalid font."},
        {65, "There are no selected records."},
        {66, "Incorrect value for this type of chart."},
    };
    auto it = messages.find(code);
    return it == messages.end() ? "Unknown error." : it->second;
}

// ---------------------------------------------------------------------------------------------
// Objects

ObjectId addObject(Document& doc, Object o) {
    return doc.add(std::move(o));
}

static bool validRect(const Rect& r) {
    return std::isfinite(r.l) && std::isfinite(r.t) && std::isfinite(r.r) && std::isfinite(r.b);
}

static Object styled(const Document& doc, ObjectType type, Rect r) {
    Object o;
    o.type = type;
    o.bounds = r.normalized();
    o.text = doc.settings.defaultText;
    o.line = doc.settings.defaultLine;
    o.fill = doc.settings.defaultFill;
    o.refnum = doc.settings.defaultRefnum;
    return o;
}

int32_t drawText(Document& doc, Rect r, const std::string& text, ObjectId& out) {
    out = 0;
    if (!validRect(r)) return kErrCoordinates;
    Object o = styled(doc, ObjectType::Text, r);
    o.fill.pattern = kPatternNone;
    o.line.pattern = kPatternNone;
    o.content = text;
    out = addObject(doc, std::move(o));
    return out ? kOK : kErrTooManyObjects;
}

int32_t drawLine(Document& doc, Rect r, int32_t arrow, ObjectId& out) {
    out = 0;
    if (!validRect(r)) return kErrCoordinates;
    Object o = styled(doc, ObjectType::Line, r);
    o.points = {{r.l, r.t}, {r.r, r.b}};
    o.arrow = arrow < 0 ? doc.settings.defaultArrow : std::clamp(arrow, 0, 3);
    out = addObject(doc, std::move(o));
    return out ? kOK : kErrTooManyObjects;
}

int32_t drawRectangle(Document& doc, Rect r, double round, ObjectId& out) {
    out = 0;
    if (!validRect(r)) return kErrCoordinates;
    if (round < 0) return kErrRounding;
    Object o = styled(doc, ObjectType::Rectangle, r);
    o.corner = round;
    out = addObject(doc, std::move(o));
    return out ? kOK : kErrTooManyObjects;
}

int32_t drawOval(Document& doc, Rect r, ObjectId& out) {
    out = 0;
    if (!validRect(r)) return kErrCoordinates;
    out = addObject(doc, styled(doc, ObjectType::Oval, r));
    return out ? kOK : kErrTooManyObjects;
}

int32_t drawPolygon(Document& doc, const std::vector<double>& h, const std::vector<double>& v, ObjectId& out) {
    out = 0;
    if (h.size() != v.size() || h.size() < 2) return kErrVertices;
    Object o = styled(doc, ObjectType::Polygon, {});
    Rect b{h[0], v[0], h[0], v[0]};
    for (size_t i = 0; i < h.size(); ++i) {
        if (!std::isfinite(h[i]) || !std::isfinite(v[i])) return kErrCoordinates;
        o.points.push_back({h[i], v[i]});
        b = {std::min(b.l, h[i]), std::min(b.t, v[i]), std::max(b.r, h[i]), std::max(b.b, v[i])};
    }
    o.bounds = b;
    out = addObject(doc, std::move(o));
    return out ? kOK : kErrTooManyObjects;
}

int32_t placePicture(Document& doc, const std::vector<uint8_t>& encoded, int32_t w, int32_t h, double left,
                     double top, ObjectId& out) {
    out = 0;
    if (encoded.empty() || w <= 0 || h <= 0) return kErrPicture;
    Object o = styled(doc, ObjectType::Picture, {left, top, left + w, top + h});
    o.image = encoded;
    o.imageWidth = w;
    o.imageHeight = h;
    o.fill.pattern = kPatternNone;
    o.line.pattern = kPatternNone;
    out = addObject(doc, std::move(o));
    return out ? kOK : kErrTooManyObjects;
}

int32_t getId(Document& doc, int32_t scope, int32_t index, ObjectId& out) {
    out = 0;
    int32_t err;
    auto list = doc.listForIndex(scope, err);
    if (err) return err;
    if (index < 1 || size_t(index) > list.size()) return kErrObjectIndex;
    out = list[size_t(index - 1)]->id;
    return kOK;
}

int32_t objectType(Document& doc, int32_t scope, int32_t& out) {
    out = 0;
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    out = int32_t(list[0]->type);
    for (auto* o : list)
        if (int32_t(o->type) != out) {
            out = -1;
            break;
        }
    return kOK;
}

int32_t count(Document& doc, int32_t scope, int32_t& out) {
    out = 0;
    int32_t err;
    auto list = doc.listForIndex(scope, err);
    if (err) return err;
    out = int32_t(list.size());
    return kOK;
}

int32_t getRefnum(Document& doc, int32_t scope, int32_t& out) {
    out = 0;
    if (scope == -2) {
        out = doc.settings.defaultRefnum;
        return kOK;
    }
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    out = list[0]->refnum;
    for (auto* o : list)
        if (o->refnum != out) {
            out = -1;
            break;
        }
    return kOK;
}

int32_t setRefnum(Document& doc, int32_t scope, int32_t refnum) {
    if (scope == -2) {
        doc.settings.defaultRefnum = refnum;
        return kOK;
    }
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    for (auto* o : list) o->refnum = refnum;
    doc.touch();
    return kOK;
}

int32_t boundary(Document& doc, int32_t scope, Rect& out) {
    out = {double(kUndefined), double(kUndefined), double(kUndefined), double(kUndefined)};
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    out = doc.bounds(list);
    return kOK;
}

int32_t move(Document& doc, int32_t scope, double left, double top) {
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    Rect b = doc.bounds(list);
    double dx = left - b.l, dy = top - b.t;
    if (left + b.width() > kMaxDocumentSize || top + b.height() > kMaxDocumentSize || left < -kMaxDocumentSize ||
        top < -kMaxDocumentSize)
        return kErrOutside;
    for (auto* o : list) o->moveBy(dx, dy);
    doc.touch();
    return kOK;
}

int32_t size(Document& doc, int32_t scope, double width, double height) {
    if ((width != -1 && width < 0) || (height != -1 && height < 0)) return kErrObjectSize;
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    for (auto* o : list) o->resizeTo(width, height);
    doc.touch();
    return kOK;
}

int32_t align(Document& doc, int32_t scope, int32_t horizontal, int32_t vertical) {
    if (scope > 0) return kErrScope;
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    Rect all = doc.bounds(list);
    for (auto* o : list) {
        Rect b = o->bounds.normalized();
        double dx = 0, dy = 0;
        switch (horizontal) {
            case 1: dx = all.l - b.l; break;
            case 2: dx = (all.l + all.r) / 2 - (b.l + b.r) / 2; break;
            case 3: dx = all.r - b.r; break;
            default: break;
        }
        switch (vertical) {
            case 1: dy = all.t - b.t; break;
            case 2: dy = (all.t + all.b) / 2 - (b.t + b.b) / 2; break;
            case 3: dy = all.b - b.b; break;
            default: break;
        }
        o->moveBy(dx, dy);
    }
    doc.touch();
    return kOK;
}

int32_t select(Document& doc, int32_t scope, int32_t action) {
    if (action < 0 || action > 2) return kErrScope;
    if (scope > 0 && !doc.find(scope)) return kErrObjectId;
    if (scope < -1) return kErrScope;
    doc.select(scope, action);
    return kOK;
}

// Attribute helpers ---------------------------------------------------------------------------

template <class T, class Get>
static void mergeField(bool& first, T& out, T value) {
    (void)sizeof(Get*);
    if (first) out = value;
    else if (out != value) out = T(-1);
}

static std::vector<Object*> attributeTargets(Document& doc, int32_t scope, int32_t& err) {
    if (scope == -3) {
        err = kOK;
        if (!doc.editing) {
            err = kErrNotEditing;
            return {};
        }
        Object* o = doc.find(doc.editing);
        if (!o) {
            err = kErrNotEditing;
            return {};
        }
        return {o};
    }
    return doc.resolve(scope, err);
}

// The text being edited and its highlighted characters [first, last).
static Object* editedText(Document& doc, int32_t& first, int32_t& last) {
    Object* o = doc.editing ? doc.find(doc.editing) : nullptr;
    if (!o || o->type != ObjectType::Text) return nullptr;
    int32_t n = int32_t(utf8Length(o->content));
    first = std::clamp(doc.highlightFirst, 0, n);
    last = std::clamp(doc.highlightLast, first, n);
    return o;
}

// Restyles characters [first, last) of a text object (font, size, style, colour).
static void styleRange(Object& o, int32_t first, int32_t last, const std::function<void(TextStyle&)>& fn) {
    auto styles = characterStyles(o, utf8Length(o.content));
    for (int32_t i = first; i < last && size_t(i) < styles.size(); ++i) fn(styles[size_t(i)]);
    setCharacterStyles(o, styles);
}

int32_t getText(Document& doc, int32_t scope, TextStyle& out) {
    out = {kUndefined, kUndefined, kUndefined, kUndefined, kUndefined};
    if (scope == -2) {
        out = doc.settings.defaultText;
        return kOK;
    }
    if (scope == -3) {
        // The selected characters: the first one's style (at the caret: the style typed there).
        int32_t a, b;
        Object* o = editedText(doc, a, b);
        if (!o) return kErrNotEditing;
        out = a < b ? characterStyles(*o, utf8Length(o->content))[size_t(a)] : styleAt(*o, a);
        out.justification = o->text.justification;
        return kOK;
    }
    int32_t err;
    auto list = attributeTargets(doc, scope, err);
    if (err) return err;
    bool first = true;
    for (auto* o : list) {
        const TextStyle& s = o->text;
        if (first) {
            out = s;
            first = false;
            continue;
        }
        if (out.font != s.font) out.font = -1;
        if (out.size != s.size) out.size = -1;
        if (out.style != s.style) out.style = -1;
        if (out.color != s.color) out.color = -1;
        if (out.justification != s.justification) out.justification = -1;
    }
    return kOK;
}

static void applyText(TextStyle& s, const TextStyle& in) {
    if (in.font != -1) s.font = in.font;
    if (in.size != -1) s.size = in.size;
    if (in.style != -1) s.style = in.style;
    if (in.color != -1) s.color = in.color;
    if (in.justification != -1) s.justification = in.justification;
}

static void applyTextDeep(Object& o, const TextStyle& in) {
    applyText(o.text, in);
    if (!o.runs.empty()) {
        // The whole object: its styled characters change too, keeping what is not set.
        TextStyle runIn = in;
        runIn.justification = -1;
        for (auto& r : o.runs) applyText(r.style, runIn);
        setCharacterStyles(o, characterStyles(o, utf8Length(o.content)));
    }
    if (o.chart) {
        for (auto& a : o.chart->axes) {
            applyText(a.labelText, in);
            applyText(a.titleText, in);
        }
        applyText(o.chart->legend.text, in);
    }
    for (auto& c : o.children) applyTextDeep(c, in);
}

int32_t setText(Document& doc, int32_t scope, const TextStyle& in) {
    if (in.size != -1 && (in.size < 1 || in.size > 1000)) return kErrFont;
    if (scope == -2) {
        applyText(doc.settings.defaultText, in);
        return kOK;
    }
    if (scope == -3) {
        // The selected characters; justification applies to the whole object.
        int32_t a, b;
        Object* o = editedText(doc, a, b);
        if (!o) return kErrNotEditing;
        TextStyle chars = in;
        chars.justification = -1;
        styleRange(*o, a, b, [&](TextStyle& s) { applyText(s, chars); });
        if (in.justification != -1) o->text.justification = in.justification;
        doc.touch();
        return kOK;
    }
    int32_t err;
    auto list = attributeTargets(doc, scope, err);
    if (err) return err;
    for (auto* o : list) applyTextDeep(*o, in);
    doc.touch();
    return kOK;
}

int32_t getLine(Document& doc, int32_t scope, LineStyle& out) {
    out = {kUndefined, kUndefined, double(kUndefined)};
    if (scope == -2) {
        out = doc.settings.defaultLine;
        return kOK;
    }
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    bool first = true;
    for (auto* o : list) {
        if (first) {
            out = o->line;
            first = false;
            continue;
        }
        if (out.pattern != o->line.pattern) out.pattern = -1;
        if (out.color != o->line.color) out.color = -1;
        if (out.width != o->line.width) out.width = -1;
    }
    return kOK;
}

static void applyLine(LineStyle& s, const LineStyle& in) {
    if (in.pattern != -1) s.pattern = in.pattern;
    if (in.color != -1) s.color = in.color;
    if (in.width != -1) s.width = in.width;
}

int32_t setLine(Document& doc, int32_t scope, const LineStyle& in) {
    if (in.pattern != -1 && (in.pattern < 1 || in.pattern > kPatternCount)) return kErrScope;
    if (scope == -2) {
        applyLine(doc.settings.defaultLine, in);
        return kOK;
    }
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    std::function<void(Object&)> apply = [&](Object& o) {
        applyLine(o.line, in);
        for (auto& c : o.children) apply(c);
    };
    for (auto* o : list) apply(*o);
    doc.touch();
    return kOK;
}

int32_t getFill(Document& doc, int32_t scope, FillStyle& out) {
    out = {kUndefined, kUndefined};
    if (scope == -2) {
        out = doc.settings.defaultFill;
        return kOK;
    }
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    bool first = true;
    for (auto* o : list) {
        if (first) {
            out = o->fill;
            first = false;
            continue;
        }
        if (out.pattern != o->fill.pattern) out.pattern = -1;
        if (out.color != o->fill.color) out.color = -1;
    }
    return kOK;
}

int32_t setFill(Document& doc, int32_t scope, const FillStyle& in) {
    if (in.pattern != -1 && (in.pattern < 1 || in.pattern > kPatternCount) && !isGradientPattern(in.pattern)) return kErrScope;
    if (scope == -2) {
        if (in.pattern != -1) doc.settings.defaultFill.pattern = in.pattern;
        if (in.color != -1) doc.settings.defaultFill.color = in.color;
        return kOK;
    }
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    std::function<void(Object&)> apply = [&](Object& o) {
        if (o.type == ObjectType::Line) return;
        if (in.pattern != -1) o.fill.pattern = in.pattern;
        if (in.color != -1) o.fill.color = in.color;
        for (auto& c : o.children) apply(c);
    };
    for (auto* o : list) apply(*o);
    doc.touch();
    return kOK;
}

int32_t getHighlight(Document& doc, int32_t& first, int32_t& last) {
    if (!doc.editing || !doc.find(doc.editing)) {
        first = last = kUndefined;
        return kErrNotEditing;
    }
    first = doc.highlightFirst;
    last = doc.highlightLast;
    return kOK;
}

static Object* firstTextTarget(Document& doc, int32_t scope) {
    if (scope > 0) return doc.find(scope);
    for (auto& o : doc.objects)
        if (scope == -1 || o.selected) return &o;
    return nullptr;
}

int32_t setHighlight(Document& doc, int32_t scope, int32_t first, int32_t last) {
    Object* o = firstTextTarget(doc, scope);
    if (!o || o->type != ObjectType::Text) return kOK;  // documented: does nothing
    int32_t n = int32_t(utf8Length(o->content));
    first = std::clamp(first, 0, n);
    last = std::clamp(last, first, n);
    doc.deselectAll();
    o->selected = true;
    doc.editing = o->id;
    doc.highlightFirst = first;
    doc.highlightLast = last;
    doc.touch();
    return kOK;
}

int32_t insertReference(Document& doc, int32_t scope, int32_t first, int32_t last, Reference reference) {
    Object* o = firstTextTarget(doc, scope);
    if (!o || o->type != ObjectType::Text) return kOK;
    if (o->references.size() >= 0x1900) return kErrCommand;  // private-use characters available
    uint32_t cp = kReferenceBase + uint32_t(o->references.size());
    std::string token{char(0xE0 | (cp >> 12)), char(0x80 | ((cp >> 6) & 0x3F)), char(0x80 | (cp & 0x3F))};
    int32_t n = int32_t(utf8Length(o->content));
    first = std::clamp(first, 0, n);
    last = std::clamp(last, first, n);
    doc.checkpoint();
    o->references.push_back(std::move(reference));
    o->content = utf8Substr(o->content, 0, size_t(first)) + token + utf8Substr(o->content, size_t(last), size_t(n - last));
    editRuns(*o, first, last, 1);
    doc.touch();
    return kOK;
}

// ---------------------------------------------------------------------------------------------
// Charts

Rect defaultChartFrame(const Document& doc, int32_t sizeMode) {
    double w = std::min(doc.settings.width, 588.0), h = std::min(doc.settings.height, 400.0);
    if (sizeMode == 3) {
        w = doc.settings.width;
        h = doc.settings.height;
    }
    return {10, 10, std::max(60.0, w - 10), std::max(60.0, h - 10)};
}

int32_t chartFromData(Document& doc, int32_t type, int32_t sizeMode, ChartData data, ChartSource source,
                      ObjectId& out) {
    out = 0;
    if (!isValidChartType(type)) return kErrChartType;
    if (sizeMode < 1 || sizeMode > 3) return kErrChartSizing;
    if (data.categoryCount() < 1) return kErrFewCategories;
    if (data.categoryCount() > kMaxCategories) return kErrManyCategories;
    if (data.seriesCount() < 1) return kErrFewSeries;
    if (data.seriesCount() > kMaxSeries) return kErrManySeries;
    if (data.values.size() != size_t(data.categoryCount()) * size_t(data.seriesCount())) return kErrArrayType;
    if (int32_t err = checkChartData(type, data)) return err;
    if (data.present.empty()) data.present.assign(data.values.size(), 1);
    Object o;
    o.type = ObjectType::Chart;
    o.bounds = defaultChartFrame(doc, sizeMode);
    o.fill = {kPatternNone, kWhite};
    o.line = {kPatternNone, kBlack, 1};
    o.text = doc.settings.defaultText;
    o.chart = std::make_unique<ChartSpec>();
    o.chart->type = type;
    o.chart->sizeMode = sizeMode;
    o.chart->options = ChartSpec::defaultOptions(type);
    o.chart->data = std::move(data);
    o.chart->source = std::move(source);
    o.chart->ensureSeriesStyles();
    if (is3D(type)) o.chart->legend.display = 0;
    out = addObject(doc, std::move(o));
    return out ? kOK : kErrTooManyObjects;
}

int32_t chartObject(Document& doc, ObjectId id, Object*& out) {
    out = nullptr;
    if (id == 0) {
        auto sel = doc.selection();
        for (auto* o : sel)
            if (o->type == ObjectType::Chart) {
                out = o;
                return kOK;
            }
        return sel.empty() ? kErrNoSelection : kErrWrongObjectType;
    }
    Object* o = doc.find(id);
    if (!o) return kErrObjectId;
    if (o->type != ObjectType::Chart || !o->chart) return kErrWrongObjectType;
    out = o;
    return kOK;
}

int32_t changeChartType(Document& doc, ObjectId id, int32_t type) {
    Object* o;
    if (int32_t err = chartObject(doc, id, o)) return err;
    if (!isValidChartType(type)) return kErrChartType;
    if (int32_t err = checkChartData(type, o->chart->data)) return err;
    o->chart->type = type;
    o->chart->resetOptions(type);
    o->chart->ensureSeriesStyles();
    doc.touch();
    return kOK;
}

int32_t partStyles(ChartSpec& c, int32_t partType, int32_t partSpecifics, PartStyles& out) {
    out = {};
    c.ensureSeriesStyles();
    auto axisIndex = [&](int32_t& idx) {
        idx = partSpecifics;
        return idx >= 0 && idx <= 3;  // 3: the second values axis
    };
    int32_t a;
    switch (partType) {
        case kPartPlot:
            if (partSpecifics >= 1 && partSpecifics <= 3 && is3D(c.type)) {
                out.fill = &c.wallFills[size_t(partSpecifics - 1)];
            } else {
                out.fill = &c.plotFill;
                out.line = &c.plotLine;
            }
            return kOK;
        case kPartLegend:
            out.fill = &c.legend.fill;
            out.line = &c.legend.line;
            out.text = &c.legend.text;
            return kOK;
        case kPartAxis:
            if (!axisIndex(a)) return kErrAxis;
            out.line = &c.axes[size_t(a)].line;
            out.text = &c.axes[size_t(a)].labelText;
            return kOK;
        case kPartLabel:
            if (!axisIndex(a)) return kErrAxis;
            out.text = &c.axes[size_t(a)].labelText;
            return kOK;
        case kPartTitle:
            if (!axisIndex(a)) return kErrAxis;
            out.text = &c.axes[size_t(a)].titleText;
            return kOK;
        case kPartMajorGrid:
            if (!axisIndex(a)) return kErrGrid;
            out.line = &c.axes[size_t(a)].majorGridLine;
            return kOK;
        case kPartMinorGrid:
            if (!axisIndex(a)) return kErrGrid;
            out.line = &c.axes[size_t(a)].minorGridLine;
            return kOK;
        case kPartTrend: {
            int32_t s = partSpecifics / 100;
            if (s < 1 || s > int32_t(c.series.size())) return kErrObjectIndex;
            out.line = &c.series[size_t(s - 1)].trend;
            return kOK;
        }
        case kPartLeader:
            out.line = &c.leaderLine;
            return kOK;
        case kPartConnector:
            out.line = &c.connectorLine;
            return kOK;
        case kPartBox: {
            int32_t s = partSpecifics / 100;
            if (s < 1 || s > int32_t(c.series.size())) return kErrObjectIndex;
            out.line = &c.series[size_t(s - 1)].box;
            return kOK;
        }
        case kPartSeries:
        case kPartValueLabels: {
            int32_t s = partSpecifics / 100;
            int32_t limit = int32_t(c.series.size());
            if (s < 1 || s > limit) return kErrObjectIndex;
            SeriesStyle& st = c.series[size_t(s - 1)];
            if (partType == kPartSeries) {
                out.fill = &st.fill;
                out.line = &st.line;
                out.text = &st.valueText;
            } else {
                out.text = &st.valueText;
            }
            return kOK;
        }
        default: return kErrNoAttribute;
    }
}

// ---------------------------------------------------------------------------------------------
// Area-level operations

int32_t areaToArea(Document& src, Document& dst, int32_t copyCode) {
    if (copyCode < 1 || copyCode > 3) return kErrAreaToAreaScope;
    if (copyCode & 1) dst.settings = src.settings;
    if (copyCode & 2) {
        for (const auto& o : src.objects) {
            Object copy = o;
            copy.id = 0;
            copy.selected = false;
            std::function<void(Object&)> renumber = [&](Object& x) {
                x.id = 0;
                for (auto& c : x.children) renumber(c);
            };
            renumber(copy);
            dst.add(std::move(copy));
        }
    }
    dst.touch();
    return kOK;
}

int32_t deleteObjects(Document& doc, int32_t scope) {
    int32_t err;
    auto list = doc.resolve(scope, err);
    if (err) return err;
    std::vector<ObjectId> ids;
    for (auto* o : list) ids.push_back(o->id);
    for (auto id : ids) doc.remove(id);
    return kOK;
}

namespace {
std::mutex gClipboardMutex;
std::vector<Object> gClipboard;

const int kSizes[] = {9, 10, 12, 14, 18, 24, 36, 48, 72};
const double kWidths[] = {0.25, 1, 2, 4, 6};

std::vector<ObjectId> selectedIds(Document& doc) {
    std::vector<ObjectId> ids;
    for (auto* o : doc.selection()) ids.push_back(o->id);
    return ids;
}

int32_t chartTypeForCommand(int32_t command) {
    switch (command) {
        case 12001: return kArea;
        case 12002: return kColumn;
        case 12003: return kLine;
        case 12004: return kScatter;
        case 12005: return kPie;
        case 12006: return kPictureChart;
        case 12007: return kPolar;
        case 12008: return kXY;
        case 12009: return kBubble;
        case 12010: return kWaterfall;
        case 12011: return kStock;
        case 12012: return kHistogram;
        case 12013: return kBoxPlot;
        case 12014: return kHeatMap;
        default: return (command >= 13001 && command <= 13006) ? 100 + (command - 13001) : 0;
    }
}

Object* selectedChart(Document& doc) {
    for (auto* o : doc.selection())
        if (o->type == ObjectType::Chart && o->chart) return o;
    return nullptr;
}

bool hasSelection(Document& doc) { return !doc.selection().empty(); }

}  // namespace

void setInternalClipboard(std::vector<Object> objects) {
    std::lock_guard<std::mutex> lock(gClipboardMutex);
    gClipboard = std::move(objects);
}

std::vector<Object> internalClipboard() {
    std::lock_guard<std::mutex> lock(gClipboardMutex);
    return gClipboard;
}

Alert alertFor(Area& area, int32_t command) {
    Document& doc = area.doc;
    if (area.offscreen) return Alert::None;
    if (int32_t type = chartTypeForCommand(command)) {
        Object* chart = selectedChart(doc);
        return doc.settings.changeAlert && chart && chart->chart->type != type ? Alert::ChangeType : Alert::None;
    }
    if (command == kCommandNew || command == kCommandOpen)
        return doc.settings.saveAlert && doc.dirty ? Alert::Save : Alert::None;
    return Alert::None;
}

size_t axisForCommand(int32_t command, int32_t chartType) {
    int32_t item = (command % 1000) - 1;  // 0, 1, 2
    if (item == 0) return 0;
    if (item == 1) return is3D(chartType) ? 1 : 2;
    return 2;
}

namespace {
std::mutex gStructureMutex;
std::vector<TableInfo> gStructure;

// The reference characters in [first, last) of a text's content: their reference indices.
std::vector<size_t> referencesIn(const Object& o, int32_t first, int32_t last) {
    std::vector<size_t> out;
    int32_t index = 0;
    for (size_t i = 0; i < o.content.size(); ++index) {
        unsigned char c = static_cast<unsigned char>(o.content[i]);
        size_t n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
        if (index >= first && index < last && n == 3 && i + 2 < o.content.size()) {
            uint32_t cp = (uint32_t(c & 0x0F) << 12) | (uint32_t(o.content[i + 1] & 0x3F) << 6) |
                          uint32_t(o.content[i + 2] & 0x3F);
            if (cp >= kReferenceBase && cp < kReferenceBase + o.references.size()) out.push_back(cp - kReferenceBase);
        }
        i += n;
    }
    return out;
}
}  // namespace

void setStructure(std::vector<TableInfo> tables) {
    std::lock_guard<std::mutex> lock(gStructureMutex);
    gStructure = std::move(tables);
}

std::vector<TableInfo> structure() {
    std::lock_guard<std::mutex> lock(gStructureMutex);
    return gStructure;
}

int32_t pasteField(Document& doc, const TableInfo& table, const FieldInfo& field) {
    Reference r;
    r.kind = Reference::Kind::Field;
    r.table = table.number;
    r.field = field.number;
    r.label = "«[" + table.name + "]" + field.name + "»";
    int32_t first, last;
    if (Object* o = editedText(doc, first, last)) {
        int32_t err = insertReference(doc, o->id, first, last, r);
        doc.highlightFirst = doc.highlightLast = first + 1;
        return err;
    }
    // A new text object, near the top left of the document.
    doc.checkpoint();
    ObjectId id = 0;
    if (int32_t err = drawText(doc, Rect{20, 20, 260, 44}, "", id)) return err;
    Object* o = doc.find(id);
    o->references.push_back(r);
    uint32_t cp = kReferenceBase;
    o->content = std::string{char(0xE0 | (cp >> 12)), char(0x80 | ((cp >> 6) & 0x3F)), char(0x80 | (cp & 0x3F))};
    doc.deselectAll();
    o->selected = true;
    doc.touch();
    return kOK;
}

Reference* selectedReference(Document& doc) {
    int32_t first, last;
    Object* o = editedText(doc, first, last);
    if (!o) return nullptr;
    auto refs = referencesIn(*o, first, std::max(last, first + 1));
    return refs.size() == 1 ? &o->references[refs[0]] : nullptr;
}

void setReferenceFormat(Reference& r, const std::string& format) {
    // The label without a previous format: «name» or «name; format».
    std::string base = r.label;
    if (base.size() >= 4 && base.compare(0, 2, "«") == 0) base = base.substr(2);
    if (base.size() >= 2 && base.compare(base.size() - 2, 2, "»") == 0) base.resize(base.size() - 2);
    if (!r.format.empty()) {
        size_t at = base.rfind("; " + r.format);
        if (at != std::string::npos && at + 2 + r.format.size() == base.size()) base.resize(at);
    }
    r.format = format;
    r.label = "«" + base + (format.empty() ? std::string() : "; " + format) + "»";
}

int32_t referenceSelection(Document& doc) {
    int32_t first, last;
    Object* o = editedText(doc, first, last);
    if (!o) return kErrNotEditing;
    if (first >= last || !referencesIn(*o, first, last).empty()) return kErrItemDisabled;
    Reference r;
    r.kind = Reference::Kind::Expression;
    r.expression = utf8Substr(o->content, size_t(first), size_t(last - first));
    r.label = "«" + r.expression + "»";
    int32_t err = insertReference(doc, o->id, first, last, r);
    doc.highlightFirst = doc.highlightLast = first + 1;
    return err;
}

int32_t unreferenceSelection(Document& doc) {
    int32_t first, last;
    Object* o = editedText(doc, first, last);
    if (!o) return kErrNotEditing;
    if (referencesIn(*o, first, last).empty()) return kErrItemDisabled;
    doc.checkpoint();
    // Each reference becomes what it shows: its value, or its label without « and ».
    bool values = doc.settings.showValues != 0;
    std::string before = utf8Substr(o->content, 0, size_t(first));
    std::string middle = utf8Substr(o->content, size_t(first), size_t(last - first));
    std::string after = utf8Substr(o->content, size_t(last), std::string::npos);
    Object probe = *o;
    probe.content = middle;
    std::string shown;
    if (values) {
        shown = displayText(probe, true);
    } else {
        for (auto& r : probe.references) {
            std::string label = r.label;
            if (label.compare(0, 2, "«") == 0) label = label.substr(2);
            if (label.size() >= 2 && label.compare(label.size() - 2, 2, "»") == 0) label.resize(label.size() - 2);
            r.label = label;
        }
        shown = displayText(probe, false);
    }
    o->content = before + shown + after;
    int32_t inserted = int32_t(utf8Length(shown));
    editRuns(*o, first, last, inserted);
    doc.highlightFirst = first;
    doc.highlightLast = first + inserted;
    doc.touch();
    return kOK;
}

MenuItem menuStatus(Area& area, int32_t command) {
    Document& doc = area.doc;
    MenuItem m;
    bool sel = hasSelection(doc);
    Object* chart = selectedChart(doc);
    // Names come from the string table ("cmd.<code>") in the area's language.
    int32_t lang = i18n::languageFor(doc);
    auto names = [&](int32_t c) -> std::string {
        std::string key = "cmd." + std::to_string(c);
        return i18n::has(key) ? i18n::tr(key, lang) : std::string();
    };
    m.name = names(command);
    if (command == kCommandShowValues) {
        // The item names the mode it switches to (as in the CT PRINT MERGE example).
        m.name = i18n::tr(doc.settings.showValues ? "cmd.6006.references" : "cmd.6006", lang);
        m.available = true;
        m.checked = doc.settings.showValues != 0;
    } else if (command >= 1 && command <= 7) {
        m.available = true;
        m.checked = area.tool == command;
    } else if (command == 1001) {
        m.available = true;
    } else if (command == 2001) {
        m.available = doc.canUndo();
    } else if (command == 2003 || command == 2004 || command == 2006 || command == 2007) {
        m.available = sel;
    } else if (command == 2005) {
        m.available = !internalClipboard().empty();
    } else if (command == 2009) {
        m.available = !doc.objects.empty();
    } else if (command == 4014) {
        m.available = chart != nullptr;
    } else if (command == 5010) {
        m.available = sel;
    } else if ((command >= 9001 && command <= 9006) || (command >= 11001 && command <= 11003) ||
               (command >= 10001 && command <= 10256) || (command >= 7001 && command <= 7999) ||
               (command >= 8001 && command <= 8009)) {
        m.available = sel;
        if (command >= 10001 && command <= 10256) m.name = i18n::tr("cmd.color", lang, "n", std::to_string(command - 10000));
        if (command >= 7001 && command <= 7999) m.name = FontTable::shared().name(command - 7000);
        if (command >= 8001 && command <= 8009) m.name = std::to_string(kSizes[command - 8001]);
    } else if (chartTypeForCommand(command)) {
        // A type whose data convention the chart's data doesn't fit is unavailable (bubble, stock...).
        m.available = chart != nullptr && checkChartData(chartTypeForCommand(command), chart->chart->data) == kOK;
        m.checked = chart && chart->chart->type == chartTypeForCommand(command);
    } else if ((command >= 15001 && command <= 15003) || (command >= 14001 && command <= 14003) ||
               (command >= 16001 && command <= 16003)) {
        // The third item is for 3D charts only; the second names the series axis of a 3D chart.
        bool third = command % 1000 == 3, three = chart && is3D(chart->chart->type);
        m.available = chart != nullptr && (!third || three) && (command < 15000 ? !area.offscreen : true);
        if (command % 1000 == 2 && three) m.name = i18n::tr("cmd." + std::to_string(command) + ".3d", lang);
        if (command >= 15001 && command <= 15003)
            m.checked = chart && chart->chart->axes[axisForCommand(command, chart->chart->type)].majorGrid;
    } else if (command == 2011) {
        m.available = !area.offscreen;
    } else if (command == 6001 || command == 4002 || command == 1010) {
        m.available = !area.offscreen && !structure().empty();
    } else if (command == 6002) {
        m.available = !area.offscreen && selectedReference(doc) != nullptr;
    } else if (command == 6003 || command == 6004) {
        int32_t a, b;
        Object* o = editedText(doc, a, b);
        bool refs = o && !referencesIn(*o, a, b).empty();
        m.available = o && a < b && (command == 6004 ? refs : !refs);
    } else if (command == 4007 || command == 4009 || command == 4010 || command == 4017) {
        m.available = chart != nullptr && !area.offscreen;
    } else if (command == 4012) {
        m.available = chart != nullptr && is3D(chart->chart->type) && !area.offscreen;
    } else if (command == 24006) {
        m.available = doc.selection().size() >= 2 && !area.offscreen;
    } else if (command >= 17001 && command <= 17005) {
        static const int items[] = {1, 3, 2, 6, 9};
        m.available = !area.offscreen;
        auto it = doc.settings.display.find(items[command - 17001]);
        m.checked = it != doc.settings.display.end() && it->second;
    } else if ((command >= 18001 && command <= 18036) || (command >= 19001 && command <= 19256) ||
               (command >= 20001 && command <= 20036) || (command >= 21001 && command <= 21256) ||
               (command >= 22001 && command <= 22005) || (command >= 23001 && command <= 23004)) {
        m.available = sel;
    } else if (command >= 24001 && command <= 24004) {
        m.available = sel;
    } else if (command == 24008) {
        m.available = doc.selection().size() >= 2;
    } else if (command == 24009) {
        m.available = false;
        for (auto* o : doc.selection())
            if (o->type == ObjectType::Group) m.available = true;
    } else if (command == kCommandExportSelection) {
        m.available = sel;  // performed by the plugin layer (Select document)
    } else if (isFileCommand(command)) {
        m.available = true;  // performed by the plugin layer (Select document)
    } else if (command == kCommandFullWindow) {
        m.available = !area.offscreen;
    } else if (command == kCommandSaveTemplate) {
        m.available = !area.offscreen;  // templates belong to areas on forms
    } else if (command == kCommandOtherSize || command == kCommandOtherWidth) {
        m.available = sel && !area.offscreen;  // dialogs need an area on screen
    } else if (command == kCommandPrint || command == kCommandPageSetup) {
        m.available = true;  // performed by the plugin layer (system dialogs and printing)
    } else {
        m.available = false;  // dialogs, files, page setup and database items are not available here
    }
    if (doc.settings.expertMode && doc.settings.expertDisabled.count(command)) m.available = false;
    return m;
}

double selectionTextSize(const Document& doc) {
    for (const auto& o : doc.objects)
        if (o.selected) return o.text.size;
    return doc.settings.defaultText.size;
}

double selectionLineWidth(const Document& doc) {
    for (const auto& o : doc.objects)
        if (o.selected) return o.line.width;
    return doc.settings.defaultLine.width;
}

int32_t setSelectionTextSize(Document& doc, double size) {
    if (!(size >= 1 && size <= 1000)) return kErrNoAttribute;
    int32_t a, b;
    if (Object* o = editedText(doc, a, b); o && a < b) {
        doc.checkpoint();
        styleRange(*o, a, b, [&](TextStyle& s) { s.size = int32_t(std::lround(size)); });
        doc.touch();
        return kOK;
    }
    if (doc.selection().empty()) return kErrNoSelection;
    doc.checkpoint();
    for (auto* o : doc.selection()) applyTextDeep(*o, TextStyle{-1, int32_t(std::lround(size)), -1, -1, -1});
    doc.touch();
    return kOK;
}

int32_t setSelectionLineWidth(Document& doc, double width) {
    if (!(width >= 0 && width <= 100)) return kErrNoAttribute;
    if (doc.selection().empty()) return kErrNoSelection;
    doc.checkpoint();
    for (auto* o : doc.selection()) o->line.width = width;
    doc.touch();
    return kOK;
}

void applyPageSetup(Document& doc, const PageSetup& page) {
    doc.checkpoint();
    doc.settings.page = page;
    if (page.valid()) {
        doc.settings.width = std::max(1.0, page.paperWidth - page.left - page.right);
        doc.settings.height = std::max(1.0, page.paperHeight - page.top - page.bottom);
    }
    doc.touch();
}

Rect printPageRect(const Document& doc) {
    const PageSetup& page = doc.settings.page;
    if (!page.valid()) return {0, 0, doc.settings.width, doc.settings.height};
    return {-page.left, -page.top, page.paperWidth - page.left, page.paperHeight - page.top};
}

int32_t doCommand(Area& area, int32_t command) {
    Document& doc = area.doc;
    MenuItem status = menuStatus(area, command);
    if (status.name.empty() && !(command >= 7001 && command <= 7999) && !(command >= 10001 && command <= 10256) &&
        !(command >= 18001 && command <= 23004) && !(command >= 15001 && command <= 15003) &&
        !(command >= 8001 && command <= 8010))
        return kErrCommand;
    if (!status.available) return kErrItemDisabled;
    auto ids = selectedIds(doc);
    auto styleSelection = [&](auto fn) {
        doc.checkpoint();
        for (auto* o : doc.selection()) fn(*o);
        doc.touch();
    };
    // Font, size, style and colour items act on the highlighted characters of the text being
    // edited, when there are any; otherwise on the selected objects (all their characters).
    {
        int32_t a, b;
        Object* edited = editedText(doc, a, b);
        bool range = edited && a < b;
        bool textItem = (command >= 9001 && command <= 9006) || (command >= 10001 && command <= 10256) ||
                        (command >= 7001 && command <= 7999) || (command >= 8001 && command <= 8009);
        if (textItem) {
            std::function<void(TextStyle&)> fn;
            if (command >= 9001 && command <= 9006) {
                static const int32_t bits[] = {0, kStyleBold, kStyleItalic, kStyleUnderline, kStyleOutline, kStyleShadow};
                int32_t bit = bits[command - 9001];
                // A style toggles from the first character: on for all, or off for all.
                TextStyle at = range ? characterStyles(*edited, utf8Length(edited->content))[size_t(a)]
                                     : (doc.selection().empty() ? TextStyle{} : doc.selection().front()->text);
                bool on = bit != 0 && !(at.style & bit);
                fn = [=](TextStyle& s) { s.style = bit == 0 ? 0 : on ? (s.style | bit) : (s.style & ~bit); };
            } else if (command >= 10001) {
                Color c = indexToColor(command - 10000);
                fn = [=](TextStyle& s) { s.color = c; };
            } else if (command >= 8001) {
                int32_t size = kSizes[command - 8001];
                fn = [=](TextStyle& s) { s.size = size; };
            } else {
                int32_t font = command - 7000;
                fn = [=](TextStyle& s) { s.font = font; };
            }
            doc.checkpoint();
            if (range) {
                styleRange(*edited, a, b, fn);
            } else {
                for (auto* o : doc.selection()) {
                    fn(o->text);
                    for (auto& r : o->runs) fn(r.style);
                    if (!o->runs.empty()) setCharacterStyles(*o, characterStyles(*o, utf8Length(o->content)));
                }
            }
            doc.touch();
            return kOK;
        }
    }
    if (command >= 1 && command <= 7) {
        area.tool = command;
        return kOK;
    }
    switch (command) {
        case 1001: {
            doc.checkpoint();
            DocumentSettings settings = doc.settings;
            doc.objects.clear();
            doc.settings = settings;
            doc.editing = 0;
            doc.touch();
            doc.dirty = false;  // a new document has no unsaved changes, and no file yet
            area.path.clear();
            return kOK;
        }
        case 2001: return doc.undo() ? kOK : kErrItemDisabled;
        case 2003:
        case 2004: {
            std::vector<Object> copies;
            for (auto* o : doc.selection()) copies.push_back(*o);
            setInternalClipboard(std::move(copies));
            if (command == 2003) {
                doc.checkpoint();
                doc.removeSelected();
            }
            return kOK;
        }
        case 2005: {
            doc.checkpoint();
            doc.deselectAll();
            for (auto o : internalClipboard()) {
                std::function<void(Object&)> renumber = [&](Object& x) {
                    x.id = 0;
                    for (auto& c : x.children) renumber(c);
                };
                renumber(o);
                o.moveBy(10, 10);
                o.selected = true;
                doc.add(std::move(o));
            }
            return kOK;
        }
        case 2006: doc.checkpoint(); doc.removeSelected(); return kOK;
        case 2007: {
            doc.checkpoint();
            std::vector<Object> copies;
            for (auto* o : doc.selection()) copies.push_back(*o);
            doc.deselectAll();
            for (auto& o : copies) {
                std::function<void(Object&)> renumber = [&](Object& x) {
                    x.id = 0;
                    for (auto& c : x.children) renumber(c);
                };
                renumber(o);
                o.moveBy(10, 10);
                o.selected = true;
                doc.add(std::move(o));
            }
            return kOK;
        }
        case 6003: return referenceSelection(doc);
        case 6004: return unreferenceSelection(doc);
        case 2009: {
            // While text is edited: all of its characters.
            int32_t a, b;
            if (Object* o = editedText(doc, a, b)) {
                doc.highlightFirst = 0;
                doc.highlightLast = int32_t(utf8Length(o->content));
                doc.touch();
                return kOK;
            }
            doc.select(-1, 1);
            return kOK;
        }
        case 4014: return kOK;
        case kCommandShowValues:
            doc.settings.showValues = doc.settings.showValues ? 0 : 1;
            doc.touch();
            return kOK;
        case 5010:
            styleSelection([](Object& o) {
                if (o.type == ObjectType::Rectangle) o.corner = o.corner > 0 ? 0 : 8;
            });
            return kOK;
        case 24001: doc.checkpoint(); doc.bringToFront(ids); return kOK;
        case 24002: doc.checkpoint(); doc.sendToBack(ids); return kOK;
        case 24003: doc.checkpoint(); doc.moveForward(ids); return kOK;
        case 24004: doc.checkpoint(); doc.moveBackward(ids); return kOK;
        case 24008: doc.checkpoint(); return doc.group(ids) ? kOK : kErrItemDisabled;
        case 24009:
            doc.checkpoint();
            for (auto id : ids) doc.ungroup(id);
            return kOK;
        default: break;
    }
    if (command >= 11001 && command <= 11003) {
        styleSelection([&](Object& o) { o.text.justification = command - 11001; });
        return kOK;
    }
    if (command >= 18001 && command <= 18036) {
        styleSelection([&](Object& o) { o.fill.pattern = command - 18000; });
        return kOK;
    }
    if (command >= 19001 && command <= 19256) {
        Color c = indexToColor(command - 19000);
        styleSelection([&](Object& o) { o.fill.color = c; });
        return kOK;
    }
    if (command >= 20001 && command <= 20036) {
        styleSelection([&](Object& o) { o.line.pattern = command - 20000; });
        return kOK;
    }
    if (command >= 21001 && command <= 21256) {
        Color c = indexToColor(command - 21000);
        styleSelection([&](Object& o) { o.line.color = c; });
        return kOK;
    }
    if (command >= 22001 && command <= 22005) {
        styleSelection([&](Object& o) { o.line.width = kWidths[command - 22001]; });
        return kOK;
    }
    if (command >= 23001 && command <= 23004) {
        styleSelection([&](Object& o) {
            if (o.type == ObjectType::Line) o.arrow = command - 23001;
        });
        return kOK;
    }
    if (int32_t type = chartTypeForCommand(command)) {
        doc.checkpoint();
        return changeChartType(doc, selectedChart(doc)->id, type);
    }
    if (command >= 15001 && command <= 15003) {
        doc.checkpoint();
        Object* chart = selectedChart(doc);
        auto& axis = chart->chart->axes[axisForCommand(command, chart->chart->type)];
        axis.majorGrid = !axis.majorGrid;
        doc.touch();
        return kOK;
    }
    if (command >= 17001 && command <= 17005) {
        static const int items[] = {1, 3, 2, 6, 9};
        int32_t& v = doc.settings.display[items[command - 17001]];
        v = v ? 0 : 1;
        doc.touch();
        return kOK;
    }
    return kErrCommand;
}

}  // namespace ct::api

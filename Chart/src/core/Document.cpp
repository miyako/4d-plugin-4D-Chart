#include "Document.h"

#include <algorithm>
#include <cmath>

namespace ct {

using json::Value;

bool isValidChartType(int32_t t) { return (t >= 1 && t <= kHeatMap) || (t >= 100 && t <= 105); }

int32_t checkChartData(int32_t type, const ChartData& data) {
    int32_t ns = data.seriesCount();
    switch (type) {
        case kBubble: return ns % 2 ? kErrFewSeries : kOK;  // pairs of Y and size
        case kWaterfall: return ns > 1 ? kErrManySeries : kOK;
        case kStock: return ns < 2 ? kErrFewSeries : ns > 4 ? kErrManySeries : kOK;
        default: return kOK;
    }
}

bool ChartData::has(int32_t s, int32_t c) const {
    size_t i = size_t(s) * categories.size() + size_t(c);
    return s >= 0 && c >= 0 && c < categoryCount() && s < seriesCount() && i < values.size() &&
           (present.empty() || present[i] != 0);
}

double ChartData::value(int32_t s, int32_t c) const {
    size_t i = size_t(s) * categories.size() + size_t(c);
    return i < values.size() ? values[i] : 0.0;
}

std::vector<int32_t> ChartSpec::defaultOptions(int32_t type) {
    switch (type) {
        case kArea: return {0, 0};
        case kColumn: return {0, 0, 0, 30};
        case kLine: return {0, 0, 1};
        case kScatter: return {0, 0};
        case kPie: return {0};
        case kPictureChart: return {0, 0, 0, 30, 1, 2, 1, 2};
        case kPolar: return {};
        case kXY: return {1, 1, 0};
        case kBubble: return {15, 0};       // max diameter (% of the plot), negative sizes
        case kWaterfall: return {0, 1, 30}; // orientation, total bar, gap
        case kStock: return {0};            // style
        case kHistogram: return {0, 0, 0};  // bins (0: Sturges), cumulative, percent
        case kBoxPlot: return {1, 1, 0};    // whiskers 1.5 x IQR, outliers, mean marker
        case kHeatMap: return {0, 0};       // colour scale, values in cells
        case k3DColumn: return {0, 0, 70, 70, 0};
        case k3DLine: return {0, 70};
        case k3DArea: return {0, 70};
        case k3DSurface: return {0};
        case k3DTriangle: return {0, 0, 0, 70};
        case k3DSpike: return {0};
        default: return {};
    }
}

int32_t ChartSpec::option(size_t element, int32_t fallback) const {
    if (element == 0 || element > options.size()) return fallback;
    return options[element - 1];
}

namespace {

// Range check for the extension elements implemented so far; the others are stored as given.
bool validExtension(size_t element, int32_t value) {
    auto in = [&](int32_t lo, int32_t hi) { return value >= lo && value <= hi; };
    switch (element) {
        case 21: return in(0, 1);                     // logarithmic values axis
        case 22: return in(0, 1);                     // logarithmic second values axis
        case 23: return in(0, 2);                     // line shape
        case 24: return in(0, 5);                     // point markers
        case 25: return in(0, 2);                     // trend line
        case 26: return value == 0 || in(2, 100);     // moving average period (0 = default 3)
        case 27: return in(0, 90);                    // donut hole, percent of the radius
        case 28: return in(0, 20);                    // column corner radius, points
        case 29: return in(0, 1);                     // pie leader lines
        case 30: case 31: return value >= 0;          // series bit masks (series 1-31)
        case ChartSpec::kOptionPalette: return in(0, ChartSpec::kPaletteCount - 1);
        case ChartSpec::kOption3DLighting: return in(0, 1);
        case ChartSpec::kOption3DProjection: return in(0, 1);
        case ChartSpec::kOption3DShape: return in(0, 3);
        case ChartSpec::kOption3DSurfaceColors: return in(0, 1);
        case ChartSpec::kOption3DSmoothing: return in(0, 3);
        case ChartSpec::kOption3DSurfaceExtras: return in(0, 7);
        case ChartSpec::kOption3DShadow: return in(0, 1);
        default: return true;                         // not yet used: stored as given
    }
}

// Range check for the type options (elements 1-8) of the extension types; legacy types keep
// whatever they are given, as before.
bool validTypeOption(int32_t type, size_t element, int32_t value) {
    auto in = [&](int32_t lo, int32_t hi) { return value >= lo && value <= hi; };
    switch (type) {
        case kBubble: return element == 1 ? in(1, 100) : in(0, 1);
        case kWaterfall: return element == 3 ? in(0, 100) : in(0, 1);
        case kStock: return in(0, 2);
        case kHistogram: return element == 1 ? in(0, 200) : in(0, 1);
        case kBoxPlot: case kHeatMap: return in(0, 1);
        default: return true;
    }
}

}  // namespace

Color ChartSpec::paletteColor(int32_t palette, size_t index) {
    static const Color palettes[kPaletteCount][10] = {
        // 0: the plugin's default
        {makeColor(0x1F, 0x6F, 0xB4), makeColor(0xE8, 0x7A, 0x1E), makeColor(0x2E, 0x9E, 0x47), makeColor(0xCF, 0x2E, 0x2E),
         makeColor(0x8A, 0x5C, 0xB8), makeColor(0x8C, 0x56, 0x4B), makeColor(0xD9, 0x67, 0xB5), makeColor(0x7F, 0x7F, 0x7F),
         makeColor(0xB5, 0xB8, 0x22), makeColor(0x17, 0xB0, 0xC4)},
        // 1: the classic Macintosh 16-colour system palette, colours first
        {makeColor(0xDD, 0x08, 0x06), makeColor(0x1F, 0xB7, 0x14), makeColor(0x00, 0x00, 0xD4), makeColor(0xFC, 0xF3, 0x05),
         makeColor(0xF2, 0x08, 0x84), makeColor(0x02, 0xAB, 0xEA), makeColor(0xFF, 0x64, 0x03), makeColor(0x56, 0x2C, 0x05),
         makeColor(0x00, 0x64, 0x11), makeColor(0x46, 0x00, 0xA5)},
        // 2: colour-blind safe (Okabe & Ito), then two greys
        {makeColor(0xE6, 0x9F, 0x00), makeColor(0x56, 0xB4, 0xE9), makeColor(0x00, 0x9E, 0x73), makeColor(0xF0, 0xE4, 0x42),
         makeColor(0x00, 0x72, 0xB2), makeColor(0xD5, 0x5E, 0x00), makeColor(0xCC, 0x79, 0xA7), makeColor(0x00, 0x00, 0x00),
         makeColor(0x80, 0x80, 0x80), makeColor(0xC0, 0xC0, 0xC0)},
        // 3: greys, alternating dark and light for contrast between neighbours
        {makeColor(0x33, 0x33, 0x33), makeColor(0x99, 0x99, 0x99), makeColor(0x66, 0x66, 0x66), makeColor(0xCC, 0xCC, 0xCC),
         makeColor(0x4D, 0x4D, 0x4D), makeColor(0xB3, 0xB3, 0xB3), makeColor(0x1A, 0x1A, 0x1A), makeColor(0x80, 0x80, 0x80),
         makeColor(0xE0, 0xE0, 0xE0), makeColor(0x5A, 0x5A, 0x5A)},
        // 4: pastel (ColorBrewer Pastel1, then two more)
        {makeColor(0xFB, 0xB4, 0xAE), makeColor(0xB3, 0xCD, 0xE3), makeColor(0xCC, 0xEB, 0xC5), makeColor(0xDE, 0xCB, 0xE4),
         makeColor(0xFE, 0xD9, 0xA6), makeColor(0xFF, 0xFF, 0xCC), makeColor(0xE5, 0xD8, 0xBD), makeColor(0xFD, 0xDA, 0xEC),
         makeColor(0xF2, 0xF2, 0xF2), makeColor(0xC6, 0xDB, 0xEF)},
    };
    int32_t p = palette >= 0 && palette < kPaletteCount ? palette : 0;
    return palettes[p][index % 10];
}

int32_t ChartSpec::setOptions(const std::vector<int32_t>& codes) {
    for (size_t e = kExtensionFirst; e <= kExtensionLast && e <= codes.size(); ++e)
        if (!validExtension(e, codes[e - 1])) return kErrNoAttribute;
    size_t legacyCount = defaultOptions(type).size();
    for (size_t e = 1; e <= legacyCount && e <= codes.size(); ++e)
        if (!validTypeOption(type, e, codes[e - 1])) return kErrNoAttribute;
    int32_t oldPalette = option(kOptionPalette, 0);
    std::vector<int32_t> next = defaultOptions(type);
    for (size_t i = 0; i < next.size() && i < codes.size(); ++i) next[i] = codes[i];
    if (codes.size() >= kExtensionFirst) {
        next.resize(kExtensionLast, 0);
        for (size_t e = kExtensionFirst; e <= kExtensionLast && e <= codes.size(); ++e) next[e - 1] = codes[e - 1];
    } else if (options.size() >= kExtensionFirst) {
        // A legacy-length array leaves the extension block as it was.
        next.resize(kExtensionLast, 0);
        for (size_t e = kExtensionFirst; e <= kExtensionLast; ++e) next[e - 1] = options[e - 1];
    }
    options = next;
    int32_t newPalette = option(kOptionPalette, 0);
    if (newPalette != oldPalette) {
        // Series still in the previous palette's colours take the new palette's; colours set
        // explicitly (CT SET CHART FILL/LINE ATTRIBUTES) stay.
        for (size_t i = 0; i < series.size(); ++i) {
            Color before = paletteColor(oldPalette, i), after = paletteColor(newPalette, i);
            if (series[i].fill.color == before) series[i].fill.color = after;
            if (series[i].line.color == before) series[i].line.color = after;
            if (series[i].trend.color == before) series[i].trend.color = after;
        }
    }
    return kOK;
}

std::vector<int32_t> ChartSpec::optionsForGet() const {
    size_t legacy = defaultOptions(type).size();
    bool extended = false;
    for (size_t e = kExtensionFirst; e <= kExtensionLast && e <= options.size(); ++e)
        if (options[e - 1] != 0) extended = true;
    if (extended) return options;
    return std::vector<int32_t>(options.begin(), options.begin() + std::min(legacy, options.size()));
}

void ChartSpec::resetOptions(int32_t newType) {
    std::vector<int32_t> next = defaultOptions(newType);
    if (options.size() >= kExtensionFirst) {
        next.resize(kExtensionLast, 0);
        for (size_t e = kExtensionFirst; e <= kExtensionLast; ++e) next[e - 1] = options[e - 1];
    }
    options = next;
}

void ChartSpec::ensureSeriesStyles() {
    // Pie slices are categories, other charts color by series.
    size_t needed = size_t(std::max(data.seriesCount(), type == kPie ? data.categoryCount() : 0));
    // Waterfall bars take series styles 1-3 (increase, decrease, total), stock styles 1-2 (up, down).
    if (type == kWaterfall) needed = std::max<size_t>(needed, 3);
    if (type == kStock || type == kHeatMap) needed = std::max<size_t>(needed, 2);  // heat map: the scale's colours
    int32_t palette = option(kOptionPalette, 0);
    while (series.size() < needed) {
        SeriesStyle s;
        Color c = paletteColor(palette, series.size());
        s.fill = {kPatternSolid, c};
        s.line = {kPatternSolid, c, 2};
        s.trend = SeriesStyle::defaultTrend(c);
        series.push_back(s);
    }
}

Object::Object(const Object& o)
    : id(o.id), type(o.type), bounds(o.bounds), refnum(o.refnum), selected(o.selected), text(o.text),
      line(o.line), fill(o.fill), corner(o.corner), arrow(o.arrow), content(o.content), references(o.references), runs(o.runs), points(o.points),
      image(o.image), imageWidth(o.imageWidth), imageHeight(o.imageHeight),
      chart(o.chart ? std::make_unique<ChartSpec>(*o.chart) : nullptr), children(o.children) {}

Object& Object::operator=(const Object& o) {
    if (this != &o) {
        Object copy(o);
        *this = std::move(copy);
    }
    return *this;
}

void Object::moveBy(double dx, double dy) {
    bounds = bounds.offset(dx, dy);
    for (auto& p : points) {
        p.x += dx;
        p.y += dy;
    }
    for (auto& c : children) c.moveBy(dx, dy);
}

void Object::resizeTo(double width, double height) {
    Rect old = bounds;
    double w = width < 0 ? old.width() : width;
    double h = height < 0 ? old.height() : height;
    double sx = old.width() != 0 ? w / old.width() : 1.0;
    double sy = old.height() != 0 ? h / old.height() : 1.0;
    for (auto& p : points) {
        p.x = old.l + (p.x - old.l) * sx;
        p.y = old.t + (p.y - old.t) * sy;
    }
    for (auto& c : children) {
        Rect cb = c.bounds;
        double nl = old.l + (cb.l - old.l) * sx, nt = old.t + (cb.t - old.t) * sy;
        c.moveBy(nl - cb.l, nt - cb.t);
        c.resizeTo(cb.width() * sx, cb.height() * sy);
    }
    bounds = {old.l, old.t, old.l + w, old.t + h};
}

// ---------------------------------------------------------------------------------------------
// Lookup and scope

static Object* findIn(std::vector<Object>& list, ObjectId id) {
    for (auto& o : list) {
        if (o.id == id) return &o;
        if (!o.children.empty())
            if (Object* f = findIn(o.children, id)) return f;
    }
    return nullptr;
}

Object* Document::find(ObjectId id) { return findIn(objects, id); }
const Object* Document::find(ObjectId id) const { return const_cast<Document*>(this)->find(id); }

static Object* parentIn(std::vector<Object>& list, ObjectId id) {
    for (auto& o : list) {
        for (auto& c : o.children)
            if (c.id == id) return &o;
        if (Object* f = parentIn(o.children, id)) return f;
    }
    return nullptr;
}

Object* Document::parentGroup(ObjectId id) { return parentIn(objects, id); }

std::vector<Object*> Document::selection() {
    std::vector<Object*> out;
    for (auto& o : objects)
        if (o.selected) out.push_back(&o);
    return out;
}

std::vector<Object*> Document::resolve(int32_t scope, int32_t& error) {
    error = kOK;
    std::vector<Object*> out;
    if (scope == -1) {
        for (auto& o : objects) out.push_back(&o);
        if (out.empty()) error = kErrNoObjects;
    } else if (scope == 0) {
        out = selection();
        if (out.empty()) error = kErrNoSelection;
    } else if (scope > 0) {
        if (Object* o = find(scope)) out.push_back(o);
        else error = kErrObjectId;
    } else {
        error = kErrScope;
    }
    return out;
}

std::vector<Object*> Document::listForIndex(int32_t scope, int32_t& error) {
    error = kOK;
    if (scope > 0) {
        Object* g = find(scope);
        if (!g) { error = kErrObjectId; return {}; }
        if (g->type != ObjectType::Group) { error = kErrWrongObjectType; return {}; }
        std::vector<Object*> out;
        for (auto& c : g->children) out.push_back(&c);
        return out;
    }
    if (scope == -1 || scope == 0) {
        std::vector<Object*> out;
        for (auto& o : objects)
            if (scope == -1 || o.selected) out.push_back(&o);
        return out;
    }
    error = kErrScope;
    return {};
}

ObjectId Document::add(Object object) {
    if (objects.size() >= kMaxObjects) return 0;
    if (object.id <= 0) object.id = nextId++;
    else nextId = std::max(nextId, object.id + 1);
    // Renumber children that have no identity yet.
    std::vector<Object*> stack;
    for (auto& c : object.children) stack.push_back(&c);
    while (!stack.empty()) {
        Object* c = stack.back();
        stack.pop_back();
        if (c->id <= 0) c->id = nextId++;
        for (auto& cc : c->children) stack.push_back(&cc);
    }
    ObjectId id = object.id;
    objects.push_back(std::move(object));
    touch();
    return id;
}

static bool removeIn(std::vector<Object>& list, ObjectId id) {
    for (auto it = list.begin(); it != list.end(); ++it) {
        if (it->id == id) {
            list.erase(it);
            return true;
        }
        if (removeIn(it->children, id)) return true;
    }
    return false;
}

bool Document::remove(ObjectId id) {
    bool ok = removeIn(objects, id);
    if (ok) {
        if (editing == id) {
            editing = 0;
            highlightFirst = highlightLast = kUndefined;
        }
        touch();
    }
    return ok;
}

void Document::removeSelected() {
    objects.erase(std::remove_if(objects.begin(), objects.end(), [](const Object& o) { return o.selected; }),
                  objects.end());
    editing = 0;
    highlightFirst = highlightLast = kUndefined;
    touch();
}

void Document::select(int32_t scope, int32_t action) {
    auto apply = [action](Object& o) {
        if (action == 0) o.selected = false;
        else if (action == 1) o.selected = true;
        else if (action == 2) o.selected = !o.selected;
    };
    if (scope == -1) {
        for (auto& o : objects) apply(o);
    } else if (scope == 0) {
        for (auto& o : objects)
            if (o.selected) apply(o);
    } else {
        for (auto& o : objects)
            if (o.id == scope) apply(o);
    }
    touch();
}

void Document::deselectAll() {
    for (auto& o : objects) o.selected = false;
    touch();
}

Rect Document::bounds(const std::vector<Object*>& objs) const {
    Rect r;
    bool first = true;
    for (const Object* o : objs) {
        Rect b = o->bounds.normalized();
        if (first) {
            r = b;
            first = false;
        } else {
            r = {std::min(r.l, b.l), std::min(r.t, b.t), std::max(r.r, b.r), std::max(r.b, b.b)};
        }
    }
    return r;
}

// ---------------------------------------------------------------------------------------------
// Arrangement

static bool contains(const std::vector<ObjectId>& ids, ObjectId id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

void Document::bringToFront(const std::vector<ObjectId>& ids) {
    std::stable_partition(objects.begin(), objects.end(), [&](const Object& o) { return !contains(ids, o.id); });
    touch();
}

void Document::sendToBack(const std::vector<ObjectId>& ids) {
    std::stable_partition(objects.begin(), objects.end(), [&](const Object& o) { return contains(ids, o.id); });
    touch();
}

void Document::moveForward(const std::vector<ObjectId>& ids) {
    for (size_t i = objects.size(); i-- > 1;)
        if (contains(ids, objects[i - 1].id) && !contains(ids, objects[i].id)) std::swap(objects[i - 1], objects[i]);
    touch();
}

void Document::moveBackward(const std::vector<ObjectId>& ids) {
    for (size_t i = 1; i < objects.size(); ++i)
        if (contains(ids, objects[i].id) && !contains(ids, objects[i - 1].id)) std::swap(objects[i - 1], objects[i]);
    touch();
}

ObjectId Document::group(const std::vector<ObjectId>& ids) {
    if (ids.size() < 2) return 0;
    Object g;
    g.type = ObjectType::Group;
    size_t insertAt = objects.size();
    std::vector<Object> kept;
    for (size_t i = 0; i < objects.size(); ++i) {
        if (contains(ids, objects[i].id)) {
            insertAt = std::min(insertAt, kept.size());
            objects[i].selected = false;
            g.children.push_back(std::move(objects[i]));
        } else {
            kept.push_back(std::move(objects[i]));
        }
    }
    if (g.children.size() < 2) {
        // Restore: nothing sensible to group.
        for (auto& c : g.children) kept.push_back(std::move(c));
        objects = std::move(kept);
        return 0;
    }
    std::vector<Object*> members;
    for (auto& c : g.children) members.push_back(&c);
    g.bounds = bounds(members);
    g.id = nextId++;
    g.selected = true;
    ObjectId id = g.id;
    kept.insert(kept.begin() + std::ptrdiff_t(std::min(insertAt, kept.size())), std::move(g));
    objects = std::move(kept);
    touch();
    return id;
}

std::vector<ObjectId> Document::ungroup(ObjectId id) {
    std::vector<ObjectId> out;
    for (size_t i = 0; i < objects.size(); ++i) {
        if (objects[i].id == id && objects[i].type == ObjectType::Group) {
            std::vector<Object> children = std::move(objects[i].children);
            objects.erase(objects.begin() + std::ptrdiff_t(i));
            for (auto& c : children) {
                c.selected = true;
                out.push_back(c.id);
            }
            objects.insert(objects.begin() + std::ptrdiff_t(i), std::make_move_iterator(children.begin()),
                           std::make_move_iterator(children.end()));
            touch();
            break;
        }
    }
    return out;
}

// ---------------------------------------------------------------------------------------------
// Serialization

namespace {

Value num(double v) { return Value(v); }
Value num(int32_t v) { return Value(double(v)); }

Value rectJ(const Rect& r) {
    Value a = Value::array();
    a.push(num(r.l)); a.push(num(r.t)); a.push(num(r.r)); a.push(num(r.b));
    return a;
}
Rect rectF(const Value& v) { return {v[0].asNumber(), v[1].asNumber(), v[2].asNumber(), v[3].asNumber()}; }

Value textJ(const TextStyle& s) {
    Value o = Value::object();
    o.set("font", num(s.font)); o.set("size", num(s.size)); o.set("style", num(s.style));
    o.set("color", num(s.color)); o.set("justification", num(s.justification));
    return o;
}
TextStyle textF(const Value& v, TextStyle d = {}) {
    if (!v.isObject()) return d;
    return {v["font"].asInt(d.font), v["size"].asInt(d.size), v["style"].asInt(d.style),
            v["color"].asInt(d.color), v["justification"].asInt(d.justification)};
}
Value lineJ(const LineStyle& s) {
    Value o = Value::object();
    o.set("pattern", num(s.pattern)); o.set("color", num(s.color)); o.set("width", num(s.width));
    return o;
}
LineStyle lineF(const Value& v, LineStyle d = {}) {
    if (!v.isObject()) return d;
    return {v["pattern"].asInt(d.pattern), v["color"].asInt(d.color), v["width"].asNumber(d.width)};
}
Value fillJ(const FillStyle& s) {
    Value o = Value::object();
    o.set("pattern", num(s.pattern)); o.set("color", num(s.color));
    return o;
}
FillStyle fillF(const Value& v, FillStyle d = {}) {
    if (!v.isObject()) return d;
    return {v["pattern"].asInt(d.pattern), v["color"].asInt(d.color)};
}
template <class T> Value numsJ(const std::vector<T>& v) {
    Value a = Value::array();
    for (auto x : v) a.push(num(x));
    return a;
}
std::vector<double> doublesF(const Value& v) {
    std::vector<double> out;
    for (const auto& x : v.items()) out.push_back(x.asNumber());
    return out;
}
std::vector<int32_t> intsF(const Value& v) {
    std::vector<int32_t> out;
    for (const auto& x : v.items()) out.push_back(x.asInt());
    return out;
}
Value stringsJ(const std::vector<std::string>& v) {
    Value a = Value::array();
    for (const auto& s : v) a.push(Value(s));
    return a;
}
std::vector<std::string> stringsF(const Value& v) {
    std::vector<std::string> out;
    for (const auto& x : v.items()) out.push_back(x.asString());
    return out;
}
Value bytesJ(const std::vector<uint8_t>& b) { return Value(json::base64Encode(b)); }
std::vector<uint8_t> bytesF(const Value& v) {
    std::vector<uint8_t> out;
    json::base64Decode(v.asString(), out);
    return out;
}

Value axisJ(const AxisSpec& a) {
    Value o = Value::object();
    o.set("minorTick", num(a.minorTick)); o.set("majorTick", num(a.majorTick));
    o.set("location", num(a.location)); o.set("reverse", num(a.reverse));
    o.set("majorGrid", Value(a.majorGrid)); o.set("minorGrid", Value(a.minorGrid));
    o.set("titlePosition", num(a.titlePosition)); o.set("titleOrientation", num(a.titleOrientation));
    o.set("title", Value(a.title));
    o.set("labelPosition", num(a.labelPosition)); o.set("labelOrientation", num(a.labelOrientation));
    o.set("labelFrequency", num(a.labelFrequency));
    o.set("labelFormat", Value(a.labelFormat));
    Value s = Value::object();
    s.set("minAuto", Value(a.scale.minAuto)); s.set("maxAuto", Value(a.scale.maxAuto));
    s.set("majorAuto", Value(a.scale.majorAuto)); s.set("minorAuto", Value(a.scale.minorAuto));
    s.set("min", num(a.scale.minimum)); s.set("max", num(a.scale.maximum));
    s.set("major", num(a.scale.major)); s.set("minor", num(a.scale.minor));
    o.set("scale", s);
    Value d = Value::object();
    d.set("minAuto", Value(a.dateScale.minAuto)); d.set("maxAuto", Value(a.dateScale.maxAuto));
    d.set("majorAuto", Value(a.dateScale.majorAuto)); d.set("minorAuto", Value(a.dateScale.minorAuto));
    d.set("min", num(a.dateScale.minimum)); d.set("max", num(a.dateScale.maximum));
    d.set("majorType", num(a.dateScale.majorType)); d.set("majorIncrement", num(a.dateScale.majorIncrement));
    d.set("minorType", num(a.dateScale.minorType)); d.set("minorIncrement", num(a.dateScale.minorIncrement));
    o.set("dateScale", d);
    o.set("titleText", textJ(a.titleText)); o.set("labelText", textJ(a.labelText));
    o.set("line", lineJ(a.line)); o.set("majorGridLine", lineJ(a.majorGridLine));
    o.set("minorGridLine", lineJ(a.minorGridLine));
    return o;
}

AxisSpec axisF(const Value& v) {
    AxisSpec a;
    if (!v.isObject()) return a;
    a.minorTick = v["minorTick"].asInt(a.minorTick); a.majorTick = v["majorTick"].asInt(a.majorTick);
    a.location = v["location"].asNumber(); a.reverse = v["reverse"].asInt();
    a.majorGrid = v["majorGrid"].asBool(); a.minorGrid = v["minorGrid"].asBool();
    a.titlePosition = v["titlePosition"].asInt(); a.titleOrientation = v["titleOrientation"].asInt();
    a.title = v["title"].asString();
    a.labelPosition = v["labelPosition"].asInt(a.labelPosition);
    a.labelOrientation = v["labelOrientation"].asInt(); a.labelFormat = v["labelFormat"].asString();
    a.labelFrequency = v["labelFrequency"].asInt(1);
    const Value& s = v["scale"];
    a.scale = {s["minAuto"].asBool(true), s["maxAuto"].asBool(true), s["majorAuto"].asBool(true),
               s["minorAuto"].asBool(true), s["min"].asNumber(0), s["max"].asNumber(100),
               s["major"].asNumber(10), s["minor"].asNumber(2)};
    const Value& d = v["dateScale"];
    a.dateScale = {d["minAuto"].asBool(true), d["maxAuto"].asBool(true), d["majorAuto"].asBool(true),
                   d["minorAuto"].asBool(true), d["min"].asNumber(), d["max"].asNumber(),
                   d["majorType"].asInt(1), d["majorIncrement"].asInt(1), d["minorType"].asInt(1),
                   d["minorIncrement"].asInt(1)};
    a.titleText = textF(v["titleText"], a.titleText); a.labelText = textF(v["labelText"], a.labelText);
    a.line = lineF(v["line"], a.line); a.majorGridLine = lineF(v["majorGridLine"], a.majorGridLine);
    a.minorGridLine = lineF(v["minorGridLine"], a.minorGridLine);
    return a;
}

Value chartJ(const ChartSpec& c) {
    Value o = Value::object();
    o.set("type", num(c.type)); o.set("sizeMode", num(c.sizeMode)); o.set("options", numsJ(c.options));
    Value d = Value::object();
    d.set("categoryKind", num(int32_t(c.data.categoryKind))); d.set("seriesKind", num(int32_t(c.data.seriesKind)));
    d.set("valuesAreDates", Value(c.data.valuesAreDates));
    d.set("categories", stringsJ(c.data.categories)); d.set("categoryValues", numsJ(c.data.categoryValues));
    d.set("series", stringsJ(c.data.series)); d.set("values", numsJ(c.data.values));
    std::vector<int32_t> present(c.data.present.begin(), c.data.present.end());
    d.set("present", numsJ(present));
    o.set("data", d);
    Value src = Value::object();
    src.set("kind", num(c.source.kind)); src.set("table", num(c.source.table));
    src.set("categoryField", num(c.source.categoryField)); src.set("seriesField", num(c.source.seriesField));
    src.set("valuesField", num(c.source.valuesField)); src.set("valuesFields", numsJ(c.source.valuesFields));
    src.set("groupCategory", num(c.source.groupCategory)); src.set("groupSeries", num(c.source.groupSeries));
    o.set("source", src);
    Value axes = Value::array();
    for (size_t i = 0; i < 3; ++i) axes.push(axisJ(c.axes[i]));
    // The second values axis is saved only once changed, so other charts save as before.
    if (axisJ(c.axes[3]).dump() != axisJ(ChartSpec::secondAxisDefaults()).dump()) axes.push(axisJ(c.axes[3]));
    o.set("axes", axes);
    Value l = Value::object();
    l.set("display", num(c.legend.display)); l.set("orientation", num(c.legend.orientation));
    l.set("reverseOrder", num(c.legend.reverseOrder)); l.set("reverseKey", num(c.legend.reverseKey));
    l.set("location", num(c.legend.location)); l.set("hOffset", num(c.legend.hOffset));
    l.set("vOffset", num(c.legend.vOffset)); l.set("text", textJ(c.legend.text));
    l.set("fill", fillJ(c.legend.fill)); l.set("line", lineJ(c.legend.line));
    Value texts = Value::object();
    for (const auto& [k, s] : c.legend.texts) texts.set(std::to_string(k), Value(s));
    l.set("texts", texts);
    o.set("legend", l);
    Value vl = Value::object();
    vl.set("position", num(c.values.position)); vl.set("display", num(c.values.display));
    vl.set("orientation", num(c.values.orientation)); vl.set("format", Value(c.values.format));
    o.set("values", vl);
    Value t = Value::object();
    t.set("axis", num(c.tips.axis)); t.set("toolbar", num(c.tips.toolbar)); t.set("status", num(c.tips.status));
    t.set("contents", num(c.tips.contents)); t.set("format", Value(c.tips.format));
    t.set("formatX", Value(c.tips.formatX)); t.set("method", Value(c.tips.method));
    o.set("tips", t);
    Value ss = Value::array();
    for (const auto& s : c.series) {
        Value x = Value::object();
        x.set("fill", fillJ(s.fill)); x.set("line", lineJ(s.line)); x.set("valueText", textJ(s.valueText));
        if (!s.picture.empty()) x.set("picture", bytesJ(s.picture));
        if (!(s.trend == SeriesStyle::defaultTrend(s.line.color))) x.set("trend", lineJ(s.trend));
        if (!(s.box == SeriesStyle().box)) x.set("box", lineJ(s.box));
        ss.push(x);
    }
    o.set("series", ss);
    o.set("plotFill", fillJ(c.plotFill)); o.set("plotLine", lineJ(c.plotLine));
    if (!(c.leaderLine == ChartSpec().leaderLine)) o.set("leaderLine", lineJ(c.leaderLine));
    if (!(c.connectorLine == ChartSpec().connectorLine)) o.set("connectorLine", lineJ(c.connectorLine));
    Value walls = Value::array();
    for (const auto& w : c.wallFills) walls.push(fillJ(w));
    o.set("wallFills", walls);
    o.set("depthH", num(c.depthH)); o.set("depthV", num(c.depthV));
    o.set("rotation", num(c.rotation)); o.set("elevation", num(c.elevation));
    Value ex = Value::object();
    for (const auto& [k, p] : c.explode) ex.set(std::to_string(k), num(p));
    o.set("explode", ex);
    o.set("customPlot", Value(c.customPlot)); o.set("plotRect", rectJ(c.plotRect));
    o.set("selectedPartType", num(c.selectedPartType)); o.set("selectedPartSpecifics", num(c.selectedPartSpecifics));
    Value pp = Value::object();
    for (const auto& [k, bytes] : c.partPictures) pp.set(std::to_string(k), bytesJ(bytes));
    o.set("partPictures", pp);
    return o;
}

void chartF(const Value& o, ChartSpec& c) {
    c.type = o["type"].asInt(kColumn);
    c.sizeMode = o["sizeMode"].asInt(1);
    c.options = intsF(o["options"]);
    const Value& d = o["data"];
    c.data.categoryKind = ChartData::Kind(d["categoryKind"].asInt());
    c.data.seriesKind = ChartData::Kind(d["seriesKind"].asInt());
    c.data.valuesAreDates = d["valuesAreDates"].asBool();
    c.data.categories = stringsF(d["categories"]);
    c.data.categoryValues = doublesF(d["categoryValues"]);
    c.data.series = stringsF(d["series"]);
    c.data.values = doublesF(d["values"]);
    for (auto p : intsF(d["present"])) c.data.present.push_back(uint8_t(p != 0));
    const Value& src = o["source"];
    c.source.kind = src["kind"].asInt(); c.source.table = src["table"].asInt();
    c.source.categoryField = src["categoryField"].asInt(); c.source.seriesField = src["seriesField"].asInt();
    c.source.valuesField = src["valuesField"].asInt(); c.source.valuesFields = intsF(src["valuesFields"]);
    c.source.groupCategory = src["groupCategory"].asInt(); c.source.groupSeries = src["groupSeries"].asInt();
    for (size_t i = 0; i < 3; ++i) c.axes[i] = axisF(o["axes"][i]);
    c.axes[3] = o["axes"].size() > 3 ? axisF(o["axes"][3]) : ChartSpec::secondAxisDefaults();
    const Value& l = o["legend"];
    if (l.isObject()) {
        c.legend.display = l["display"].asInt(1); c.legend.orientation = l["orientation"].asInt(1);
        c.legend.reverseOrder = l["reverseOrder"].asInt(); c.legend.reverseKey = l["reverseKey"].asInt();
        c.legend.location = l["location"].asInt(6); c.legend.hOffset = l["hOffset"].asInt();
        c.legend.vOffset = l["vOffset"].asInt(); c.legend.text = textF(l["text"], c.legend.text);
        c.legend.fill = fillF(l["fill"], c.legend.fill); c.legend.line = lineF(l["line"], c.legend.line);
        for (const auto& [k, s] : l["texts"].members()) c.legend.texts[std::stoi(k)] = s.asString();
    }
    const Value& vl = o["values"];
    c.values = {vl["position"].asInt(), vl["display"].asInt(1), vl["orientation"].asInt(), vl["format"].asString()};
    const Value& t = o["tips"];
    c.tips = {t["axis"].asInt(), t["toolbar"].asInt(), t["status"].asInt(), t["contents"].asInt(),
              t["format"].asString(), t["formatX"].asString(), t["method"].asString()};
    c.series.clear();
    for (const auto& x : o["series"].items()) {
        SeriesStyle s;
        s.fill = fillF(x["fill"], s.fill); s.line = lineF(x["line"], s.line);
        s.valueText = textF(x["valueText"], s.valueText); s.picture = bytesF(x["picture"]);
        s.trend = lineF(x["trend"], SeriesStyle::defaultTrend(s.line.color));
        s.box = lineF(x["box"], s.box);
        c.series.push_back(s);
    }
    c.plotFill = fillF(o["plotFill"], c.plotFill); c.plotLine = lineF(o["plotLine"], c.plotLine);
    c.leaderLine = lineF(o["leaderLine"], c.leaderLine);
    c.connectorLine = lineF(o["connectorLine"], c.connectorLine);
    for (size_t i = 0; i < 3; ++i) c.wallFills[i] = fillF(o["wallFills"][i], c.wallFills[i]);
    c.depthH = o["depthH"].asInt(); c.depthV = o["depthV"].asInt();
    c.rotation = o["rotation"].asNumber(30); c.elevation = o["elevation"].asNumber(20);
    for (const auto& [k, p] : o["explode"].members()) c.explode[std::stoi(k)] = p.asInt();
    c.customPlot = o["customPlot"].asBool(); c.plotRect = rectF(o["plotRect"]);
    c.selectedPartType = o["selectedPartType"].asInt(); c.selectedPartSpecifics = o["selectedPartSpecifics"].asInt();
    for (const auto& [k, b] : o["partPictures"].members()) c.partPictures[std::stoll(k)] = bytesF(b);
}

}  // namespace

json::Value objectToJson(const Object& o) {
    Value v = Value::object();
    v.set("id", num(o.id)); v.set("type", num(int32_t(o.type))); v.set("bounds", rectJ(o.bounds));
    v.set("refnum", num(o.refnum)); v.set("selected", Value(o.selected));
    v.set("text", textJ(o.text)); v.set("line", lineJ(o.line)); v.set("fill", fillJ(o.fill));
    v.set("corner", num(o.corner)); v.set("arrow", num(o.arrow));
    if (!o.content.empty()) v.set("content", Value(o.content));
    if (!o.runs.empty()) {
        Value runs = Value::array();
        for (const auto& r : o.runs) {
            Value rv = textJ(r.style);
            rv.set("start", num(r.start));
            rv.set("length", num(r.length));
            runs.push(rv);
        }
        v.set("runs", runs);
    }
    if (!o.references.empty()) {
        Value refs = Value::array();
        for (const auto& r : o.references) {
            Value rv = Value::object();
            rv.set("kind", num(int32_t(r.kind))); rv.set("table", num(r.table)); rv.set("field", num(r.field));
            rv.set("expression", Value(r.expression)); rv.set("format", Value(r.format));
            rv.set("label", Value(r.label)); rv.set("value", Value(r.value));
            refs.push(rv);
        }
        v.set("references", refs);
    }
    if (!o.points.empty()) {
        Value pts = Value::array();
        for (auto p : o.points) { pts.push(num(p.x)); pts.push(num(p.y)); }
        v.set("points", pts);
    }
    if (!o.image.empty()) {
        v.set("image", bytesJ(o.image));
        v.set("imageWidth", num(o.imageWidth)); v.set("imageHeight", num(o.imageHeight));
    }
    if (o.chart) v.set("chart", chartJ(*o.chart));
    if (!o.children.empty()) {
        Value ch = Value::array();
        for (const auto& c : o.children) ch.push(objectToJson(c));
        v.set("children", ch);
    }
    return v;
}

bool objectFromJson(const json::Value& v, Object& o) {
    if (!v.isObject()) return false;
    o.id = v["id"].asInt();
    o.type = ObjectType(v["type"].asInt(int32_t(ObjectType::Rectangle)));
    o.bounds = rectF(v["bounds"]);
    o.refnum = v["refnum"].asInt(); o.selected = v["selected"].asBool();
    o.text = textF(v["text"]); o.line = lineF(v["line"]); o.fill = fillF(v["fill"]);
    o.corner = v["corner"].asNumber(); o.arrow = v["arrow"].asInt();
    o.content = v["content"].asString();
    for (const auto& rv : v["runs"].items()) {
        StyleRun r;
        r.start = rv["start"].asInt();
        r.length = rv["length"].asInt();
        r.style = textF(rv, o.text);
        if (r.start >= 0 && r.length > 0) o.runs.push_back(r);
    }
    for (const auto& rv : v["references"].items()) {
        Reference r;
        r.kind = rv["kind"].asInt(1) == 2 ? Reference::Kind::Expression : Reference::Kind::Field;
        r.table = rv["table"].asInt(); r.field = rv["field"].asInt();
        r.expression = rv["expression"].asString(); r.format = rv["format"].asString();
        r.label = rv["label"].asString(); r.value = rv["value"].asString();
        o.references.push_back(std::move(r));
    }
    const Value& pts = v["points"];
    for (size_t i = 0; i + 1 < pts.size(); i += 2) o.points.push_back({pts[i].asNumber(), pts[i + 1].asNumber()});
    o.image = bytesF(v["image"]);
    o.imageWidth = v["imageWidth"].asInt(); o.imageHeight = v["imageHeight"].asInt();
    if (v["chart"].isObject()) {
        o.chart = std::make_unique<ChartSpec>();
        chartF(v["chart"], *o.chart);
    }
    for (const auto& c : v["children"].items()) {
        Object child;
        if (objectFromJson(c, child)) o.children.push_back(std::move(child));
    }
    return true;
}

json::Value Document::toJson() const {
    Value v = Value::object();
    v.set("format", Value(kFormatName));
    v.set("version", num(kFormatVersion));
    Value s = Value::object();
    s.set("width", num(settings.width)); s.set("height", num(settings.height));
    Value disp = Value::object();
    for (const auto& [k, d] : settings.display) disp.set(std::to_string(k), num(d));
    s.set("display", disp);
    s.set("printOrder", num(settings.printOrder)); s.set("changeAlert", num(settings.changeAlert));
    s.set("saveAlert", num(settings.saveAlert)); s.set("enterable", num(settings.enterable));
    s.set("buttonMode", num(settings.buttonMode)); s.set("expertMode", num(settings.expertMode));
    std::vector<int32_t> disabled(settings.expertDisabled.begin(), settings.expertDisabled.end());
    s.set("expertDisabled", numsJ(disabled));
    s.set("eventFilter", num(settings.eventFilter));
    s.set("showValues", num(settings.showValues));
    if (settings.page.valid()) {
        const PageSetup& pg = settings.page;
        Value page = Value::object();
        page.set("paperWidth", num(pg.paperWidth)); page.set("paperHeight", num(pg.paperHeight));
        page.set("orientation", num(pg.orientation));
        page.set("margins", numsJ(std::vector<double>{pg.left, pg.top, pg.right, pg.bottom}));
        s.set("page", page);
    }
    Value ap = Value::object();
    for (const auto& [k, d] : settings.areaProperties) ap.set(std::to_string(k), num(d));
    s.set("areaProperties", ap);
    s.set("defaultText", textJ(settings.defaultText)); s.set("defaultLine", lineJ(settings.defaultLine));
    s.set("defaultFill", fillJ(settings.defaultFill)); s.set("defaultRefnum", num(settings.defaultRefnum));
    s.set("defaultArrow", num(settings.defaultArrow));
    v.set("settings", s);
    Value objs = Value::array();
    for (const auto& o : objects) objs.push(objectToJson(o));
    v.set("objects", objs);
    v.set("nextId", num(nextId));
    return v;
}

int32_t Document::fromJson(const json::Value& v) {
    if (!v.isObject() || v["format"].asString() != kFormatName) return kErrFileType;
    int32_t version = v["version"].asInt();
    if (version < 1) return kErrOldVersion;
    if (version > kFormatVersion) return kErrNewerVersion;
    Document d;
    const Value& s = v["settings"];
    d.settings.width = s["width"].asNumber(588); d.settings.height = s["height"].asNumber(768);
    for (const auto& [k, x] : s["display"].members()) d.settings.display[std::stoi(k)] = x.asInt();
    d.settings.printOrder = s["printOrder"].asInt(); d.settings.changeAlert = s["changeAlert"].asInt(1);
    d.settings.saveAlert = s["saveAlert"].asInt(1); d.settings.enterable = s["enterable"].asInt(1);
    d.settings.buttonMode = s["buttonMode"].asInt(); d.settings.expertMode = s["expertMode"].asInt();
    for (auto x : intsF(s["expertDisabled"])) d.settings.expertDisabled.insert(x);
    d.settings.eventFilter = s["eventFilter"].asInt();
    d.settings.showValues = s["showValues"].asInt();
    if (s["page"].isObject()) {
        const Value& page = s["page"];
        PageSetup& pg = d.settings.page;
        pg.paperWidth = page["paperWidth"].asNumber(); pg.paperHeight = page["paperHeight"].asNumber();
        pg.orientation = page["orientation"].asInt(1);
        const Value& m = page["margins"];
        if (m.isArray() && m.size() == 4) {
            pg.left = m[0].asNumber(); pg.top = m[1].asNumber(); pg.right = m[2].asNumber(); pg.bottom = m[3].asNumber();
        }
        if (!pg.valid()) pg = PageSetup{};
    }
    for (const auto& [k, x] : s["areaProperties"].members()) d.settings.areaProperties[std::stoi(k)] = x.asInt();
    d.settings.defaultText = textF(s["defaultText"]); d.settings.defaultLine = lineF(s["defaultLine"]);
    d.settings.defaultFill = fillF(s["defaultFill"]); d.settings.defaultRefnum = s["defaultRefnum"].asInt();
    d.settings.defaultArrow = s["defaultArrow"].asInt();
    for (const auto& x : v["objects"].items()) {
        Object o;
        if (!objectFromJson(x, o)) return kErrFileType;
        d.objects.push_back(std::move(o));
    }
    d.nextId = std::max<ObjectId>(1, v["nextId"].asInt(1));
    for (const auto& o : d.objects) d.nextId = std::max(d.nextId, o.id + 1);
    auto undo = std::move(undo_);
    auto redo = std::move(redo_);
    uint64_t revision = revision_;
    *this = std::move(d);
    undo_ = std::move(undo);
    redo_ = std::move(redo);
    revision_ = revision + 1;
    return kOK;
}

std::string Document::serialize() const { return toJson().dump(); }

int32_t Document::deserialize(const std::string& text) {
    Value v;
    if (!Value::parse(text, v)) return kErrFileType;
    return fromJson(v);
}

// ---------------------------------------------------------------------------------------------
// Undo

void Document::checkpoint() {
    undo_.push_back(serialize());
    if (undo_.size() > 100) undo_.erase(undo_.begin());
    redo_.clear();
}

bool Document::undo() {
    if (undo_.empty()) return false;
    std::string current = serialize();
    std::string previous = std::move(undo_.back());
    undo_.pop_back();
    auto undo = std::move(undo_);
    auto redo = std::move(redo_);
    deserialize(previous);
    undo_ = std::move(undo);
    redo_ = std::move(redo);
    redo_.push_back(std::move(current));
    touch();
    return true;
}

bool Document::redo() {
    if (redo_.empty()) return false;
    std::string current = serialize();
    std::string next = std::move(redo_.back());
    redo_.pop_back();
    auto undo = std::move(undo_);
    auto redo = std::move(redo_);
    deserialize(next);
    undo_ = std::move(undo);
    redo_ = std::move(redo);
    undo_.push_back(std::move(current));
    touch();
    return true;
}

void Document::clearHistory() {
    undo_.clear();
    redo_.clear();
}

std::string displayText(const std::string& content, const Object& object, bool values) {
    if (object.references.empty()) return content;
    std::string out;
    out.reserve(content.size());
    for (size_t i = 0; i < content.size();) {
        unsigned char c = static_cast<unsigned char>(content[i]);
        size_t n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
        if (n == 3 && i + 2 < content.size()) {
            uint32_t cp = (uint32_t(c & 0x0F) << 12) | (uint32_t(content[i + 1] & 0x3F) << 6) | uint32_t(content[i + 2] & 0x3F);
            if (cp >= kReferenceBase && cp < kReferenceBase + object.references.size()) {
                const Reference& r = object.references[cp - kReferenceBase];
                out += values ? r.value : r.label;
                i += 3;
                continue;
            }
        }
        out.append(content, i, n);
        i += n;
    }
    return out;
}

std::string displayText(const Object& object, bool values) { return displayText(object.content, object, values); }

namespace {

size_t codepointCount(const std::string& s) {
    size_t n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

// The object's style without justification, the part a run carries.
TextStyle runStyle(const TextStyle& s, const TextStyle& object) {
    TextStyle out = s;
    out.justification = object.justification;
    return out;
}

}  // namespace

std::vector<TextStyle> characterStyles(const Object& object, size_t count) {
    std::vector<TextStyle> out(count, runStyle(object.text, object.text));
    for (const auto& r : object.runs)
        for (int32_t i = std::max(0, r.start); i < r.start + r.length && size_t(i) < count; ++i)
            out[size_t(i)] = runStyle(r.style, object.text);
    return out;
}

void setCharacterStyles(Object& object, const std::vector<TextStyle>& styles) {
    object.runs.clear();
    TextStyle base = runStyle(object.text, object.text);
    for (size_t i = 0; i < styles.size();) {
        size_t j = i;
        TextStyle s = runStyle(styles[i], object.text);
        while (j < styles.size() && runStyle(styles[j], object.text) == s) ++j;
        if (!(s == base)) object.runs.push_back({int32_t(i), int32_t(j - i), s});
        i = j;
    }
}

TextStyle styleAt(const Object& object, int32_t index) {
    size_t count = codepointCount(object.content);
    if (object.runs.empty() || count == 0) return object.text;
    auto styles = characterStyles(object, count);
    size_t at = index > 0 ? size_t(index - 1) : 0;
    return styles[std::min(at, count - 1)];
}

void editRuns(Object& object, int32_t first, int32_t last, int32_t inserted) {
    if (object.runs.empty()) return;
    size_t now = codepointCount(object.content);
    size_t before = now + size_t(std::max(0, last - first)) - size_t(std::max(0, inserted));
    auto styles = characterStyles(object, before);
    first = std::clamp(first, 0, int32_t(before));
    last = std::clamp(last, first, int32_t(before));
    TextStyle typed = first > 0 ? styles[size_t(first - 1)] : !styles.empty() ? styles[0] : object.text;
    styles.erase(styles.begin() + first, styles.begin() + last);
    styles.insert(styles.begin() + first, size_t(std::max(0, inserted)), typed);
    styles.resize(now, runStyle(object.text, object.text));
    setCharacterStyles(object, styles);
}

std::vector<StyleRun> displayRuns(const Object& object, bool values) {
    if (object.runs.empty()) return {};
    if (object.references.empty()) return object.runs;
    // Expand each reference character to its displayed text, in that character's style.
    auto styles = characterStyles(object, codepointCount(object.content));
    std::vector<TextStyle> shown;
    size_t index = 0;
    for (size_t i = 0; i < object.content.size(); ++index) {
        unsigned char c = static_cast<unsigned char>(object.content[i]);
        size_t n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
        size_t width = 1;
        if (n == 3 && i + 2 < object.content.size()) {
            uint32_t cp = (uint32_t(c & 0x0F) << 12) | (uint32_t(object.content[i + 1] & 0x3F) << 6) |
                          uint32_t(object.content[i + 2] & 0x3F);
            if (cp >= kReferenceBase && cp < kReferenceBase + object.references.size()) {
                const Reference& r = object.references[cp - kReferenceBase];
                width = codepointCount(values ? r.value : r.label);
            }
        }
        for (size_t k = 0; k < width; ++k) shown.push_back(index < styles.size() ? styles[index] : object.text);
        i += n;
    }
    Object expanded;
    expanded.text = object.text;
    setCharacterStyles(expanded, shown);
    return expanded.runs;
}

}  // namespace ct

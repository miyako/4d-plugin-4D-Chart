#include "test.h"
#include <algorithm>
#include <cmath>

#include "core/Api.h"
#include "core/Color.h"
#include "core/Format.h"
#include "core/Json.h"
#include "core/Scene.h"
#include "core/Strings.h"

using namespace ct;

static ChartData sampleData() {
    // Lang Ref example: categories Sunnyoaks/Valley, series 1990/1992/1994, series-major values.
    ChartData d;
    d.categories = {"Sunnyoaks", "Valley"};
    d.series = {"1990", "1992", "1994"};
    d.values = {1000, 600, 1250, 975, 800, 1100};
    return d;
}

TEST(color_conversions) {
    Color c = rgbToColor(65535, 0, 0);
    CHECK_EQ(c, makeColor(255, 0, 0));
    int32_t r, g, b;
    colorToRgb(c, r, g, b);
    CHECK_EQ(r, 65535);
    CHECK_EQ(g, 0);
    CHECK_EQ(indexToColor(1), kWhite);
    CHECK_EQ(indexToColor(256), kBlack);
    CHECK_EQ(colorToIndex(kBlack), 256);
    CHECK_EQ(colorToIndex(kWhite), 1);
    for (int i = 1; i <= 256; ++i) CHECK_EQ(indexToColor(colorToIndex(indexToColor(i))), indexToColor(i));
}

TEST(font_table_is_stable) {
    int32_t n = FontTable::shared().number("Arial");
    CHECK_EQ(FontTable::shared().name(n), std::string("Arial"));
    int32_t m = FontTable::shared().number("Some Custom Face");
    CHECK(m > n);
    CHECK_EQ(FontTable::shared().number("Some Custom Face"), m);
}

TEST(number_formats) {
    CHECK_EQ(formatNumber(1234567, "###,##0"), std::string("1,234,567"));
    CHECK_EQ(formatNumber(1234.5, "$###,##0.00"), std::string("$1,234.50"));
    CHECK_EQ(formatNumber(0.25, "0%"), std::string("25%"));
    CHECK_EQ(formatNumber(3, ""), std::string("3"));
    CHECK_EQ(formatNumber(-2.5, "#.#"), std::string("-2.5"));
}

TEST(date_roundtrip) {
    int64_t d = dayNumber(1995, 12, 30);
    int32_t y, m, dd;
    dayToDate(d, y, m, dd);
    CHECK_EQ(y, 1995);
    CHECK_EQ(m, 12);
    CHECK_EQ(dd, 30);
    CHECK_EQ(dayNumber(1, 1, 1), 1);
    CHECK_EQ(formatDate(double(dayNumber(1990, 1, 2)), "##/##/##"), std::string("01/02/90"));
}

TEST(nice_scale) {
    double lo, hi, step;
    niceScale(3, 97, 6, lo, hi, step);
    CHECK_EQ(lo, 0.0);
    CHECK_EQ(hi, 100.0);
    CHECK_EQ(step, 20.0);
}

TEST(json_roundtrip) {
    json::Value v = json::Value::object();
    v.set("text", json::Value("日本語 \"quoted\"\n"));
    v.set("n", json::Value(1.5));
    json::Value back;
    std::string err;
    CHECK(json::Value::parse(v.dump(), back, &err));
    CHECK_EQ(back["text"].asString(), std::string("日本語 \"quoted\"\n"));
    CHECK_EQ(back["n"].asNumber(), 1.5);
    CHECK(!json::Value::parse("{\"a\":", back, &err));
    std::vector<uint8_t> bytes = {0, 1, 2, 250, 251, 252, 253};
    std::vector<uint8_t> decoded;
    CHECK(json::base64Decode(json::base64Encode(bytes), decoded));
    CHECK(decoded == bytes);
}

TEST(objects_and_scopes) {
    Document doc;
    ObjectId t, r, o;
    CHECK_EQ(api::drawText(doc, {10, 10, 100, 30}, "Hello", t), kOK);
    CHECK_EQ(api::drawRectangle(doc, {0, 0, 50, 50}, 5, r), kOK);
    CHECK_EQ(api::drawOval(doc, {60, 60, 90, 80}, o), kOK);
    int32_t n;
    CHECK_EQ(api::count(doc, -1, n), kOK);
    CHECK_EQ(n, 3);
    CHECK_EQ(api::count(doc, 0, n), kOK);
    CHECK_EQ(n, 0);
    ObjectId id;
    CHECK_EQ(api::getId(doc, -1, 2, id), kOK);
    CHECK_EQ(id, r);
    CHECK_EQ(api::getId(doc, -1, 9, id), kErrObjectIndex);
    int32_t type;
    CHECK_EQ(api::objectType(doc, o, type), kOK);
    CHECK_EQ(type, int32_t(ObjectType::Oval));
    CHECK_EQ(api::objectType(doc, 0, type), kErrNoSelection);
    CHECK_EQ(api::select(doc, r, 1), kOK);
    CHECK_EQ(api::count(doc, 0, n), kOK);
    CHECK_EQ(n, 1);
    CHECK_EQ(api::move(doc, 0, 100, 200), kOK);
    Rect b;
    CHECK_EQ(api::boundary(doc, r, b), kOK);
    CHECK_EQ(b.l, 100.0);
    CHECK_EQ(b.t, 200.0);
    CHECK_EQ(api::size(doc, r, 20, -1), kOK);
    CHECK_EQ(api::boundary(doc, r, b), kOK);
    CHECK_EQ(b.width(), 20.0);
    CHECK_EQ(b.height(), 50.0);
    CHECK_EQ(api::boundary(doc, 999, b), kErrObjectId);
}

TEST(attributes_merge_and_defaults) {
    Document doc;
    ObjectId a, b;
    api::drawRectangle(doc, {0, 0, 10, 10}, 0, a);
    api::drawRectangle(doc, {0, 0, 10, 10}, 0, b);
    CHECK_EQ(api::setFill(doc, a, {kPatternSolid, makeColor(255, 0, 0)}), kOK);
    FillStyle f;
    CHECK_EQ(api::getFill(doc, -1, f), kOK);
    CHECK_EQ(f.color, -1);  // differing values
    CHECK_EQ(f.pattern, kPatternSolid);
    CHECK_EQ(api::setFill(doc, -1, {-1, makeColor(0, 0, 255)}), kOK);
    CHECK_EQ(api::getFill(doc, -1, f), kOK);
    CHECK_EQ(f.color, makeColor(0, 0, 255));
    CHECK_EQ(api::setLine(doc, -2, {kPatternSolid, kBlack, 3}), kOK);
    ObjectId c;
    api::drawOval(doc, {0, 0, 5, 5}, c);
    LineStyle l;
    CHECK_EQ(api::getLine(doc, c, l), kOK);
    CHECK_EQ(l.width, 3.0);
    TextStyle ts{-1, 18, kStyleBold, -1, -1};
    CHECK_EQ(api::setText(doc, -1, ts), kOK);
    TextStyle got;
    CHECK_EQ(api::getText(doc, a, got), kOK);
    CHECK_EQ(got.size, 18);
    CHECK_EQ(got.style, int32_t(kStyleBold));
    CHECK_EQ(api::getText(doc, -3, got), kErrNotEditing);
}

TEST(highlight_and_references) {
    Document doc;
    ObjectId t;
    api::drawText(doc, {0, 0, 100, 20}, "Hello 4th Dimension", t);
    CHECK_EQ(api::setHighlight(doc, t, 6, 19), kOK);
    int32_t first, last;
    CHECK_EQ(api::getHighlight(doc, first, last), kOK);
    CHECK_EQ(first, 6);
    CHECK_EQ(last, 19);
    Reference r;
    r.table = 1;
    r.field = 2;
    r.label = "«[Sales]Region»";
    r.value = "World";
    CHECK_EQ(api::insertReference(doc, t, 6, 32000, r), kOK);
    const Object* o = doc.find(t);
    CHECK_EQ(o->references.size(), size_t(1));
    CHECK_EQ(utf8Length(o->content), size_t(7));  // "Hello " + one reference character
    CHECK_EQ(displayText(*o, false), std::string("Hello «[Sales]Region»"));
    CHECK_EQ(displayText(*o, true), std::string("Hello World"));

    // 6006 switches the display; the menu item names the mode it switches to.
    api::Area area;
    area.doc = doc;
    CHECK_EQ(api::menuStatus(area, api::kCommandShowValues).name, std::string("Show Values"));
    CHECK_EQ(api::doCommand(area, api::kCommandShowValues), kOK);
    CHECK_EQ(area.doc.settings.showValues, 1);
    CHECK_EQ(api::menuStatus(area, api::kCommandShowValues).name, std::string("Show References"));

    // References and the display mode survive serialization.
    Document copy;
    CHECK_EQ(copy.deserialize(area.doc.serialize()), kOK);
    CHECK_EQ(copy.settings.showValues, 1);
    CHECK_EQ(displayText(*copy.find(t), true), std::string("Hello World"));
    CHECK_EQ(copy.find(t)->references[0].label, std::string("«[Sales]Region»"));

    // Undo removes the reference; deleting its character hides it.
    CHECK(doc.undo());
    CHECK_EQ(doc.find(t)->content, std::string("Hello 4th Dimension"));
}

TEST(chart_from_arrays_and_parts) {
    Document doc;
    ObjectId id;
    CHECK_EQ(api::chartFromData(doc, 2, 1, sampleData(), {}, id), kOK);
    Object* chart;
    CHECK_EQ(api::chartObject(doc, id, chart), kOK);
    CHECK_EQ(chart->chart->data.value(0, 1), 600.0);  // series 1990, Valley
    CHECK_EQ(chart->chart->data.value(2, 0), 800.0);  // series 1994, Sunnyoaks
    CHECK_EQ(api::chartFromData(doc, 99, 1, sampleData(), {}, id), kErrChartType);
    CHECK_EQ(api::chartFromData(doc, 2, 7, sampleData(), {}, id), kErrChartSizing);
    ChartData bad = sampleData();
    bad.values.pop_back();
    CHECK_EQ(api::chartFromData(doc, 2, 1, bad, {}, id), kErrArrayType);
    api::PartStyles ps;
    CHECK_EQ(api::partStyles(*chart->chart, kPartSeries, 200, ps), kOK);
    CHECK(ps.fill != nullptr);
    ps.fill->color = makeColor(1, 2, 3);
    CHECK_EQ(chart->chart->series[1].fill.color, makeColor(1, 2, 3));
    CHECK_EQ(api::partStyles(*chart->chart, kPartAxis, 7, ps), kErrAxis);
    CHECK_EQ(api::changeChartType(doc, chart->id, kPie), kOK);
    CHECK_EQ(chart->chart->type, int32_t(kPie));
}

TEST(layout_every_chart_type) {
    EstimatingMeasurer m;
    const int32_t types[] = {1, 2, 3, 4, 5, 6, 7, 8, 100, 101, 102, 103, 104, 105};
    for (int32_t t : types) {
        Document doc;
        ObjectId id;
        CHECK_EQ(api::chartFromData(doc, t, 1, sampleData(), {}, id), kOK);
        Object* chart = doc.find(id);
        chart->chart->values.position = 1;
        chart->chart->axes[2].majorGrid = true;
        chart->chart->axes[0].titlePosition = 3;
        chart->chart->axes[0].title = "Category";
        Scene scene;
        buildDocumentScene(doc, scene, m);
        CHECK(scene.ops.size() > 5);
        int32_t pt = 0, ps = 0;
        Rect plot = chartPlotRect(*chart, m);
        CHECK(!plot.empty());
        hitTestChart(*chart, {(plot.l + plot.r) / 2, (plot.t + plot.b) / 2}, m, pt, ps);
        CHECK(pt >= 0);
    }
}

TEST(serialization_roundtrip_and_undo) {
    Document doc;
    ObjectId id, t;
    api::chartFromData(doc, 4, 1, sampleData(), {}, id);
    api::drawText(doc, {0, 0, 100, 30}, "Ünïcödé テキスト", t);
    doc.find(id)->chart->legend.texts[1] = "Custom";
    std::string s = doc.serialize();
    Document back;
    CHECK_EQ(back.deserialize(s), kOK);
    CHECK_EQ(back.objects.size(), size_t(2));
    CHECK_EQ(back.find(t)->content, std::string("Ünïcödé テキスト"));
    CHECK_EQ(back.find(id)->chart->legend.texts[1], std::string("Custom"));
    CHECK_EQ(back.serialize(), s);
    CHECK_EQ(back.deserialize("{\"format\":\"other\"}"), kErrFileType);
    CHECK_EQ(back.deserialize("{\"format\":\"com.4d.chart\",\"version\":99}"), kErrNewerVersion);

    doc.checkpoint();
    api::deleteObjects(doc, -1);
    CHECK(doc.objects.empty());
    CHECK(doc.undo());
    CHECK_EQ(doc.objects.size(), size_t(2));
    CHECK(doc.redo());
    CHECK(doc.objects.empty());
}

TEST(groups_and_arrangement) {
    Document doc;
    ObjectId a, b, c;
    api::drawRectangle(doc, {0, 0, 10, 10}, 0, a);
    api::drawOval(doc, {20, 20, 30, 30}, b);
    api::drawOval(doc, {40, 40, 50, 50}, c);
    ObjectId g = doc.group({a, b});
    CHECK(g > 0);
    int32_t n;
    CHECK_EQ(api::count(doc, -1, n), kOK);
    CHECK_EQ(n, 2);
    CHECK_EQ(api::count(doc, g, n), kOK);
    CHECK_EQ(n, 2);
    ObjectId inner;
    CHECK_EQ(api::getId(doc, g, 2, inner), kOK);
    CHECK_EQ(inner, b);
    doc.sendToBack({c});
    CHECK_EQ(doc.objects.front().id, c);
    auto ids = doc.ungroup(g);
    CHECK_EQ(ids.size(), size_t(2));
    CHECK_EQ(api::count(doc, -1, n), kOK);
    CHECK_EQ(n, 3);
}

TEST(area_registry_and_commands) {
    auto& reg = api::Registry::shared();
    int32_t id = reg.create(true);
    auto area = reg.get(id);
    CHECK(area != nullptr);
    ObjectId r;
    api::drawRectangle(area->doc, {0, 0, 10, 10}, 0, r);
    CHECK_EQ(api::doCommand(*area, 2009), kOK);  // select all
    CHECK_EQ(api::doCommand(*area, 2007), kOK);  // duplicate
    CHECK_EQ(area->doc.objects.size(), size_t(2));
    CHECK_EQ(api::doCommand(*area, 2001), kOK);  // undo
    CHECK_EQ(area->doc.objects.size(), size_t(1));
    CHECK_EQ(api::doCommand(*area, 99999), kErrCommand);
    area->doc.deselectAll();
    CHECK_EQ(api::doCommand(*area, 2006), kErrItemDisabled);
    area->doc.settings.expertMode = 1;
    area->doc.settings.expertDisabled.insert(2009);
    CHECK(!api::menuStatus(*area, 2009).available);
    CHECK(reg.destroy(id));
    CHECK(reg.get(id) == nullptr);
    api::setError(7, 12);
    CHECK_EQ(api::lastError(7), 12);
    CHECK_EQ(api::errorMessage(12), std::string("Invalid object ID."));
}

TEST(area_to_area) {
    Document a, b;
    ObjectId id;
    api::drawOval(a, {0, 0, 10, 10}, id);
    a.settings.width = 1000;
    CHECK_EQ(api::areaToArea(a, b, 3), kOK);
    CHECK_EQ(b.objects.size(), size_t(1));
    CHECK_EQ(b.settings.width, 1000.0);
    CHECK_EQ(api::areaToArea(a, b, 0), kErrAreaToAreaScope);
}

TEST(page_setup) {
    Document d;
    // No page setup: a printed page is the document itself.
    Rect r = api::printPageRect(d);
    CHECK_EQ(r.l, 0.0);
    CHECK_EQ(r.r, d.settings.width);
    // Landscape A4 with 18/20 pt margins: the document becomes the printable area and a printed
    // page is the whole sheet, the document's origin at the top-left margin.
    PageSetup page{841.89, 595.28, 2, 18, 20, 18, 20};
    api::applyPageSetup(d, page);
    CHECK(std::abs(d.settings.width - 805.89) < 1e-9);
    CHECK(std::abs(d.settings.height - 555.28) < 1e-9);
    r = api::printPageRect(d);
    CHECK_EQ(r.l, -18.0);
    CHECK_EQ(r.t, -20.0);
    CHECK(std::abs(r.width() - 841.89) < 1e-9);
    CHECK(std::abs(r.height() - 595.28) < 1e-9);
    // Saved with the document.
    Document back;
    CHECK_EQ(back.deserialize(d.serialize()), kOK);
    CHECK(back.settings.page.valid());
    CHECK_EQ(back.settings.page.orientation, 2);
    CHECK_EQ(back.settings.page.top, 20.0);
    CHECK_EQ(back.settings.width, d.settings.width);
    // Undoable: the size and the page setup come back together.
    CHECK(d.undo());
    CHECK(!d.settings.page.valid());
    CHECK_EQ(d.settings.width, 588.0);
    // Available in the menu; carried out by the plugin layer.
    api::Area area;
    CHECK(api::menuStatus(area, api::kCommandPageSetup).available);
    CHECK_EQ(api::menuStatus(area, api::kCommandPageSetup).name, std::string("Page Setup"));
}

TEST(strings_complete_in_every_language) {
    // Every language has exactly the English keys, with the same {placeholders}.
    auto placeholders = [](const std::string& s) {
        std::vector<std::string> out;
        for (size_t at = s.find('{'); at != std::string::npos; at = s.find('{', at + 1)) {
            size_t end = s.find('}', at);
            if (end != std::string::npos) out.push_back(s.substr(at, end - at + 1));
        }
        std::sort(out.begin(), out.end());
        return out;
    };
    auto english = i18n::keys(i18n::kEnglish);
    CHECK(english.size() > 100);
    for (int32_t lang = i18n::kJapanese; lang <= i18n::kSpanish; ++lang) {
        CHECK(i18n::keys(lang) == english);
        for (const auto& key : english) {
            CHECK(!i18n::text(key, lang).empty());
            CHECK(placeholders(i18n::text(key, lang)) == placeholders(i18n::text(key, i18n::kEnglish)));
        }
    }
    CHECK_EQ(i18n::fromCode("ja"), i18n::kJapanese);
    CHECK_EQ(i18n::fromCode("fr-FR"), i18n::kFrench);
    CHECK_EQ(i18n::fromCode("de_CH"), i18n::kGerman);
    CHECK_EQ(i18n::fromCode("ES"), i18n::kSpanish);
    CHECK_EQ(i18n::fromCode("pt"), i18n::kEnglish);
    CHECK_EQ(i18n::tr("no.such.key", i18n::kJapanese), std::string("no.such.key"));
    CHECK_EQ(i18n::tr("pattern.n", i18n::kFrench, "n", "7"), std::string("Motif 7"));
}

TEST(menu_names_follow_area_language) {
    api::Area area;
    int32_t saved = i18n::language4D();
    i18n::set4DLanguage(i18n::kEnglish);
    CHECK_EQ(api::menuStatus(area, 2001).name, std::string("Undo"));
    i18n::set4DLanguage(i18n::kGerman);  // follows 4D while the property is 0
    CHECK_EQ(api::menuStatus(area, 2001).name, std::string("Widerrufen"));
    area.doc.settings.areaProperties[i18n::kLanguageProperty] = i18n::kJapanese;
    CHECK_EQ(api::menuStatus(area, 2001).name, std::string("取り消し"));
    CHECK_EQ(api::menuStatus(area, 6006).name, std::string("値を表示"));
    CHECK_EQ(api::menuStatus(area, 10005).name, std::string("カラー 5"));
    area.doc.settings.areaProperties[i18n::kLanguageProperty] = i18n::kSpanish;
    CHECK_EQ(api::menuStatus(area, 1008).name, std::string("Ajustar página"));
    CHECK(api::menuStatus(area, 99999).name.empty());
    i18n::set4DLanguage(saved);
}

namespace {
struct LabelOp { std::string text; Point anchor; int32_t axis; };
std::vector<LabelOp> axisLabels(const Document& doc) {
    EstimatingMeasurer m;
    Scene s;
    buildDocumentScene(doc, s, m);
    std::vector<LabelOp> out;
    for (const auto& op : s.ops)
        if (op.kind == DrawOp::Kind::Text && op.partType == kPartLabel) out.push_back({op.text, op.anchor, op.partSpecifics});
    return out;
}
}  // namespace

TEST(axis_label_attributes) {
    Document d;
    ObjectId id;
    ChartData data;
    data.categories = {"Alpha", "Beta", "Gamma", "Delta", "Epsilon"};
    data.series = {"S"};
    data.values = {1500000, 2500000, 1800000, 900000, 2100000};
    CHECK_EQ(api::chartFromData(d, kColumn, 1, data, {}, id), kOK);
    Object* o = nullptr;
    CHECK_EQ(api::chartObject(d, id, o), kOK);
    EstimatingMeasurer m;
    // Value labels (right-aligned at their anchor) stay inside the chart: the space beside a
    // vertical axis is the labels' width.
    for (const auto& l : axisLabels(d))
        if (l.axis == 2) CHECK(l.anchor.x - m.width(l.text, o->chart->axes[2].labelText) >= o->bounds.l - 0.5);
    Rect plot = chartPlotRect(*o, m);
    auto categories = [&] {
        std::vector<LabelOp> out;
        for (const auto& l : axisLabels(d))
            if (l.axis == 0) out.push_back(l);
        return out;
    };
    // Default: below the plot, every label.
    auto below = categories();
    CHECK_EQ(below.size(), size_t(5));
    CHECK(below[0].anchor.y > plot.b);
    // Position 1 (Top): above the plot.
    o->chart->axes[0].labelPosition = 1;
    Rect plotTop = chartPlotRect(*o, m);
    for (const auto& l : categories()) CHECK(l.anchor.y < plotTop.t);
    o->chart->axes[0].labelPosition = 3;
    // Value labels on the right (4).
    o->chart->axes[2].labelPosition = 4;
    Rect plotRight = chartPlotRect(*o, m);
    for (const auto& l : axisLabels(d))
        if (l.axis == 2) CHECK(l.anchor.x > plotRight.r);
    o->chart->axes[2].labelPosition = 2;
    // Frequency 2: labels 1, 3 and 5 (the last label always shows).
    o->chart->axes[0].labelFrequency = 2;
    auto every2 = categories();
    CHECK_EQ(every2.size(), size_t(3));
    CHECK_EQ(every2[1].text, std::string("Gamma"));
    CHECK_EQ(every2[2].text, std::string("Epsilon"));
    o->chart->axes[0].labelFrequency = 1;
    // Staggered (4): neighbours alternate between two rows.
    o->chart->axes[0].labelOrientation = 4;
    auto staggered = categories();
    CHECK_EQ(staggered.size(), size_t(5));
    CHECK(staggered[1].anchor.y > staggered[0].anchor.y);
    CHECK_EQ(staggered[2].anchor.y, staggered[0].anchor.y);
    // Wrap around (5): a long label breaks into lines within its slot.
    d.objects[0].chart->data.categories[0] = "A rather long category name that cannot fit";
    o = &d.objects[0];
    o->chart->axes[0].labelOrientation = 5;
    size_t lines = 0;
    for (const auto& l : categories())
        if (l.anchor.x == categories()[0].anchor.x) ++lines;
    CHECK(lines > 1);
    // Saved with the document.
    o->chart->axes[0].labelFrequency = -1;
    Document back;
    CHECK_EQ(back.deserialize(d.serialize()), kOK);
    CHECK_EQ(back.objects[0].chart->axes[0].labelFrequency, -1);
    CHECK_EQ(back.objects[0].chart->axes[0].labelOrientation, 5);
}

TEST(chart_option_extension_block) {
    Document d;
    ObjectId id;
    ChartData data;
    data.categories = {"A", "B"};
    data.series = {"S1", "S2", "S3"};
    data.values = {1, 2, 3, 4, 5, 6};
    CHECK_EQ(api::chartFromData(d, kColumn, 1, data, {}, id), kOK);
    Object* o = nullptr;
    CHECK_EQ(api::chartObject(d, id, o), kOK);
    ChartSpec& c = *o->chart;
    // Legacy arrays: legacy length in and out.
    CHECK_EQ(c.setOptions({1, 2, 50, 10}), kOK);
    CHECK(c.optionsForGet() == (std::vector<int32_t>{1, 2, 50, 10}));
    // Element 32, palette 2 (colour-blind safe): kept, returned, applied to default colours.
    c.series[1].fill.color = makeColor(0x12, 0x34, 0x56);  // set explicitly: stays
    std::vector<int32_t> codes(32, 0);
    codes[0] = 1;
    codes[31] = 2;
    CHECK_EQ(c.setOptions(codes), kOK);
    CHECK_EQ(c.option(32, 0), 2);
    CHECK_EQ(c.option(1, 0), 1);
    CHECK_EQ(c.optionsForGet().size(), size_t(40));
    CHECK_EQ(c.series[0].fill.color, ChartSpec::paletteColor(2, 0));
    CHECK_EQ(c.series[0].line.color, ChartSpec::paletteColor(2, 0));
    CHECK_EQ(c.series[1].fill.color, makeColor(0x12, 0x34, 0x56));
    CHECK_EQ(c.series[2].fill.color, ChartSpec::paletteColor(2, 2));
    // Out of range: error 52, nothing changes.
    codes[31] = 9;
    CHECK_EQ(c.setOptions(codes), int32_t(kErrNoAttribute));
    CHECK_EQ(c.option(32, 0), 2);
    // A legacy-length array leaves the extension block alone.
    CHECK_EQ(c.setOptions({0, 0, 0, 30}), kOK);
    CHECK_EQ(c.option(32, 0), 2);
    // The block survives a type change; the legacy part takes the new type's defaults.
    CHECK_EQ(api::changeChartType(d, id, kLine), kOK);
    CHECK_EQ(o->chart->option(32, 0), 2);
    CHECK_EQ(o->chart->optionsForGet().size(), size_t(40));
    // Saved with the document; clearing the block brings back the legacy length.
    Document back;
    CHECK_EQ(back.deserialize(d.serialize()), kOK);
    CHECK_EQ(back.objects[0].chart->option(32, 0), 2);
    std::vector<int32_t> cleared(32, 0);
    CHECK_EQ(o->chart->setOptions(cleared), kOK);
    CHECK_EQ(o->chart->optionsForGet().size(), ChartSpec::defaultOptions(kLine).size());
    CHECK_EQ(o->chart->series[0].fill.color, ChartSpec::paletteColor(0, 0));
}

namespace {
ObjectId optionChart(Document& d, int32_t type, std::vector<double> values, int series = 1) {
    ChartData data;
    for (size_t i = 0; i < values.size() / size_t(series); ++i) data.categories.push_back("C" + std::to_string(i + 1));
    for (int s = 0; s < series; ++s) data.series.push_back("S" + std::to_string(s + 1));
    data.values = std::move(values);
    ObjectId id = 0;
    api::chartFromData(d, type, 1, data, {}, id);
    return id;
}
std::vector<int32_t> withOptions(std::initializer_list<std::pair<int, int32_t>> set) {
    std::vector<int32_t> codes(32, 0);
    for (auto [e, v] : set) {
        if (size_t(e) > codes.size()) codes.resize(size_t(e), 0);
        codes[size_t(e - 1)] = v;
    }
    return codes;
}
std::vector<DrawOp> partOps(const Document& d, int32_t partType) {
    EstimatingMeasurer m;
    Scene s;
    buildDocumentScene(d, s, m);
    std::vector<DrawOp> out;
    for (const auto& op : s.ops)
        if (op.partType == partType) out.push_back(op);
    return out;
}
}  // namespace

TEST(chart_options_phase2) {
    // 21: logarithmic axis, decades as labels, values <= 0 not drawn.
    {
        Document d;
        ObjectId id = optionChart(d, kColumn, {3, 0, 40, 2200});
        CHECK_EQ(d.objects[0].chart->setOptions(withOptions({{21, 1}})), kOK);
        std::vector<std::string> labels;
        for (const auto& op : partOps(d, kPartLabel))
            if (op.partSpecifics == 2) labels.push_back(op.text);
        CHECK(labels == (std::vector<std::string>{"1", "10", "100", "1000", "10000"}));
        int bars = 0;
        for (const auto& op : partOps(d, kPartSeries))
            if (op.kind == DrawOp::Kind::Rect && op.partSpecifics % 100 == 1) ++bars;  // not the legend key
        CHECK_EQ(bars, 3);  // the 0 is skipped
        (void)id;
    }
    // 23: smooth passes through every point without overshoot; step changes halfway.
    {
        std::vector<Point> pts{{0, 10}, {10, 10}, {20, 50}, {30, 40}};
        auto smooth = shapeLine(pts, 1, false);
        CHECK(smooth.size() > pts.size());
        for (const auto& p : smooth) {
            if (p.x <= 10) CHECK(std::fabs(p.y - 10) < 1e-9);  // flat stays flat
            CHECK(p.y >= 10 - 1e-9 && p.y <= 50 + 1e-9);        // never beyond the data
        }
        for (const auto& q : pts) {
            bool hit = false;
            for (const auto& p : smooth) hit = hit || (std::fabs(p.x - q.x) < 1e-9 && std::fabs(p.y - q.y) < 1e-9);
            CHECK(hit);
        }
        auto step = shapeLine(pts, 2, false);
        CHECK_EQ(step.size(), size_t(2 + 2 * 3));
        CHECK_EQ(step[1].x, 5.0);
        CHECK_EQ(step[1].y, 10.0);
        CHECK(shapeLine({{0, 0}, {10, 5}, {5, 9}}, 1, false).size() == 3);  // not one-way: straight
    }
    // 24, 25, 26, 28: markers, trend lines (part 10), moving average from the period, round bars.
    {
        Document d;
        optionChart(d, kLine, {5, 7, 6, 9, 11, 10});
        CHECK_EQ(d.objects[0].chart->setOptions(withOptions({{24, 2}, {25, 1}})), kOK);
        int circles = 0;
        for (const auto& op : partOps(d, kPartSeries))
            if (op.kind == DrawOp::Kind::Oval) ++circles;
        CHECK_EQ(circles, 6);
        CHECK_EQ(partOps(d, kPartTrend).size(), size_t(1));
        CHECK_EQ(d.objects[0].chart->setOptions(withOptions({{25, 2}, {26, 4}})), kOK);
        auto avg = partOps(d, kPartTrend);
        CHECK_EQ(avg.size(), size_t(1));
        CHECK_EQ(avg[0].path.size(), size_t(3));  // categories 4, 5 and 6
        CHECK_EQ(d.objects[0].chart->setOptions(withOptions({{26, 1}})), int32_t(kErrNoAttribute));
        Document c;
        optionChart(c, kColumn, {5, 7});
        CHECK_EQ(c.objects[0].chart->setOptions(withOptions({{28, 6}})), kOK);
        int round = 0;
        for (const auto& op : partOps(c, kPartSeries))
            if (op.kind == DrawOp::Kind::RoundRect && op.radius == 6) ++round;
        CHECK_EQ(round, 2);
    }
    // 27, 29: donut ring (no point near the centre) and leader lines (part 13).
    {
        Document d;
        optionChart(d, kPie, {30, 20, 50});
        d.objects[0].chart->values.position = 1;
        CHECK_EQ(d.objects[0].chart->setOptions(withOptions({{27, 50}, {29, 1}})), kOK);
        std::vector<DrawOp> wedges;
        for (const auto& op : partOps(d, kPartSeries))
            if (op.kind == DrawOp::Kind::Path) wedges.push_back(op);  // not the legend keys
        CHECK_EQ(wedges.size(), size_t(3));
        Rect b{1e9, 1e9, -1e9, -1e9};
        for (const auto& w : wedges)
            for (const auto& c : w.path)
                if (c.verb != PathCommand::Close) b = {std::min(b.l, c.p.x), std::min(b.t, c.p.y), std::max(b.r, c.p.x), std::max(b.b, c.p.y)};
        Point centre{(b.l + b.r) / 2, (b.t + b.b) / 2};
        double radius = b.width() / 2;
        for (const auto& w : wedges)
            for (const auto& c : w.path)
                if (c.verb != PathCommand::Close) CHECK(std::hypot(c.p.x - centre.x, c.p.y - centre.y) > radius * 0.45);
        CHECK_EQ(partOps(d, kPartLeader).size(), size_t(3));
        CHECK_EQ(d.objects[0].chart->setOptions(withOptions({{27, 95}})), int32_t(kErrNoAttribute));
    }
    // Parts 10 and 13 have line styles; the trend style is saved only when changed.
    {
        Document d;
        optionChart(d, kLine, {1, 2});
        ChartSpec& c = *d.objects[0].chart;
        CHECK(d.serialize().find("\"trend\"") == std::string::npos);
        api::PartStyles ps;
        CHECK_EQ(api::partStyles(c, kPartTrend, 100, ps), kOK);
        CHECK(ps.line != nullptr);
        ps.line->width = 3;
        CHECK_EQ(api::partStyles(c, kPartLeader, 0, ps), kOK);
        CHECK(ps.line == &c.leaderLine);
        Document back;
        CHECK_EQ(back.deserialize(d.serialize()), kOK);
        CHECK_EQ(back.objects[0].chart->series[0].trend.width, 3.0);
        CHECK_EQ(api::partStyles(c, kPartTrend, 900, ps), int32_t(kErrObjectIndex));
    }
    // Gradient patterns are accepted for object fills.
    {
        Document d;
        ObjectId r;
        api::drawRectangle(d, {0, 0, 10, 10}, 0, r);
        CHECK_EQ(api::setFill(d, r, FillStyle{kPatternGradientVertical, kBlack}), kOK);
        CHECK_EQ(api::setFill(d, r, FillStyle{99, kBlack}), int32_t(kErrScope));
    }
}

TEST(second_axis_and_combination) {
    // Series 2 (values 10x series 1) on the second axis: both span the plot on their own scales.
    Document d;
    optionChart(d, kLine, {1, 2, 3, 4, 100, 200, 300, 400}, 2);
    ChartSpec& c = *d.objects[0].chart;
    auto lines = [&] {
        std::vector<DrawOp> out;
        for (const auto& op : partOps(d, kPartSeries))
            if (op.kind == DrawOp::Kind::Path && op.partSpecifics % 100 == 1 && !op.hasFill) out.push_back(op);
        return out;
    };
    auto topOf = [](const DrawOp& op) {
        double t = 1e9;
        for (const auto& p : op.path) t = std::min(t, p.p.y);
        return t;
    };
    auto before = lines();
    CHECK_EQ(before.size(), size_t(2));
    CHECK(topOf(before[0]) > topOf(before[1]) + 50);  // one scale: series 1 hugs the bottom
    CHECK_EQ(c.setOptions(withOptions({{30, 2}})), kOK);
    auto after = lines();
    CHECK(std::fabs(topOf(after[0]) - topOf(after[1])) < 15);  // own scales: both reach the top
    std::vector<std::string> second;
    for (const auto& op : partOps(d, kPartLabel))
        if (op.partSpecifics == 3) second.push_back(op.text);
    CHECK(!second.empty());
    CHECK_EQ(second.back(), std::string("400"));
    // The second axis' labels are to the right of the plot.
    EstimatingMeasurer m;
    Rect plot = chartPlotRect(d.objects[0], m);
    for (const auto& op : partOps(d, kPartLabel))
        if (op.partSpecifics == 3) CHECK(op.anchor.x > plot.r);
    // Saved only once changed.
    CHECK(d.serialize().find("\"axes\"") != std::string::npos);
    Document back;
    CHECK_EQ(back.deserialize(d.serialize()), kOK);
    CHECK_EQ(back.objects[0].chart->axes[3].labelPosition, 4);
    c.axes[3].title = "Second";
    CHECK_EQ(back.deserialize(d.serialize()), kOK);
    CHECK_EQ(back.objects[0].chart->axes[3].title, std::string("Second"));
    api::PartStyles ps;
    CHECK_EQ(api::partStyles(c, kPartAxis, 3, ps), kOK);
    CHECK_EQ(api::partStyles(c, kPartAxis, 4, ps), int32_t(kErrAxis));

    // Combination: series 2 of a column chart as a line; one bar per category remains.
    Document col;
    optionChart(col, kColumn, {5, 6, 7, 50, 60, 70}, 2);
    CHECK_EQ(col.objects[0].chart->setOptions(withOptions({{3, 0}, {4, 30}, {31, 2}})), kOK);
    int bars = 0, linePaths = 0;
    for (const auto& op : partOps(col, kPartSeries)) {
        if (op.kind == DrawOp::Kind::Rect && op.partSpecifics % 100 == 1 && op.rect.width() > 10) {  // not a marker
            ++bars;
            CHECK_EQ(op.partSpecifics / 100, 1);
        }
        if (op.kind == DrawOp::Kind::Path && op.partSpecifics == 201) ++linePaths;
    }
    CHECK_EQ(bars, 3);
    CHECK_EQ(linePaths, 1);
    // Stacked: a series on the second axis is not stacked onto the others.
    Document st;
    optionChart(st, kColumn, {5, 6, 5, 6, 1000, 1000}, 3);
    CHECK_EQ(st.objects[0].chart->setOptions(withOptions({{2, 1}, {4, 30}, {30, 4}})), kOK);
    std::vector<std::string> mainLabels;
    for (const auto& op : partOps(st, kPartLabel))
        if (op.partSpecifics == 2) mainLabels.push_back(op.text);
    CHECK(!mainLabels.empty());
    CHECK(std::stod(mainLabels.back()) < 100);  // the main axis covers 5+5 and 6+6 only
}

TEST(text_style_runs_follow_edits) {
    Document d;
    ObjectId id = 0;
    CHECK(api::drawText(d, Rect{10, 10, 300, 100}, "Hello world", id) == 0);
    Object& o = *d.find(id);
    TextStyle bold = o.text;
    bold.style = kStyleBold;
    // Characters 6-10 ("world") bold: one run; plain characters need none.
    auto styles = characterStyles(o, 11);
    for (size_t i = 6; i < 11; ++i) styles[i] = bold;
    setCharacterStyles(o, styles);
    CHECK(o.runs.size() == 1 && o.runs[0].start == 6 && o.runs[0].length == 5);
    // Typing inside the run extends it; typing before it shifts it.
    o.content = "Hello woXrld";
    editRuns(o, 8, 8, 1);
    CHECK(o.runs.size() == 1 && o.runs[0].start == 6 && o.runs[0].length == 6);
    o.content = "Hi, Hello woXrld";
    editRuns(o, 0, 0, 4);
    CHECK(o.runs[0].start == 10 && o.runs[0].length == 6);
    // Text typed after a run takes its style; deleting across the boundary shortens it.
    CHECK(styleAt(o, 16).style == kStyleBold && styleAt(o, 5).style == kStylePlain);
    o.content = "Hi, Hello rld";  // "woX" deleted
    editRuns(o, 10, 13, 0);
    CHECK(o.runs[0].start == 10 && o.runs[0].length == 3);
    // All characters back to the object's style: no runs.
    setCharacterStyles(o, std::vector<TextStyle>(13, o.text));
    CHECK(o.runs.empty());
}

TEST(text_style_runs_saved_and_undone) {
    Document d;
    ObjectId id = 0;
    CHECK(api::drawText(d, Rect{10, 10, 300, 100}, "abcdef", id) == 0);
    CHECK(api::setHighlight(d, id, 2, 4) == 0);
    TextStyle red{-1, 24, kStyleItalic, makeColor(0xCC, 0, 0), -1};
    d.checkpoint();
    CHECK(api::setText(d, -3, red) == 0);  // scope -3: the highlighted characters
    Object& o = *d.find(id);
    CHECK(o.runs.size() == 1 && o.runs[0].start == 2 && o.runs[0].length == 2);
    CHECK(o.runs[0].style.size == 24 && o.runs[0].style.style == kStyleItalic);
    TextStyle got;
    CHECK(api::getText(d, -3, got) == 0);
    CHECK(got.size == 24 && got.color == makeColor(0xCC, 0, 0));
    CHECK(api::getText(d, id, got) == 0 && got.size == o.text.size);  // the object's own style
    // The native format keeps the runs.
    Document copy;
    CHECK(copy.deserialize(d.serialize()) == 0);
    CHECK(copy.find(id)->runs == o.runs);
    // Undo restores the plain text.
    CHECK(d.undo());
    CHECK(d.find(id)->runs.empty());
    // Not editing: error 46.
    d.editing = 0;
    CHECK(api::setText(d, -3, red) == kErrNotEditing);
}

TEST(text_menus_style_the_highlighted_characters) {
    api::Area area;
    area.offscreen = false;
    Document& d = area.doc;
    ObjectId id = 0;
    CHECK(api::drawText(d, Rect{10, 10, 300, 100}, "one two three", id) == 0);
    CHECK(api::setHighlight(d, id, 4, 7) == 0);  // "two"
    CHECK(api::doCommand(area, 9002) == 0);      // Bold
    CHECK(api::doCommand(area, 8005) == 0);      // 18 points
    Object& o = *d.find(id);
    CHECK(o.runs.size() == 1 && o.runs[0].start == 4 && o.runs[0].length == 3);
    CHECK(o.runs[0].style.style == kStyleBold && o.runs[0].style.size == 18);
    CHECK(o.text.style == kStylePlain);
    CHECK(api::doCommand(area, 9002) == 0);  // Bold again: off
    CHECK(o.runs.size() == 1 && o.runs[0].style.style == kStylePlain);
    // Select All while editing selects the characters; a size for the whole object reaches the runs.
    CHECK(api::doCommand(area, 2009) == 0);
    CHECK(d.highlightFirst == 0 && d.highlightLast == 13);
    d.editing = 0;
    d.select(id, 1);
    CHECK(api::setText(d, 0, TextStyle{-1, 30, -1, -1, -1}) == 0);
    CHECK(o.runs.empty() && o.text.size == 30);
}

TEST(styled_text_layout) {
    EstimatingMeasurer m;
    TextStyle base{0, 10, kStylePlain, kBlack, kJustLeft};
    TextStyle big = base;
    big.size = 30;
    // One style: the same lines as wrapText.
    std::string text = "alpha beta gamma delta epsilon";
    auto plain = layoutStyledText(text, {}, base, 60, m);
    auto wrapped = wrapText(text, 60, base, m);
    CHECK(plain.size() == wrapped.size());
    for (size_t i = 0; i < plain.size() && i < wrapped.size(); ++i) {
        std::string joined;
        for (const auto& span : plain[i].spans) joined += span.text;
        CHECK(joined == wrapped[i]);
    }
    // A big run makes its line taller, and splits the line into spans.
    auto lines = layoutStyledText("small BIG\nnext", {{6, 3, big}}, base, 500, m);
    CHECK(lines.size() == 2);
    CHECK(lines[0].spans.size() == 2 && lines[0].spans[1].text == "BIG");
    CHECK(lines[0].height == m.lineHeight(big) && lines[1].height == m.lineHeight(base));
    CHECK(lines[0].start == 0 && lines[0].length == 9 && lines[0].next == 10 && lines[1].start == 10);
}

// --------------------------------------------------------------------------------------------
// 3D charts

namespace {
ObjectId chart3D(Document& d, int32_t type, int nc, int ns) {
    ChartData data;
    for (int i = 0; i < nc; ++i) data.categories.push_back("C" + std::to_string(i + 1));
    for (int s = 0; s < ns; ++s) data.series.push_back("S" + std::to_string(s + 1));
    for (int s = 0; s < ns; ++s)
        for (int i = 0; i < nc; ++i) data.values.push_back(double((s * 7 + i * 13) % 17 + 3));
    ObjectId id = 0;
    api::chartFromData(d, type, 1, data, {}, id);
    return id;
}
std::vector<Point> opPoints(const DrawOp& op) {
    std::vector<Point> pts;
    for (const auto& c : op.path)
        if (c.verb != PathCommand::Close) pts.push_back(c.p);
    return pts;
}
// Separating axis test for convex polygons: the smallest overlap along any edge normal (<= 0
// when they are apart or only touch).
double screenOverlap(const std::vector<Point>& a, const std::vector<Point>& b) {
    double least = 1e300;
    for (const auto* poly : {&a, &b})
        for (size_t i = 0; i < poly->size(); ++i) {
            Point p = (*poly)[i], q = (*poly)[(i + 1) % poly->size()];
            double nx = q.y - p.y, ny = p.x - q.x, len = std::hypot(nx, ny);
            if (len < 1e-9) continue;
            nx /= len, ny /= len;
            double minA = 1e300, maxA = -1e300, minB = 1e300, maxB = -1e300;
            for (Point v : a) minA = std::min(minA, v.x * nx + v.y * ny), maxA = std::max(maxA, v.x * nx + v.y * ny);
            for (Point v : b) minB = std::min(minB, v.x * nx + v.y * ny), maxB = std::max(maxB, v.x * nx + v.y * ny);
            least = std::min(least, std::min(maxA, maxB) - std::max(minA, minB));
        }
    return least;
}
const DrawOp* plotPart(const Scene& s, int32_t specifics) {
    for (const auto& op : s.ops)
        if (op.partType == kPartPlot && op.partSpecifics == specifics) return &op;
    return nullptr;
}
}  // namespace

// Columns are drawn back to front at every angle: whenever two columns overlap on screen, the
// one drawn later is the nearer one. Which is nearer follows from the grid alone: columns in
// different categories are separated by a plane x = constant, those in different series by
// z = constant, and the one on the viewer's side of such a plane is in front. Each column is
// found from its front face, mapped back onto the floor.
TEST(depth_order_3d_columns_at_every_angle) {
    EstimatingMeasurer m;
    const int nc = 5, ns = 4;
    int failures = 0, overlaps = 0;
    for (double elevation : {5.0, 20.0, 45.0, 75.0})
        for (double rotation = 0; rotation < 360; rotation += 7.5) {
            Document d;
            ObjectId id = chart3D(d, k3DColumn, nc, ns);
            ChartSpec& c = *d.find(id)->chart;
            c.rotation = rotation;
            c.elevation = elevation;
            c.options[2] = c.options[3] = 95;  // wide columns overlap their neighbours on screen
            Scene s;
            buildDocumentScene(d, s, m);
            const DrawOp* floor = plotPart(s, 3);
            CHECK(floor != nullptr);
            if (!floor) return;
            std::vector<Point> f = opPoints(*floor);
            Point o = f[0], ex{f[1].x - o.x, f[1].y - o.y}, ez{f[3].x - o.x, f[3].y - o.y};
            double det = ex.x * ez.y - ex.y * ez.x;
            struct Column {
                int s, i;
                std::vector<std::vector<Point>> faces;
            };
            std::vector<Column> columns;
            std::vector<const DrawOp*> series;
            for (const auto& op : s.ops)
                if (op.partType == kPartSeries) series.push_back(&op);
            CHECK_EQ(series.size(), size_t(nc * ns * 3));  // front or back, one side, top
            for (size_t k = 0; k + 2 < series.size(); k += 3) {
                Column col{-1, -1, {}};
                int sides = 0;
                for (size_t j = k; j < k + 3; ++j) {
                    col.faces.push_back(opPoints(*series[j]));
                    sides |= 1 << (series[j]->partSpecifics % 100);
                    CHECK_EQ(series[j]->partSpecifics / 100, series[k]->partSpecifics / 100);
                    if (series[j]->partSpecifics % 100 != 1) continue;
                    // The front face's two floor corners are its lowest on screen.
                    std::vector<Point> q = col.faces.back();
                    std::sort(q.begin(), q.end(), [](Point a, Point b) { return a.y > b.y; });
                    Point mid{(q[0].x + q[1].x) / 2 - o.x, (q[0].y + q[1].y) / 2 - o.y};
                    double u = (mid.x * ez.y - mid.y * ez.x) / det, v = (ex.x * mid.y - ex.y * mid.x) / det;
                    col.i = int(std::floor(u * nc));
                    col.s = int(std::floor(v * ns));
                }
                CHECK_EQ(sides, (1 << 1) | (1 << 3) | (1 << 4));
                CHECK_EQ(col.s, series[k]->partSpecifics / 100 - 1);
                columns.push_back(std::move(col));
            }
            double sr = std::sin(rotation * 3.14159265358979 / 180), cr = std::cos(rotation * 3.14159265358979 / 180);
            for (size_t a = 0; a < columns.size(); ++a)
                for (size_t b = a + 1; b < columns.size(); ++b) {
                    double overlap = 0;
                    for (const auto& fa : columns[a].faces)
                        for (const auto& fb : columns[b].faces) overlap = std::max(overlap, screenOverlap(fa, fb));
                    if (overlap < 0.5) continue;
                    ++overlaps;
                    // Drawn later, b must be nearer: in front across x and z, wherever separated.
                    int di = columns[b].i - columns[a].i, ds = columns[b].s - columns[a].s;
                    double byX = di * sr, byZ = -ds * cr;  // > 0: b on the viewer's side
                    bool ok = (di == 0 || byX > -1e-9) && (ds == 0 || byZ > -1e-9) && (byX > 1e-9 || byZ > 1e-9);
                    if (!ok && failures++ < 5)
                        std::printf("  rotation %g elevation %g: column (%d,%d) drawn over (%d,%d)\n", rotation, elevation,
                                    columns[b].s, columns[b].i, columns[a].s, columns[a].i);
                }
        }
    CHECK_EQ(failures, 0);
    CHECK(overlaps > 1000);  // the test does compare overlapping columns
}

TEST(rotation_0_to_360) {
    EstimatingMeasurer m;
    auto scene = [&](double rotation) {
        Document d;
        ObjectId id = chart3D(d, k3DColumn, 4, 3);
        d.find(id)->chart->rotation = rotation;
        Scene s;
        buildDocumentScene(d, s, m);
        return s;
    };
    auto same = [](const Scene& a, const Scene& b) {
        if (a.ops.size() != b.ops.size()) return false;
        for (size_t k = 0; k < a.ops.size(); ++k) {
            std::vector<Point> p = opPoints(a.ops[k]), q = opPoints(b.ops[k]);
            if (p.size() != q.size() || a.ops[k].partSpecifics != b.ops[k].partSpecifics) return false;
            for (size_t j = 0; j < p.size(); ++j)
                if (std::fabs(p[j].x - q[j].x) > 1e-6 || std::fabs(p[j].y - q[j].y) > 1e-6) return false;
        }
        return true;
    };
    CHECK(same(scene(0), scene(360)));
    CHECK(same(scene(30), scene(390)));
    CHECK(same(scene(330), scene(-30)));
    CHECK(!same(scene(30), scene(210)));
    // The walls stand on the far sides: the back wall's foot is the floor's far edge (z = D at
    // 30 degrees, z = 0 at 210), the side wall's foot is x = 0 at 30 and x = W at 210.
    auto foot = [](const Scene& s, int32_t wall, size_t a, size_t b) {
        std::vector<Point> w = opPoints(*plotPart(s, wall)), f = opPoints(*plotPart(s, 3));
        auto near = [](Point p, Point q) { return std::fabs(p.x - q.x) < 1e-6 && std::fabs(p.y - q.y) < 1e-6; };
        auto has = [&](Point p) { return near(w[0], p) || near(w[1], p) || near(w[2], p) || near(w[3], p); };
        return has(f[a]) && has(f[b]);
    };
    Scene s30 = scene(30), s210 = scene(210), s120 = scene(120);
    CHECK(foot(s30, 1, 2, 3) && foot(s30, 2, 0, 3));
    CHECK(foot(s210, 1, 0, 1) && foot(s210, 2, 1, 2));
    // Value labels: left of the chart at 30 degrees, right of it at 120.
    auto valueLabels = [](const Scene& s, int32_t align) {
        int n = 0;
        for (const auto& op : s.ops)
            if (op.kind == DrawOp::Kind::Text && op.partType == kPartLabel && op.partSpecifics == 2) n += op.hAlign == align ? 1 : -1000;
        return n > 0;
    };
    CHECK(valueLabels(s30, 2));
    CHECK(valueLabels(s120, 0));
    CHECK(valueLabels(s210, 2));
}

TEST(lighting_3d_option) {
    EstimatingMeasurer m;
    auto faceColors = [&](double rotation, bool lighting) {
        Document d;
        ObjectId id = chart3D(d, k3DColumn, 3, 2);
        ChartSpec& c = *d.find(id)->chart;
        c.rotation = rotation;
        if (lighting) CHECK_EQ(c.setOptions(withOptions({{3, 70}, {4, 70}, {33, 1}})), kOK);
        Scene s;
        buildDocumentScene(d, s, m);
        std::map<int32_t, Color> colors;  // side -> colour, series 1
        for (const auto& op : s.ops)
            if (op.partType == kPartSeries && op.partSpecifics / 100 == 1) colors[op.partSpecifics % 100] = op.fill.color;
        return colors;
    };
    // Default: the legacy shades, at any rotation.
    Color base = ChartSpec::paletteColor(0, 0);
    auto scaled = [](Color c, double f) {
        auto g = [f](int v) { return std::clamp(int(std::lround(v * f)), 0, 255); };
        return makeColor(g(red(c)), g(green(c)), g(blue(c)));
    };
    auto tinted = [](Color c, double a) {
        auto g = [a](int v) { return std::clamp(int(std::lround(v + (255 - v) * a)), 0, 255); };
        return makeColor(g(red(c)), g(green(c)), g(blue(c)));
    };
    for (double r : {30.0, 150.0, 300.0}) {
        auto legacy = faceColors(r, false);
        CHECK_EQ(legacy[1], base);
        CHECK_EQ(legacy[3], scaled(base, 0.72));
        CHECK_EQ(legacy[4], tinted(base, 0.3));
    }
    // Option 33: shaded by the angle to the light, so the colours change as the chart turns.
    auto lit30 = faceColors(30, true), lit80 = faceColors(80, true);
    CHECK(lit30[1] != base && lit30[3] != scaled(base, 0.72));
    CHECK(red(lit30[3]) + green(lit30[3]) + blue(lit30[3]) < red(lit30[1]) + green(lit30[1]) + blue(lit30[1]));
    CHECK(lit30[1] != lit80[1]);
    CHECK(lit30[3] != lit80[3]);
    // Validated as the other extension elements: 0 or 1.
    Document d;
    ObjectId id = chart3D(d, k3DColumn, 3, 2);
    CHECK_EQ(d.find(id)->chart->setOptions(withOptions({{33, 2}})), int32_t(kErrNoAttribute));
}

// In perspective (option 34) the order follows the eye, not the rotation alone: a column is in
// front across a separating plane when the eye is on its side of it. Columns are found by their
// faces' series and category.
TEST(depth_order_3d_columns_in_perspective) {
    EstimatingMeasurer m;
    const int nc = 5, ns = 4;
    const double kDeg = 3.14159265358979 / 180;
    int failures = 0, overlaps = 0;
    for (double elevation : {10.0, 30.0, 60.0})
        for (double rotation = 0; rotation < 360; rotation += 15) {
            Document d;
            ObjectId id = chart3D(d, k3DColumn, nc, ns);
            ChartSpec& c = *d.find(id)->chart;
            c.rotation = rotation;
            c.elevation = elevation;
            std::vector<int32_t> codes = c.options;
            codes[2] = codes[3] = 95;
            codes.resize(40, 0);
            codes[33] = 1;  // element 34: perspective
            CHECK_EQ(c.setOptions(codes), kOK);
            Scene s;
            buildDocumentScene(d, s, m);
            struct Column {
                int s, i;
                std::vector<std::vector<Point>> faces;
            };
            std::vector<Column> columns;
            for (const auto& op : s.ops) {
                if (op.partType != kPartSeries) continue;
                int sr = op.partSpecifics / 100 - 1;
                if (columns.empty() || columns.back().s != sr || columns.back().i != op.category) columns.push_back({sr, op.category, {}});
                columns.back().faces.push_back(opPoints(op));
            }
            CHECK_EQ(columns.size(), size_t(nc * ns));  // each column's faces together
            double W = nc, D = ns, H = nc * 0.75, diag = std::sqrt(W * W + H * H + D * D);
            double sr = std::sin(rotation * kDeg), cr = std::cos(rotation * kDeg), ce = std::cos(elevation * kDeg);
            double eyeX = W / 2 + sr * ce * 2.5 * diag, eyeZ = D / 2 - cr * ce * 2.5 * diag;
            for (size_t a = 0; a < columns.size(); ++a)
                for (size_t b = a + 1; b < columns.size(); ++b) {
                    double overlap = 0;
                    for (const auto& fa : columns[a].faces)
                        for (const auto& fb : columns[b].faces) overlap = std::max(overlap, screenOverlap(fa, fb));
                    if (overlap < 0.5) continue;
                    ++overlaps;
                    int ia = columns[a].i, ib = columns[b].i, sa = columns[a].s, sb = columns[b].s;
                    // > 0: b on the eye's side of a plane between them
                    double byX = ia == ib ? 0 : (ib > ia ? eyeX - (ia + 1) : (ia) - eyeX);
                    double byZ = sa == sb ? 0 : (sb > sa ? eyeZ - (sa + 1) : (sa) - eyeZ);
                    bool ok = (ia == ib || byX > 0) && (sa == sb || byZ > 0);
                    if (!ok && failures++ < 5)
                        std::printf("  perspective %g/%g: column (%d,%d) drawn over (%d,%d)\n", rotation, elevation, sb, ib, sa, ia);
                }
        }
    CHECK_EQ(failures, 0);
    CHECK(overlaps > 200);
}

TEST(options_3d_phase_b) {
    EstimatingMeasurer m;
    // Ranges of elements 34-39
    {
        Document d;
        ObjectId id = chart3D(d, k3DColumn, 3, 2);
        ChartSpec& c = *d.find(id)->chart;
        for (auto [e, bad] : std::vector<std::pair<int, int32_t>>{{34, 2}, {35, 4}, {36, 2}, {37, 4}, {38, 8}, {39, 2}, {35, -1}})
            CHECK_EQ(c.setOptions(withOptions({{3, 70}, {4, 70}, {e, bad}})), int32_t(kErrNoAttribute));
        CHECK_EQ(c.setOptions(withOptions({{3, 70}, {4, 70}, {34, 1}, {35, 3}, {36, 1}, {37, 3}, {38, 7}, {39, 1}})), kOK);
        CHECK_EQ(c.optionsForGet().size(), size_t(40));
        CHECK_EQ(c.option(38, 0), 7);
    }
    auto sceneOf = [&](int32_t type, std::initializer_list<std::pair<int, int32_t>> opts, bool labels = false) {
        Document d;
        ObjectId id = chart3D(d, type, 4, 3);
        ChartSpec& c = *d.find(id)->chart;
        std::vector<int32_t> codes = c.options;
        codes.resize(40, 0);
        for (auto [e, v] : opts) codes[size_t(e - 1)] = v;
        CHECK_EQ(c.setOptions(codes), kOK);
        if (labels) c.values.position = 1;
        Scene s;
        buildDocumentScene(d, s, m);
        return s;
    };
    auto count = [](const Scene& s, auto pred) { return std::count_if(s.ops.begin(), s.ops.end(), pred); };
    auto series = [](const DrawOp& op) { return op.partType == kPartSeries; };
    // Perspective changes the picture; the legacy projection is the default.
    Scene ortho = sceneOf(k3DColumn, {}), persp = sceneOf(k3DColumn, {{34, 1}});
    CHECK(opPoints(*plotPart(ortho, 3))[0].x != opPoints(*plotPart(persp, 3))[0].x ||
          opPoints(*plotPart(ortho, 3))[1].y != opPoints(*plotPart(persp, 3))[1].y);
    // Shapes: cylinders have a 32-sided top, cones no top, pyramids triangles only.
    Scene cyl = sceneOf(k3DColumn, {{35, 1}}), cone = sceneOf(k3DColumn, {{35, 2}}), pyr = sceneOf(k3DColumn, {{35, 3}});
    CHECK_EQ(count(cyl, [](const DrawOp& op) { return op.partType == kPartSeries && op.partSpecifics % 100 == 4 && opPoints(op).size() == 32; }), 12);
    CHECK(count(cyl, series) > 12 * 8);
    CHECK_EQ(count(cone, [](const DrawOp& op) { return op.partType == kPartSeries && op.partSpecifics % 100 == 4; }), 0);
    CHECK(count(cone, series) > 12 * 8);
    CHECK(count(pyr, series) >= 12 * 2);
    CHECK_EQ(count(pyr, [](const DrawOp& op) { return op.partType == kPartSeries && opPoints(op).size() != 3; }), 0);
    // Shadows: translucent, on the floor and inside it.
    Scene shadow = sceneOf(k3DColumn, {{39, 1}});
    std::vector<Point> floor = opPoints(*plotPart(shadow, 3));
    auto insideFloor = [&](Point p) {
        bool inside = false;
        for (size_t i = 0, j = floor.size() - 1; i < floor.size(); j = i++)
            if ((floor[i].y > p.y) != (floor[j].y > p.y) &&
                p.x < (floor[j].x - floor[i].x) * (p.y - floor[i].y) / (floor[j].y - floor[i].y) + floor[i].x)
                inside = !inside;
        return inside;
    };
    int shadows = 0;
    for (const auto& op : shadow.ops)
        if (op.partType == kPartPlot && op.partSpecifics == 3 && op.opacity < 1) {
            ++shadows;
            Point c{0, 0};
            for (Point p : opPoints(op)) c = {c.x + p.x, c.y + p.y};
            c = {c.x / double(opPoints(op).size()), c.y / double(opPoints(op).size())};
            CHECK(insideFloor(c));
        }
    CHECK(shadows > 0 && shadows <= 12);
    CHECK_EQ(count(ortho, [](const DrawOp& op) { return op.opacity < 1; }), 0);
    // Surfaces: bands in palette colours, contour lines, a floor map, a colour scale, smoothing.
    Scene legacy = sceneOf(k3DSurface, {}), bands = sceneOf(k3DSurface, {{36, 1}, {38, 7}}), smooth = sceneOf(k3DSurface, {{37, 2}});
    CHECK(count(bands, [](const DrawOp& op) {
              return op.partType == kPartSeries && op.kind == DrawOp::Kind::Path && op.fill.color == ChartSpec::paletteColor(0, 1);
          }) > 0);
    CHECK(count(bands, [](const DrawOp& op) { return op.partType == kPartSeries && op.kind == DrawOp::Kind::Line; }) > 0);
    CHECK(count(bands, [](const DrawOp& op) { return op.partType == kPartPlot && op.partSpecifics == 3; }) > 10);
    CHECK(count(bands, [](const DrawOp& op) { return op.partType == kPartLegend && op.kind == DrawOp::Kind::Rect; }) >= 2);
    CHECK_EQ(count(legacy, [](const DrawOp& op) { return op.partType == kPartPlot && op.partSpecifics == 3; }), 1);
    CHECK(count(smooth, series) >= 16 * count(legacy, series));  // 4 x 4 cells, 2 triangles each
    // Value labels: one per column, by its column.
    Scene labelled = sceneOf(k3DColumn, {}, true);
    CHECK_EQ(count(labelled, [](const DrawOp& op) { return op.partType == kPartValueLabels; }), 12);
    CHECK_EQ(count(ortho, [](const DrawOp& op) { return op.partType == kPartValueLabels; }), 0);
}

// Tips on 3D charts: the hit test knows the category, and the tip shows the value.
TEST(tips_on_3d_columns) {
    EstimatingMeasurer m;
    Document d;
    ObjectId id = chart3D(d, k3DColumn, 4, 3);
    const Object& o = *d.find(id);
    Scene s;
    buildDocumentScene(d, s, m);
    int checked = 0;
    for (const auto& op : s.ops) {
        if (op.partType != kPartSeries || op.partSpecifics % 100 != 4) continue;
        // The middle of a top face: a front column may cover it, so compare with the last face drawn there.
        std::vector<Point> q = opPoints(op);
        Point c{(q[0].x + q[2].x) / 2, (q[0].y + q[2].y) / 2};
        const DrawOp* top = nullptr;
        for (const auto& other : s.ops)
            if (other.partType == kPartSeries && other.kind == DrawOp::Kind::Path && screenOverlap(opPoints(other), {c, {c.x + 0.1, c.y}, {c.x, c.y + 0.1}}) > 0)
                top = &other;
        int32_t pt = 0, ps = 0, category = -7;
        CHECK(hitTestChart(o, c, m, pt, ps, &category));
        CHECK(top != nullptr);
        if (!top) continue;
        CHECK_EQ(pt, kPartSeries);
        // The face reported is the topmost one there, or a later one whose outline passes within
        // the hit tolerance (3 points); either way its series and category belong together.
        bool found = false;
        for (const auto& other : s.ops)
            if (other.partType == kPartSeries && other.partSpecifics == ps && other.category == category &&
                screenOverlap(opPoints(other), {{c.x - 3, c.y - 3}, {c.x + 3, c.y - 3}, {c.x + 3, c.y + 3}, {c.x - 3, c.y + 3}}) > 0)
                found = true;
        CHECK(found);
        if (ps == top->partSpecifics && category == top->category) ++checked;
    }
    CHECK(checked >= 8);
    // "Series, Category: value", per the tips' contents (0 value, 1 percentage, 2 both).
    ChartSpec c = *o.chart;
    CHECK_EQ(chartTipText(c, 1, 2), std::string("S2, C3: ") + formatNumber(c.data.value(1, 2), ""));
    c.tips.contents = 1;
    CHECK(chartTipText(c, 0, 0).find('%') != std::string::npos);
    CHECK_EQ(chartTipText(c, 0, -1), std::string("S1"));
}

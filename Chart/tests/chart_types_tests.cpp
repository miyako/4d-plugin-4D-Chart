// The extension chart types (docs/chart-extensions.md, docs/PLAN-CHART-TYPES.md phases 4-5):
// data conventions and their errors, layout geometry, and PNG renders of every type and option.
#include "test.h"

#include "core/Api.h"
#include "core/Scene.h"
#include "render/SkiaRenderer.h"

#include <algorithm>
#include <fstream>

using namespace ct;

namespace {

// A chart of `series` series over values.size() / series categories (text categories C1...).
ObjectId typeChart(Document& d, int32_t type, std::vector<double> values, int series, int32_t& err) {
    ChartData data;
    for (size_t i = 0; i < values.size() / size_t(series); ++i) data.categories.push_back("C" + std::to_string(i + 1));
    for (int s = 0; s < series; ++s) data.series.push_back("S" + std::to_string(s + 1));
    data.values = std::move(values);
    ObjectId id = 0;
    err = api::chartFromData(d, type, 1, data, {}, id);
    return id;
}
ObjectId typeChart(Document& d, int32_t type, std::vector<double> values, int series = 1) {
    int32_t err;
    return typeChart(d, type, std::move(values), series, err);
}
std::vector<int32_t> options(std::initializer_list<std::pair<int, int32_t>> set, size_t size = 8) {
    std::vector<int32_t> codes(size, 0);
    for (auto [e, v] : set) codes[size_t(e - 1)] = v;
    return codes;
}
std::vector<DrawOp> ops(const Document& d, int32_t partType) {
    EstimatingMeasurer m;
    Scene s;
    buildDocumentScene(d, s, m);
    std::vector<DrawOp> out;
    for (const auto& op : s.ops)
        if (op.partType == partType) out.push_back(op);
    return out;
}
// Series shapes of the plot (part 8 with a +1 specifics), not legend keys.
std::vector<DrawOp> plotShapes(const Document& d) {
    std::vector<DrawOp> out;
    for (const auto& op : ops(d, kPartSeries))
        if (op.partSpecifics % 100 == 1) out.push_back(op);
    return out;
}
void savePNG(const Document& doc, const std::string& name) {
    Scene scene;
    buildDocumentScene(doc, scene, sharedMeasurer());
    std::vector<uint8_t> png;
    CHECK(exportScene(scene, {0, 0, 600, 420}, ExportFormat::PNG, {2.0}, "", png));
    std::ofstream("export-" + name + ".png", std::ios::binary)
        .write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
}

}  // namespace

TEST(new_types_data_conventions) {
    Document d;
    int32_t err;
    // Bubble: pairs of series; an odd count is error 29.
    typeChart(d, kBubble, {1, 2, 3, 4, 5, 6}, 3, err);
    CHECK_EQ(err, int32_t(kErrFewSeries));
    typeChart(d, kBubble, {1, 2, 3, 4}, 2, err);
    CHECK_EQ(err, kOK);
    // Waterfall: one series.
    typeChart(d, kWaterfall, {1, 2, 3, 4}, 2, err);
    CHECK_EQ(err, int32_t(kErrManySeries));
    // Stock: 2 to 4 series.
    typeChart(d, kStock, {1, 2}, 1, err);
    CHECK_EQ(err, int32_t(kErrFewSeries));
    typeChart(d, kStock, {1, 2, 3, 4, 5}, 5, err);
    CHECK_EQ(err, int32_t(kErrManySeries));
    for (int n = 2; n <= 4; ++n) {
        typeChart(d, kStock, std::vector<double>(size_t(n), 1.0), n, err);
        CHECK_EQ(err, kOK);
    }
    // Unknown types stay error 31.
    typeChart(d, 15, {1, 2}, 1, err);
    CHECK_EQ(err, int32_t(kErrChartType));
    typeChart(d, 99, {1, 2}, 1, err);
    CHECK_EQ(err, int32_t(kErrChartType));
    // CT SET CHART TYPE checks the data too, and leaves the chart unchanged on error.
    Document c;
    ObjectId id = typeChart(c, kColumn, {1, 2, 3, 4, 5, 6}, 3);
    CHECK_EQ(api::changeChartType(c, id, kBubble), int32_t(kErrFewSeries));
    CHECK_EQ(api::changeChartType(c, id, kWaterfall), int32_t(kErrManySeries));
    CHECK_EQ(c.objects[0].chart->type, int32_t(kColumn));
    CHECK_EQ(api::changeChartType(c, id, kStock), kOK);
    CHECK_EQ(c.objects[0].chart->type, int32_t(kStock));
    // Type options out of range: 52, nothing changed.
    ChartSpec& s = *c.objects[0].chart;
    CHECK(s.optionsForGet() == (std::vector<int32_t>{0}));
    CHECK_EQ(s.setOptions({3}), int32_t(kErrNoAttribute));
    CHECK_EQ(s.setOptions({2}), kOK);
    CHECK(s.optionsForGet() == (std::vector<int32_t>{2}));
    Document b;
    typeChart(b, kBubble, {1, 2, 3, 4}, 2);
    CHECK(b.objects[0].chart->optionsForGet() == (std::vector<int32_t>{15, 0}));
    CHECK_EQ(b.objects[0].chart->setOptions({0, 0}), int32_t(kErrNoAttribute));
    CHECK_EQ(b.objects[0].chart->setOptions({101, 0}), int32_t(kErrNoAttribute));
    CHECK_EQ(b.objects[0].chart->setOptions({20, 2}), int32_t(kErrNoAttribute));
    CHECK_EQ(b.objects[0].chart->setOptions({20, 1}), kOK);
    Document w;
    typeChart(w, kWaterfall, {1, 2});
    CHECK(w.objects[0].chart->optionsForGet() == (std::vector<int32_t>{0, 1, 30}));
    CHECK_EQ(w.objects[0].chart->setOptions({0, 1, 101}), int32_t(kErrNoAttribute));
    CHECK_EQ(w.objects[0].chart->setOptions({2, 1, 30}), int32_t(kErrNoAttribute));
    // The extension block still follows a type option array.
    CHECK_EQ(w.objects[0].chart->setOptions(options({{2, 0}, {28, 4}}, 32)), kOK);
    CHECK_EQ(w.objects[0].chart->optionsForGet().size(), size_t(40));
    // Waterfall and stock have their colour styles from the start.
    CHECK_EQ(w.objects[0].chart->series.size(), size_t(3));
}

TEST(new_types_menu_commands) {
    api::Area area;
    area.offscreen = false;
    Document& d = area.doc;
    ObjectId id = typeChart(d, kColumn, {1, 2, 3, 4, 5, 6}, 3);
    d.select(id, 1);
    // Three series: no bubble (pairs) and no waterfall (one series); stock fits.
    CHECK(!api::menuStatus(area, 12009).available);
    CHECK(!api::menuStatus(area, 12010).available);
    CHECK(api::menuStatus(area, 12011).available);
    CHECK_EQ(api::doCommand(area, 12011), kOK);
    CHECK_EQ(d.objects[0].chart->type, int32_t(kStock));
    CHECK(api::menuStatus(area, 12011).checked);
    CHECK(!api::menuStatus(area, 12015).available);
}

TEST(waterfall_bars_continue) {
    Document d;
    typeChart(d, kWaterfall, {10, -4, 6});
    auto bars = plotShapes(d);
    CHECK_EQ(bars.size(), size_t(4));  // three steps and the total
    if (bars.size() != 4) return;
    CHECK_EQ(bars[0].partSpecifics, 101);  // increase
    CHECK_EQ(bars[1].partSpecifics, 201);  // decrease
    CHECK_EQ(bars[2].partSpecifics, 101);
    CHECK_EQ(bars[3].partSpecifics, 301);  // total
    // Levels 0 -> 10 -> 6 -> 12; each bar starts where the previous one ended.
    CHECK_NEAR(bars[0].rect.t, bars[1].rect.t, 1e-9);  // 10
    CHECK_NEAR(bars[1].rect.b, bars[2].rect.b, 1e-9);  // 6
    CHECK_NEAR(bars[2].rect.t, bars[3].rect.t, 1e-9);  // 12
    CHECK_NEAR(bars[3].rect.b, bars[0].rect.b, 1e-9);  // the total from 0
    // Connectors (part 11) at those levels, from one bar's edge to the next one's.
    auto lines = ops(d, kPartConnector);
    CHECK_EQ(lines.size(), size_t(3));
    if (lines.size() == 3) {
        CHECK_NEAR(lines[0].a.y, bars[0].rect.t, 1e-9);
        CHECK_NEAR(lines[1].a.y, bars[1].rect.b, 1e-9);
        CHECK_NEAR(lines[2].a.y, bars[2].rect.t, 1e-9);
        CHECK_NEAR(lines[0].a.x, bars[0].rect.r, 1e-9);
        CHECK_NEAR(lines[0].b.x, bars[1].rect.l, 1e-9);
    }
    // No total bar (option 2 = 0), horizontal (option 1 = 1): bars run along x.
    CHECK_EQ(d.objects[0].chart->setOptions({1, 0, 0}), kOK);
    bars = plotShapes(d);
    CHECK_EQ(bars.size(), size_t(3));
    if (bars.size() == 3) {
        CHECK_NEAR(bars[0].rect.r, bars[1].rect.r, 1e-9);
        CHECK_NEAR(bars[1].rect.l, bars[2].rect.l, 1e-9);
        CHECK_NEAR(bars[0].rect.t, bars[1].rect.b, 1e-9);  // gap 0: adjacent slots touch (first at the bottom)
    }
    // Part 11 takes the line attributes and is saved only when changed.
    api::PartStyles ps;
    CHECK_EQ(api::partStyles(*d.objects[0].chart, kPartConnector, 0, ps), kOK);
    CHECK(ps.line != nullptr);
    CHECK(d.serialize().find("connectorLine") == std::string::npos);
    ps.line->color = makeColor(0xFF, 0, 0);
    CHECK(d.serialize().find("connectorLine") != std::string::npos);
    Document back;
    CHECK_EQ(back.deserialize(d.serialize()), kOK);
    CHECK_EQ(back.objects[0].chart->connectorLine.color, makeColor(0xFF, 0, 0));
    // The connectors are hit-tested as part 11 (vertical, with gaps between the bars).
    CHECK_EQ(d.objects[0].chart->setOptions({0, 1, 30}), kOK);
    EstimatingMeasurer m;
    auto again = ops(d, kPartConnector);
    int32_t pt = 0, ps2 = 0;
    if (!again.empty()) {
        Point mid{(again[0].a.x + again[0].b.x) / 2, again[0].a.y};
        CHECK(hitTestChart(d.objects[0], mid, m, pt, ps2));
        CHECK_EQ(pt, int32_t(kPartConnector));
    }
}

TEST(bubble_sizes_are_area_proportional) {
    Document d;
    // Y series then size series: sizes 1, 4, 9 and -4.
    typeChart(d, kBubble, {10, 20, 30, 40, 1, 4, 9, -4}, 2);
    auto bubbles = plotShapes(d);
    CHECK_EQ(bubbles.size(), size_t(3));  // negative hidden by default
    EstimatingMeasurer m;
    Rect plot = chartPlotRect(d.objects[0], m);
    double maxD = 0.15 * std::min(plot.width(), plot.height());
    std::vector<double> diameters;
    for (const auto& b : bubbles) {
        CHECK(b.kind == DrawOp::Kind::Oval);
        diameters.push_back(b.rect.width());
    }
    std::sort(diameters.begin(), diameters.end());
    if (diameters.size() == 3) {
        CHECK_NEAR(diameters[2], maxD, 1e-9);           // the largest takes option 1
        CHECK_NEAR(diameters[1] / diameters[0], 2, 1e-9);  // area 4 : 1 -> diameter 2 : 1
        CHECK_NEAR(diameters[2] / diameters[0], 3, 1e-9);
    }
    CHECK(bubbles.front().rect.width() >= bubbles.back().rect.width());  // largest drawn first
    // Negative sizes as hollow bubbles; option 1 sets the largest diameter.
    CHECK_EQ(d.objects[0].chart->setOptions({30, 1}), kOK);
    bubbles = plotShapes(d);
    CHECK_EQ(bubbles.size(), size_t(4));
    int hollow = 0;
    double largest = 0;
    for (const auto& b : bubbles) {
        if (!b.hasFill) ++hollow;
        largest = std::max(largest, b.rect.width());
    }
    CHECK_EQ(hollow, 1);
    CHECK_NEAR(largest, 0.30 * std::min(plot.width(), plot.height()), 1e-9);
    // One legend item per pair, named by its Y series.
    int legendKeys = 0;
    for (const auto& op : ops(d, kPartSeries))
        if (op.partSpecifics % 100 == 0) ++legendKeys;
    CHECK_EQ(legendKeys, 1);
}

TEST(stock_styles) {
    // Open, high, low, close over three days: up, down, up.
    std::vector<double> ohlc{10, 12, 11,  14, 13, 15,  9, 10, 10,  12, 10, 14};
    Document d;
    typeChart(d, kStock, ohlc, 4);
    auto count = [&](DrawOp::Kind kind, int32_t spec) {
        int n = 0;
        for (const auto& op : plotShapes(d))
            if (op.kind == kind && (spec == 0 || op.partSpecifics == spec)) ++n;
        return n;
    };
    // Candlestick: a wick and a body per day; day 2 is down (close 10 < open 12).
    CHECK_EQ(count(DrawOp::Kind::Line, 0), 3);
    CHECK_EQ(count(DrawOp::Kind::Rect, 0), 3);
    CHECK_EQ(count(DrawOp::Kind::Rect, 201), 1);
    // Bars: high-low plus open and close ticks.
    CHECK_EQ(d.objects[0].chart->setOptions({1}), kOK);
    CHECK_EQ(count(DrawOp::Kind::Line, 0), 9);
    CHECK_EQ(count(DrawOp::Kind::Rect, 0), 0);
    // High-low lines only.
    CHECK_EQ(d.objects[0].chart->setOptions({2}), kOK);
    CHECK_EQ(count(DrawOp::Kind::Line, 0), 3);
    // High, low, close: candlestick needs an open, so it draws bars with a close tick; up or down
    // against the previous close (14, 13, 15: up, down, up).
    Document h;
    typeChart(h, kStock, {16, 15, 17,  12, 11, 13,  14, 13, 15}, 3);
    int down = 0, lines = 0;
    for (const auto& op : plotShapes(h)) {
        ++lines;
        if (op.partSpecifics == 201) ++down;
    }
    CHECK_EQ(lines, 6);
    CHECK_EQ(down, 2);
    // The value axis covers the lows and highs, not 0.
    std::vector<std::string> labels;
    for (const auto& op : ops(h, kPartLabel))
        if (op.partSpecifics == 2) labels.push_back(op.text);
    CHECK(!labels.empty() && std::stod(labels.front()) > 0);
}

TEST(render_new_types_to_png) {
    auto doc = [](int32_t type, std::vector<std::string> cats, std::vector<std::string> series, std::vector<double> values) {
        Document d;
        ChartData data;
        data.categories = std::move(cats);
        data.series = std::move(series);
        data.values = std::move(values);
        ObjectId id;
        CHECK_EQ(api::chartFromData(d, type, 1, data, {}, id), kOK);
        d.objects[0].chart->axes[2].majorGrid = true;
        return d;
    };
    // Bubble: two pairs over numeric-looking categories.
    Document bubble = doc(kBubble, {"1", "2", "3", "4", "5"}, {"North", "North size", "South", "South size"},
                          {12, 18, 9, 22, 15, 30, 80, 20, 50, 10, 8, 11, 16, 9, 20, 40, 25, -30, 60, 15});
    bubble.objects[0].chart->data.categoryKind = ChartData::Kind::Number;
    bubble.objects[0].chart->data.categoryValues = {1, 2, 3, 4, 5};
    savePNG(bubble, "bubble");
    bubble.objects[0].chart->setOptions({25, 1});
    bubble.objects[0].chart->values.position = 1;
    savePNG(bubble, "bubble-hollow");
    // Waterfall: vertical with a total, horizontal without, value labels, rounded corners.
    Document fall = doc(kWaterfall, {"Start", "Sales", "Returns", "Costs", "Tax", "Other"}, {"Profit"},
                        {120, 80, -25, -60, -18, 12});
    fall.objects[0].chart->values.position = 1;
    savePNG(fall, "waterfall");
    fall.objects[0].chart->setOptions(options({{1, 1}, {2, 0}, {3, 10}, {28, 4}}, 32));
    savePNG(fall, "waterfall-horizontal");
    // Stock: the three styles.
    Document stock = doc(kStock, {"Mon", "Tue", "Wed", "Thu", "Fri", "Mon", "Tue"}, {"Open", "High", "Low", "Close"},
                         {100, 104, 103, 99, 101, 106, 104,  106, 107, 105, 103, 108, 109, 108,
                          98, 101, 97, 96, 99, 103, 100,  104, 102, 99, 101, 107, 105, 106});
    savePNG(stock, "stock-candlestick");
    stock.objects[0].chart->setOptions({1});
    savePNG(stock, "stock-ohlc");
    stock.objects[0].chart->setOptions({2});
    savePNG(stock, "stock-highlow");
}

// Product images for the brochure, rendered by the plugin's own libraries: the chart core
// (the CT command semantics), the Skia renderer and exporter, and the Dear ImGui editor.
// Nothing here is drawn by hand: each image is a chart document or an editor frame.
//
//   brochure_shots <output folder> [en|ja|fr|de|es]
//
// Writes, for one language (default en): gallery-*.png (charts exported as the plugin exports
// them, at 3x, with titles and data labels in that language), editor-*.png (frames of the
// interactive area at 2x, its interface in that language) and panel-*.png (an open panel,
// cropped to the panel).
#include "core/Api.h"
#include "core/Color.h"
#include "core/Scene.h"
#include "core/Strings.h"
#include "render/SkiaRenderer.h"
#include "ui/Editor.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

using namespace ct;

namespace {

std::string outDir;

// ------------------------------------------------------------------------------------------
// The sample data's words, per language. Numbers are the same in every edition.

struct Words {
    const char* code;
    int32_t language;  // i18n code of the editor's interface
    const char* comboTitle;
    std::vector<std::string> months, comboSeries;
    const char* lineTitle;
    const char* week;  // prefix of W1, W2...
    std::vector<std::string> lineSeries;
    const char* donutTitle;
    std::vector<std::string> regions4;
    const char* areaTitle;
    const char* quarter;
    std::vector<std::string> areaSeries;
    const char* scatterTitle;
    std::vector<std::string> scatterSeries;
    const char* polarTitle;
    std::vector<std::string> polarCategories, polarSeries;
    const char* column3D;
    const char* surface3D;
    const char* area3D;
    const char* spike3D;
    std::vector<std::string> regions5;
    const char* editorTitle;
    const char* note;
    const char* noteFirst;   // highlighted parts of the note
    const char* noteSecond;
    std::vector<std::string> tables;  // Sales, Customers
    std::vector<std::string> salesFields, customerFields;
};

const std::vector<Words> kWords = {
    {"en", i18n::kEnglish, "Revenue by channel, with margin",
     {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"},
     {"Online", "Stores", "Margin %"},
     "Weekly active users, with trend", "W", {"Desktop", "Mobile"},
     "Revenue by region", {"Americas", "Europe", "Asia Pacific", "Other"},
     "Storage used (TB)", "Q", {"Archive", "Live"},
     "Response time by load", {"Server A", "Server B"},
     "Product scores", {"Speed", "Quality", "Support", "Price", "Features", "Docs"}, {"Team A", "Team B"},
     "3D column", "3D surface", "3D area", "3D spike",
     {"North", "South", "East", "West", "Central"},
     "Sales 2026", "Online sales grew 119% this year; stores 80%.", "119%", "80%",
     {"Sales", "Customers"}, {"Region", "Month", "Amount", "Units"}, {"Name", "City"}},
    {"ja", i18n::kJapanese, "チャネル別の売上と利益率",
     {"1月", "2月", "3月", "4月", "5月", "6月", "7月", "8月", "9月", "10月", "11月", "12月"},
     {"オンライン", "店舗", "利益率 %"},
     "週間アクティブユーザーと傾向線", "W", {"デスクトップ", "モバイル"},
     "地域別の売上", {"南北アメリカ", "ヨーロッパ", "アジア太平洋", "その他"},
     "使用ストレージ (TB)", "Q", {"アーカイブ", "稼働中"},
     "負荷と応答時間", {"サーバー A", "サーバー B"},
     "製品の評価", {"速度", "品質", "サポート", "価格", "機能", "文書"}, {"チーム A", "チーム B"},
     "3D 縦棒", "3D 曲面", "3D 面", "3D スパイク",
     {"北部", "南部", "東部", "西部", "中部"},
     "売上 2026", "今年のオンライン売上は 119% 増、店舗は 80% 増。", "119%", "80%",
     {"売上", "顧客"}, {"地域", "月", "金額", "数量"}, {"氏名", "都市"}},
    {"fr", i18n::kFrench, "Chiffre d'affaires par canal, avec marge",
     {"janv.", "févr.", "mars", "avr.", "mai", "juin", "juil.", "août", "sept.", "oct.", "nov.", "déc."},
     {"En ligne", "Magasins", "Marge %"},
     "Utilisateurs actifs par semaine, avec tendance", "S", {"Ordinateur", "Mobile"},
     "Chiffre d'affaires par région", {"Amériques", "Europe", "Asie-Pacifique", "Autres"},
     "Stockage utilisé (To)", "T", {"Archives", "Actif"},
     "Temps de réponse selon la charge", {"Serveur A", "Serveur B"},
     "Notes des produits", {"Vitesse", "Qualité", "Support", "Prix", "Fonctions", "Docs"}, {"Équipe A", "Équipe B"},
     "Barres 3D", "Surface 3D", "Aires 3D", "Pointes 3D",
     {"Nord", "Sud", "Est", "Ouest", "Centre"},
     "Ventes 2026", "Les ventes en ligne ont progressé de 119 % cette année, les magasins de 80 %.",
     "119 %", "80 %",
     {"Ventes", "Clients"}, {"Région", "Mois", "Montant", "Unités"}, {"Nom", "Ville"}},
    {"de", i18n::kGerman, "Umsatz nach Kanal, mit Marge",
     {"Jan", "Feb", "Mär", "Apr", "Mai", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"},
     {"Online", "Filialen", "Marge %"},
     "Wöchentlich aktive Nutzer, mit Trend", "KW", {"Desktop", "Mobil"},
     "Umsatz nach Region", {"Amerika", "Europa", "Asien-Pazifik", "Sonstige"},
     "Belegter Speicher (TB)", "Q", {"Archiv", "Aktiv"},
     "Antwortzeit nach Last", {"Server A", "Server B"},
     "Produktbewertung", {"Tempo", "Qualität", "Support", "Preis", "Funktionen", "Doku"}, {"Team A", "Team B"},
     "3D-Säulen", "3D-Oberfläche", "3D-Fläche", "3D-Spitzen",
     {"Nord", "Süd", "Ost", "West", "Mitte"},
     "Umsatz 2026", "Online-Umsatz in diesem Jahr +119 %, Filialen +80 %.", "+119 %", "+80 %",
     {"Umsatz", "Kunden"}, {"Region", "Monat", "Betrag", "Stück"}, {"Name", "Ort"}},
    {"es", i18n::kSpanish, "Ingresos por canal, con margen",
     {"ene", "feb", "mar", "abr", "may", "jun", "jul", "ago", "sep", "oct", "nov", "dic"},
     {"En línea", "Tiendas", "Margen %"},
     "Usuarios activos por semana, con tendencia", "S", {"Escritorio", "Móvil"},
     "Ingresos por región", {"América", "Europa", "Asia-Pacífico", "Otros"},
     "Almacenamiento usado (TB)", "T", {"Archivo", "Activo"},
     "Tiempo de respuesta según la carga", {"Servidor A", "Servidor B"},
     "Puntuaciones del producto", {"Velocidad", "Calidad", "Soporte", "Precio", "Funciones", "Docs"},
     {"Equipo A", "Equipo B"},
     "Columnas 3D", "Superficie 3D", "Áreas 3D", "Picos 3D",
     {"Norte", "Sur", "Este", "Oeste", "Centro"},
     "Ventas 2026", "Las ventas en línea crecieron un 119 % este año; las tiendas, un 80 %.", "119 %", "80 %",
     {"Ventas", "Clientes"}, {"Región", "Mes", "Importe", "Unidades"}, {"Nombre", "Ciudad"}},
};

const Words* W = &kWords[0];

// ------------------------------------------------------------------------------------------

// The brochure palette, applied as CT SET CHART FILL ATTRIBUTES would.
const Color kNavy = makeColor(0x1B, 0x2A, 0x4A);
const Color kBlue = makeColor(0x25, 0x63, 0xEB);
const Color kTeal = makeColor(0x0E, 0xA5, 0xA4);
const Color kAmber = makeColor(0xF5, 0x9E, 0x0B);
const Color kCoral = makeColor(0xEF, 0x6F, 0x51);
const Color kViolet = makeColor(0x7C, 0x5C, 0xE6);
const Color kInk = makeColor(0x33, 0x3D, 0x4F);
const Color kGrid = makeColor(0xE2, 0xE6, 0xEE);
const std::vector<Color> kPalette = {kBlue, kTeal, kAmber, kCoral, kViolet, kNavy};

void write(const std::string& name, const std::vector<uint8_t>& bytes) {
    std::string path = outDir + "/" + name;
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    std::printf("%s\n", path.c_str());
}

int32_t font(const char* name) { return FontTable::shared().number(name); }

// Characters (code points) before a byte offset of UTF-8 text: style runs count characters.
int32_t characters(const std::string& s, size_t bytes) {
    int32_t n = 0;
    for (size_t i = 0; i < bytes && i < s.size(); ++i)
        if ((uint8_t(s[i]) & 0xC0) != 0x80) ++n;
    return n;
}

ChartSpec& makeChart(Document& doc, int32_t type, const ChartData& data, Rect bounds, ObjectId* id = nullptr) {
    ObjectId chart = 0;
    if (api::chartFromData(doc, type, 1, data, {}, chart) != 0) std::fprintf(stderr, "chart type %d failed\n", type);
    Object* o = doc.find(chart);
    o->bounds = bounds;
    ChartSpec& c = *o->chart;
    c.ensureSeriesStyles();
    for (size_t i = 0; i < c.series.size(); ++i) {
        Color col = kPalette[i % kPalette.size()];
        c.series[i].fill = {kPatternSolid, col};
        c.series[i].line = {kPatternSolid, col, 2.0};
        c.series[i].trend = SeriesStyle::defaultTrend(col);
    }
    TextStyle label{font("Helvetica"), 10, kStylePlain, kInk, kJustCenter};
    for (auto& a : c.axes) {
        a.labelText = label;
        a.line = {kPatternSolid, makeColor(0xA0, 0xA8, 0xB8), 0.75};
        a.majorGridLine = {kPatternSolid, kGrid, 0.75};
        a.titleText = {font("Helvetica"), 11, kStyleBold, kInk, kJustCenter};
    }
    c.legend.text = {font("Helvetica"), 10, kStylePlain, kInk, kJustLeft};
    if (id) *id = chart;
    return c;
}

void setOption(ChartSpec& c, size_t element, int32_t value) {
    std::vector<int32_t> o = c.optionsForGet();
    if (o.size() < 40) o.resize(40, 0);
    o[element - 1] = value;
    if (c.setOptions(o) != 0) std::fprintf(stderr, "option %zu = %d refused\n", element, value);
}

void title(Document& doc, Rect r, const std::string& text, int32_t size = 15) {
    ObjectId t = 0;
    api::drawText(doc, r, text, t);
    doc.find(t)->text = {font("Helvetica"), size, kStyleBold, kNavy, kJustLeft};
}

void exportPNG(const Document& doc, const std::string& name, double scale = 3.0) {
    Scene scene;
    buildDocumentScene(doc, scene, sharedMeasurer());
    std::vector<uint8_t> png;
    ExportOptions options;
    options.scale = scale;
    if (!exportScene(scene, {0, 0, doc.settings.width, doc.settings.height}, ExportFormat::PNG, options,
                     doc.serialize(), png))
        std::fprintf(stderr, "export %s failed\n", name.c_str());
    write(name, png);
}

ChartData salesData() {
    ChartData d;
    d.categories = W->months;
    d.series = W->comboSeries;
    d.values = {42, 48, 51, 55, 61, 58, 66, 70, 68, 74, 81, 92,
                35, 33, 38, 40, 39, 44, 46, 43, 47, 50, 55, 63,
                18, 19, 21, 22, 24, 23, 25, 27, 26, 28, 30, 31};
    return d;
}

// ------------------------------------------------------------------------------------------
// Gallery

void galleryCombo() {
    Document doc;
    doc.settings.width = 640, doc.settings.height = 380;
    title(doc, {24, 14, 600, 40}, W->comboTitle);
    ChartSpec& c = makeChart(doc, kColumn, salesData(), {16, 44, 624, 368});
    setOption(c, 28, 4);           // rounded columns
    setOption(c, 30, 0b100);       // the third series on the second values axis
    setOption(c, 31, 0b100);       // ... drawn as a line over the bars
    setOption(c, 23, 1);           // smooth line
    setOption(c, 24, 2);           // circle markers
    c.series[0].fill.pattern = kPatternGradientVertical;
    c.series[1].fill.pattern = kPatternGradientVertical;
    c.series[2].line = {kPatternSolid, kCoral, 2.5};
    c.series[2].fill = {kPatternSolid, kCoral};
    c.axes[2].majorGrid = true;
    c.axes[3].majorGrid = false;
    c.legend.location = 2;
    exportPNG(doc, "gallery-combo.png");
}

void galleryLine() {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, W->lineTitle);
    ChartData d;
    for (int i = 1; i <= 16; ++i) d.categories.push_back(W->week + std::to_string(i));
    d.series = W->lineSeries;
    d.values = {12, 14, 13, 17, 16, 19, 18, 22, 21, 24, 23, 27, 26, 28, 31, 30,
                6, 7, 9, 8, 11, 12, 14, 13, 16, 18, 17, 20, 22, 21, 24, 27};
    ChartSpec& c = makeChart(doc, kLine, d, {12, 40, 468, 330});
    setOption(c, 23, 1);  // smooth
    setOption(c, 24, 1);  // no markers
    setOption(c, 25, 1);  // linear trend line per series
    c.series[0].line.width = 2.5;
    c.series[1].line.width = 2.5;
    c.axes[2].majorGrid = true;
    c.axes[0].labelFrequency = 3;
    exportPNG(doc, "gallery-line.png");
}

void galleryDonut() {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, W->donutTitle);
    ChartData d;
    d.categories = W->regions4;
    d.series = {"2026"};
    d.values = {46, 14, 31, 9};
    ChartSpec& c = makeChart(doc, kPie, d, {12, 40, 468, 330});
    setOption(c, 27, 55);  // donut hole
    setOption(c, 29, 1);   // leader lines
    c.values.display = 1;
    exportPNG(doc, "gallery-donut.png");
}

void gallery3D(int32_t type, const std::string& name, const std::string& heading) {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, heading);
    ChartData d;
    d.categories = W->regions5;
    d.series = {"2024", "2025", "2026"};
    d.values = {12, 20, 15, 26, 18, 16, 24, 19, 30, 22, 21, 29, 24, 35, 27};
    ChartSpec& c = makeChart(doc, type, d, {8, 40, 472, 336});
    c.axes[2].majorGrid = true;
    c.wallFills = {FillStyle{kPatternSolid, makeColor(0xF3, 0xF5, 0xF9)},
                   FillStyle{kPatternSolid, makeColor(0xE9, 0xED, 0xF4)},
                   FillStyle{kPatternSolid, makeColor(0xDD, 0xE3, 0xEC)}};
    exportPNG(doc, name);
}

void galleryPolar() {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, W->polarTitle);
    ChartData d;
    d.categories = W->polarCategories;
    d.series = W->polarSeries;
    d.values = {8, 7, 9, 6, 8, 7, 6, 9, 7, 8, 6, 9};
    makeChart(doc, kPolar, d, {12, 40, 468, 330});
    exportPNG(doc, "gallery-polar.png");
}

void galleryArea() {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, W->areaTitle);
    ChartData d;
    for (int i = 1; i <= 8; ++i) d.categories.push_back(W->quarter + std::to_string(i));
    d.series = W->areaSeries;
    d.values = {8, 10, 13, 15, 19, 22, 27, 31, 4, 5, 7, 6, 9, 11, 10, 13};
    ChartSpec& c = makeChart(doc, kArea, d, {12, 40, 468, 330});
    setOption(c, 23, 1);
    c.series[0].fill.pattern = kPatternGradientVertical;
    c.series[1].fill.pattern = kPatternGradientVertical;
    c.axes[2].majorGrid = true;
    exportPNG(doc, "gallery-area.png");
}

void galleryScatter() {
    Document doc;
    doc.settings.width = 480, doc.settings.height = 340;
    title(doc, {20, 12, 460, 36}, W->scatterTitle);
    ChartData d;
    d.categories = {"10", "20", "30", "40", "50", "60", "70", "80", "90", "100"};
    d.series = W->scatterSeries;
    d.values = {12, 14, 15, 19, 22, 27, 31, 38, 45, 55, 10, 11, 13, 14, 16, 18, 21, 23, 27, 30};
    ChartSpec& c = makeChart(doc, kScatter, d, {12, 40, 468, 330});
    setOption(c, 24, 2);
    setOption(c, 25, 1);
    c.axes[2].majorGrid = true;
    exportPNG(doc, "gallery-scatter.png");
}

// ------------------------------------------------------------------------------------------
// The interactive area

struct Frame {
    int32_t id;
    std::shared_ptr<api::Area> area;
};

Frame newArea(int32_t language) {
    int32_t id = api::Registry::shared().create(false);
    auto area = api::Registry::shared().get(id);
    area->doc.settings.areaProperties[i18n::kLanguageProperty] = language;
    return {id, area};
}

constexpr double kViewW = 720, kViewH = 560, kScale = 2;
constexpr int kPixW = int(kViewW * kScale), kPixH = int(kViewH * kScale);

std::vector<uint8_t> frame(ui::Editor& editor, bool dark = false) {
    editor.setViewport(kViewW, kViewH, kScale);
    editor.setDarkMode(dark);
    std::vector<uint8_t> pixels(size_t(kPixW) * kPixH * 4);
    for (int i = 0; i < 4; ++i) editor.render(pixels.data(), kPixW, kPixH, size_t(kPixW) * 4);
    return pixels;
}

void savePixels(const std::vector<uint8_t>& pixels, int x, int y, int w, int h, const std::string& name) {
    std::vector<uint8_t> png;
    encodePNG(pixels.data() + (size_t(y) * kPixW + x) * 4, w, h, size_t(kPixW) * 4, png);
    write(name, png);
}

// An open panel dims the rest of the area: the panel is where the frame is not the dimmed
// frame without it. Saves the panel with a margin.
void savePanel(const std::vector<uint8_t>& base, const std::vector<uint8_t>& open, const std::string& name) {
    int l = kPixW, t = kPixH, r = -1, b = -1;
    for (int y = 0; y < kPixH; ++y)
        for (int x = 0; x < kPixW; ++x) {
            const uint8_t* p = &base[(size_t(y) * kPixW + x) * 4];
            const uint8_t* q = &open[(size_t(y) * kPixW + x) * 4];
            int diff = 0;
            for (int c = 0; c < 3; ++c) diff = std::max(diff, std::abs(int(p[c]) * 244 / 255 - int(q[c])));
            if (diff > 6) l = std::min(l, x), t = std::min(t, y), r = std::max(r, x), b = std::max(b, y);
        }
    if (r < 0) {
        std::fprintf(stderr, "%s: no panel found\n", name.c_str());
        return;
    }
    const int m = 2;
    l = std::max(0, l - m), t = std::max(0, t - m), r = std::min(kPixW - 1, r + m), b = std::min(kPixH - 1, b + m);
    savePixels(open, l, t, r - l + 1, b - t + 1, name);
}

// A document like the ones a user builds in the area: a chart and a title.
ObjectId editorDocument(Document& d) {
    d.settings.width = 900, d.settings.height = 700;
    ChartData data = salesData();
    data.series.resize(2);
    data.values.resize(24);
    ObjectId chart = 0;
    ChartSpec& c = makeChart(d, kColumn, data, {40, 70, 600, 420}, &chart);
    setOption(c, 28, 3);
    c.series[0].fill.pattern = kPatternGradientVertical;
    c.series[1].fill.pattern = kPatternGradientVertical;
    c.axes[2].majorGrid = true;
    title(d, {40, 24, 600, 56}, W->editorTitle, 20);
    return chart;
}

void editorMain() {
    Frame f = newArea(W->language);
    Document& d = f.area->doc;
    ObjectId chart = editorDocument(d);
    d.settings.display[9] = 1;  // rulers
    // A note with per-character styles.
    ObjectId note = 0;
    std::string text = W->note;
    api::drawText(d, {40, 440, 600, 500}, text, note);
    Object* n = d.find(note);
    TextStyle plain{font("Helvetica"), 13, kStylePlain, kInk, kJustLeft};
    n->text = plain;
    auto run = [&](const char* part, Color color) {
        size_t at = text.find(part);
        StyleRun s;
        s.start = characters(text, at);
        s.length = characters(part, std::string(part).size());
        s.style = {font("Helvetica"), 13, kStyleBold, color, kJustLeft};
        return s;
    };
    n->runs = {run(W->noteFirst, kBlue), run(W->noteSecond, kTeal)};
    api::select(d, chart, 1);
    ui::Editor editor(f.area);
    std::vector<uint8_t> light = frame(editor);
    savePixels(light, 0, 0, kPixW, kPixH, "editor-main.png");
    std::vector<uint8_t> dark = frame(editor, true);
    savePixels(dark, 0, 0, kPixW, 250, "editor-dark.png");  // the menu bar, tools and rulers
    api::Registry::shared().destroy(f.id);
}

void editorPanel(int32_t command, const std::string& name, int32_t language) {
    Frame f = newArea(language);
    Document& d = f.area->doc;
    ObjectId chart = editorDocument(d);
    api::select(d, chart, 1);
    ui::Editor editor(f.area);
    std::vector<uint8_t> base = frame(editor);
    if (!editor.openPanel(command)) std::fprintf(stderr, "panel %d unavailable\n", command);
    savePanel(base, frame(editor), name);
    editor.closePanel(false);
    api::Registry::shared().destroy(f.id);
}

void editorDatabase(int32_t command, const std::string& name) {
    api::setStructure({{1, W->tables[0], {{1, W->salesFields[0], 0}, {2, W->salesFields[1], 0},
                                          {3, W->salesFields[2], 1}, {4, W->salesFields[3], 9}}},
                       {2, W->tables[1], {{1, W->customerFields[0], 0}, {2, W->customerFields[1], 0}}}});
    Frame f = newArea(W->language);
    Document& d = f.area->doc;
    editorDocument(d);
    ui::Editor editor(f.area);
    std::vector<uint8_t> base = frame(editor);
    if (!editor.openPanel(command)) std::fprintf(stderr, "panel %d unavailable\n", command);
    if (command == 4002) {
        editor.panel().chartType = kColumn;
        editor.panel().categoryField = 2;
        editor.panel().valuesFields = {3};
    }
    savePanel(base, frame(editor), name);
    editor.closePanel(false);
    api::Registry::shared().destroy(f.id);
    api::setStructure({});
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: brochure_shots <output folder> [en|ja|fr|de|es]\n");
        return 2;
    }
    outDir = argv[1];
    if (argc > 2) {
        auto it = std::find_if(kWords.begin(), kWords.end(), [&](const Words& w) { return argv[2] == std::string(w.code); });
        if (it == kWords.end()) {
            std::fprintf(stderr, "unknown language %s\n", argv[2]);
            return 2;
        }
        W = &*it;
    }
    galleryCombo();
    galleryLine();
    galleryDonut();
    galleryArea();
    galleryScatter();
    galleryPolar();
    gallery3D(k3DColumn, "gallery-3d-column.png", W->column3D);
    gallery3D(k3DSurface, "gallery-3d-surface.png", W->surface3D);
    gallery3D(k3DArea, "gallery-3d-area.png", W->area3D);
    gallery3D(k3DSpike, "gallery-3d-spike.png", W->spike3D);
    editorMain();
    // The Options panel in this edition's language, and in a second one: Japanese in the
    // English edition, English in the others.
    editorPanel(4010, "panel-options.png", W->language);
    editorPanel(4010, "panel-options-alt.png", W->language == i18n::kEnglish ? i18n::kJapanese : i18n::kEnglish);
    editorDatabase(4002, "panel-newchart.png");
    editorDatabase(1010, "panel-printmerge.png");
    return 0;
}

#include "test.h"

#include "core/Api.h"
#include "render/SkiaRenderer.h"

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <thread>

using namespace ct;

static Document chartDocument(int32_t type) {
    Document doc;
    ChartData d;
    d.categories = {"North", "South", "East", "West"};
    d.series = {"2024", "2025"};
    d.values = {10, 20, 15, 30, 12, 25, 18, 22};
    ObjectId id;
    api::chartFromData(doc, type, 1, d, {}, id);
    ObjectId t;
    api::drawText(doc, {20, 410, 300, 440}, "Sales 売上 📈", t);
    return doc;
}

static bool startsWith(const std::vector<uint8_t>& b, const char* prefix) {
    size_t n = std::strlen(prefix);
    return b.size() >= n && std::memcmp(b.data(), prefix, n) == 0;
}

TEST(export_all_formats) {
    Document doc = chartDocument(2);
    Scene scene;
    buildDocumentScene(doc, scene, sharedMeasurer());
    Rect area{0, 0, doc.settings.width, 450};
    std::string embedded = doc.serialize();
    std::vector<uint8_t> png, jpg, pdf, svg;
    CHECK(exportScene(scene, area, ExportFormat::PNG, {}, embedded, png));
    CHECK(exportScene(scene, area, ExportFormat::JPEG, {}, embedded, jpg));
    CHECK(exportScene(scene, area, ExportFormat::PDF, {}, embedded, pdf));
    CHECK(exportScene(scene, area, ExportFormat::SVG, {}, embedded, svg));
    CHECK(startsWith(png, "\x89PNG"));
    CHECK(jpg.size() > 3 && jpg[0] == 0xFF && jpg[1] == 0xD8);
    CHECK(startsWith(pdf, "%PDF"));
    CHECK(std::string(svg.begin(), svg.end()).find("<svg") != std::string::npos);
    int32_t w, h;
    CHECK(imageDimensions(png, w, h));
    CHECK_EQ(w, int32_t(doc.settings.width));
    CHECK_EQ(h, 450);
    CHECK(imageDimensions(jpg, w, h));
    // Round trip of the embedded native document
    std::string back;
    CHECK(extractEmbeddedDocument(png, back));
    CHECK_EQ(back, embedded);
    CHECK(extractEmbeddedDocument(svg, back));
    CHECK_EQ(back, embedded);
    std::ofstream("export-column.png", std::ios::binary).write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
    std::ofstream("export-column.pdf", std::ios::binary).write(reinterpret_cast<const char*>(pdf.data()), std::streamsize(pdf.size()));
    std::ofstream("export-column.svg", std::ios::binary).write(reinterpret_cast<const char*>(svg.data()), std::streamsize(svg.size()));
}

TEST(render_every_type_to_png) {
    const int32_t types[] = {1, 2, 3, 4, 5, 6, 7, 8, 100, 101, 102, 103, 104, 105};
    for (int32_t t : types) {
        Document doc = chartDocument(t);
        doc.objects[0].chart->values.position = 1;
        doc.objects[0].chart->axes[2].majorGrid = true;
        Scene scene;
        buildDocumentScene(doc, scene, sharedMeasurer());
        std::vector<uint8_t> png;
        CHECK(exportScene(scene, {0, 0, 600, 450}, ExportFormat::PNG, {2.0}, "", png));
        std::string name = "export-type-" + std::to_string(t) + ".png";
        std::ofstream(name, std::ios::binary).write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
    }
}

TEST(picture_object_roundtrip) {
    Document src = chartDocument(6);
    Scene scene;
    buildDocumentScene(src, scene, sharedMeasurer());
    std::vector<uint8_t> png;
    CHECK(exportScene(scene, {0, 0, 200, 100}, ExportFormat::PNG, {}, "", png));
    Document doc;
    ObjectId id;
    int32_t w, h;
    CHECK(imageDimensions(png, w, h));
    CHECK_EQ(api::placePicture(doc, png, w, h, 5, 5, id), kOK);
    Scene s2;
    buildDocumentScene(doc, s2, sharedMeasurer());
    std::vector<uint8_t> out(200 * 100 * 4);
    CHECK(renderToPixels(s2, {0, 0, 200, 100}, 1.0, out.data(), 200, 100, 800));
    std::vector<uint8_t> png2;
    CHECK(encodePNG(out.data(), 200, 100, 800, png2));
    CHECK(startsWith(png2, "\x89PNG"));
}

TEST(concurrent_offscreen_rendering) {
    std::vector<std::thread> threads;
    std::vector<int> ok(8, 0);
    for (int i = 0; i < 8; ++i)
        threads.emplace_back([i, &ok] {
            Document doc = chartDocument(i % 2 ? 4 : 100);
            Scene scene;
            buildDocumentScene(doc, scene, sharedMeasurer());
            std::vector<uint8_t> png;
            ok[size_t(i)] = exportScene(scene, {0, 0, 300, 200}, ExportFormat::PNG, {}, "", png) ? 1 : 0;
        });
    for (auto& t : threads) t.join();
    for (int v : ok) CHECK_EQ(v, 1);
}

// Contact sheets of the 3D types at many rotations, written to $CT_RENDER_DIR (when set) to be
// looked at: one sheet per type and lighting, rows of elevations, columns of rotations.
TEST(render_3d_views) {
    const char* dir = std::getenv("CT_RENDER_DIR");
    const double rotations[] = {0, 30, 60, 90, 135, 180, 225, 270, 315};
    const double elevations[] = {10, 30, 60};
    for (int32_t type : {100, 101, 102, 103, 104, 105}) {
        for (int lighting = 0; lighting < 2; ++lighting) {
            Document doc;
            doc.settings.width = 9 * 220;
            doc.settings.height = 3 * 200;
            ChartData d;
            d.categories = {"Jan", "Feb", "Mar", "Apr", "May", "Jun"};
            d.series = {"North", "South", "East", "West"};
            for (int s = 0; s < 4; ++s)
                for (int i = 0; i < 6; ++i) d.values.push_back(10 + ((s * 7 + i * 5) % 11) * 4 + (type == 103 ? s * 6 + i * 3 : 0));
            for (int row = 0; row < 3; ++row)
                for (int col = 0; col < 9; ++col) {
                    ObjectId id;
                    api::chartFromData(doc, type, 1, d, {}, id);
                    Object* o = doc.find(id);
                    o->bounds = {col * 220.0, row * 200.0, col * 220.0 + 215, row * 200.0 + 195};
                    o->chart->rotation = rotations[col];
                    o->chart->elevation = elevations[row];
                    if (lighting) {
                        std::vector<int32_t> codes = o->chart->options;
                        codes.resize(33, 0);
                        codes[32] = 1;
                        CHECK_EQ(o->chart->setOptions(codes), kOK);
                    }
                }
            Scene scene;
            buildDocumentScene(doc, scene, sharedMeasurer());
            std::vector<uint8_t> png;
            CHECK(exportScene(scene, {0, 0, doc.settings.width, doc.settings.height}, ExportFormat::PNG, {1.0}, "", png));
            if (!dir) continue;
            std::string name = std::string(dir) + "/3d-" + std::to_string(type) + (lighting ? "-lit" : "") + ".png";
            std::ofstream(name, std::ios::binary).write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
        }
    }
}

// Skia rendering and export. Consumes ct::Scene; never touches the document model directly
// except through the layout API.
#pragma once

#include "../core/Document.h"
#include "../core/Scene.h"

#include <cstdint>
#include <string>
#include <vector>

class SkCanvas;

namespace ct {

enum class ExportFormat { PNG, JPEG, PDF, SVG };

// Thread-safe text measurer backed by the platform font manager.
class SkiaMeasurer : public TextMeasurer {
public:
    double width(const std::string& utf8, const TextStyle& style) override;
    double lineHeight(const TextStyle& style) override;
};

SkiaMeasurer& sharedMeasurer();

// Draws a scene into a canvas whose coordinate system is in points.
void renderScene(const Scene& scene, SkCanvas* canvas);

struct ExportOptions {
    double scale = 1.0;       // raster scale (2.0 for Retina-quality output)
    int jpegQuality = 90;
    bool embedDocument = true;  // embed the native document (PNG text chunk / SVG metadata)
    bool transparent = false;
};

// Renders the given objects (or the whole document when `objects` is empty and wholeDocument)
// and returns the encoded bytes. The canvas covers `area` (document coordinates).
bool exportScene(const Scene& scene, const Rect& area, ExportFormat format, const ExportOptions& options,
                 const std::string& embeddedDocument, std::vector<uint8_t>& out);

// One PDF page per scene, each showing `area` (print merge).
bool exportPDFPages(const std::vector<Scene>& pages, const Rect& area, std::vector<uint8_t>& out);

// Raster render into a caller-provided BGRA premultiplied buffer (rowBytes stride).
bool renderToPixels(const Scene& scene, const Rect& area, double scale, void* pixels, int width, int height,
                    size_t rowBytes);

// Image helpers for placed pictures.
bool imageDimensions(const std::vector<uint8_t>& encoded, int32_t& width, int32_t& height);
// Re-encodes any decodable image to PNG (used when the source format is not PNG/JPEG).
bool normalizeImage(const std::vector<uint8_t>& encoded, std::vector<uint8_t>& png);

// Extracts an embedded native document from a PNG (tEXt chunk) or SVG (metadata).
bool extractEmbeddedDocument(const std::vector<uint8_t>& encoded, std::string& document);

// Encodes raw BGRA pixels as PNG (used by the UI for clipboard pictures).
bool encodePNG(const void* bgraPixels, int width, int height, size_t rowBytes, std::vector<uint8_t>& out);

}  // namespace ct

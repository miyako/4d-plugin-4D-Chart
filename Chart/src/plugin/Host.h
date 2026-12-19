// Platform host services: presenting pixels in the 4D drawing context, display scale,
// appearance and the system clipboard. Only valid inside the SDK callbacks that provide them.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ct::host {

struct DrawTarget {
    void* context = nullptr;  // CGContextRef (macOS) or HDC (Windows)
    double portHeight = 0;    // macOS: height of the port, for the flipped coordinate system
    double left = 0, top = 0, width = 0, height = 0;  // area rectangle in port coordinates (points)
};

// Device pixels per point for the drawing context (1.0 when unknown).
double backingScale(const DrawTarget& target);

// Draws a BGRA premultiplied image covering the area rectangle.
void present(const DrawTarget& target, const void* pixels, int width, int height, size_t rowBytes);

bool isDarkMode();

// Whether the primary mouse button is currently held (4D does not always send eAE_MouseUp).
bool isMouseButtonDown();

// System clipboard as PNG bytes.
bool readClipboardPicture(std::vector<uint8_t>& out);
bool writeClipboardPicture(const std::vector<uint8_t>& png);

// One page to print. macOS prints the vector PDF; Windows draws the raster callback at the
// printer resolution (device pixels per point), which fills a BGRA premultiplied buffer.
struct PrintJob {
    std::vector<uint8_t> pdf;
    double pageWidth = 0, pageHeight = 0;  // points
    std::function<bool(double scale, std::vector<uint8_t>& bgra, int& width, int& height)> raster;
    bool cancellable = false;
    bool dialog = false;
    std::string title = "4D Chart";
};

// Prints with the system print system. Returns 0, 20 when the user cancels, or 59 when
// printing is not available.
int32_t print(const PrintJob& job);

// Converts a 4D system path (HFS-style on macOS) to a native file-system path (UTF-8).
std::string nativePath(const std::string& path);

}  // namespace ct::host

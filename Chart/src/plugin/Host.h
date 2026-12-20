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
    bool printing = false;  // eAE_PrintBand: Windows maps points to the printer's dpi first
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
    std::vector<uint8_t> pdf;              // all pages
    double pageWidth = 0, pageHeight = 0;  // points
    int pageCount = 1;
    std::function<bool(int page, double scale, std::vector<uint8_t>& bgra, int& width, int& height)> raster;
    bool cancellable = false;
    bool dialog = false;
    std::string title = "4D Chart";
    // Set by Page Setup: each page is a whole sheet of this paper (pageWidth x pageHeight, as
    // oriented), printed at 100% from the sheet's corner. Otherwise pages are fitted.
    bool paper = false;
    int32_t orientation = 1;  // 1 portrait, 2 landscape
    // 4D's print settings: the job goes to this printer (the system default when empty or
    // unknown) and, when outputPath is set (4D's "file" destination), to that file without a
    // print dialog: the printer output on Windows (a PDF with Microsoft Print to PDF), a PDF on
    // macOS.
    std::string printer;
    std::string outputPath;  // native path, UTF-8
};

// Prints with the system print system. Returns 0, 20 when the user cancels, or 59 when
// printing is not available.
int32_t print(const PrintJob& job);

// Native text input (IME) while a text object is edited. The host routes the key input of the
// area's window through the platform input method and reports back through the client. Keys
// are ct::ui::Key values. Coordinates are area-local points.
class TextInputClient {
public:
    virtual ~TextInputClient() = default;
    virtual void insertText(const std::string& utf8) = 0;
    virtual void setMarkedText(const std::string& utf8, int32_t caretInMarked) = 0;
    virtual void key(int key, uint32_t modifiers) = 0;
    virtual bool caretRect(double& x, double& y, double& width, double& height) = 0;
    virtual bool editing() = 0;  // false once editing ended (the host then stops)
    virtual void focusLost() = 0;  // another view took the keyboard focus
};

struct AreaFrame {
    double left = 0, top = 0, width = 0, height = 0;  // area in the window content, points
};

// Starts (or keeps) native input for this client in the focused window; false when unavailable.
bool beginTextInput(TextInputClient* client, const AreaFrame& frame);
void endTextInput(TextInputClient* client);
bool textInputActive(const TextInputClient* client);
// True when native input took the keyboard focus from 4D (macOS input view), so a deselect of
// the area is expected and must not end editing.
bool textInputOwnsFocus(const TextInputClient* client);

// Converts a 4D system path (HFS-style on macOS) to a native file-system path (UTF-8).
std::string nativePath(const std::string& path);

}  // namespace ct::host

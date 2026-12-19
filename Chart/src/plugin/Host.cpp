#include "Host.h"

#if defined(_WIN32)

#include <windows.h>

#include <cstring>

namespace ct::host {

double backingScale(const DrawTarget& target) {
    HDC dc = static_cast<HDC>(target.context);
    if (!dc) return 1.0;
    // 4D maps points to device pixels with the DC transform; measure it.
    POINT p[2] = {{0, 0}, {100, 100}};
    if (LPtoDP(dc, p, 2)) {
        double scale = (p[1].x - p[0].x) / 100.0;
        if (scale >= 1.0 && scale <= 4.0) return scale;
    }
    int dpi = GetDeviceCaps(dc, LOGPIXELSX);
    return dpi > 0 ? dpi / 96.0 : 1.0;
}

void present(const DrawTarget& target, const void* pixels, int width, int height, size_t rowBytes) {
    HDC dc = static_cast<HDC>(target.context);
    if (!dc || width <= 0 || height <= 0) return;
    BITMAPINFO bmi;
    std::memset(&bmi, 0, sizeof bmi);
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = int(rowBytes / 4);
    bmi.bmiHeader.biHeight = -height;  // top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    int saved = SaveDC(dc);
    SetStretchBltMode(dc, COLORONCOLOR);
    StretchDIBits(dc, int(target.left), int(target.top), int(target.width + 0.5), int(target.height + 0.5), 0, 0, width,
                  height, pixels, &bmi, DIB_RGB_COLORS, SRCCOPY);
    RestoreDC(dc, saved);
}

bool isMouseButtonDown() {
    int button = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;
    return (GetAsyncKeyState(button) & 0x8000) != 0;
}

bool isDarkMode() {
    DWORD value = 1, size = sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS)
        return value == 0;
    return false;
}

bool readClipboardPicture(std::vector<uint8_t>& out) {
    UINT png = RegisterClipboardFormatW(L"PNG");
    if (!OpenClipboard(nullptr)) return false;
    bool ok = false;
    if (HANDLE h = GetClipboardData(png)) {
        if (void* p = GlobalLock(h)) {
            SIZE_T n = GlobalSize(h);
            const uint8_t* b = static_cast<const uint8_t*>(p);
            out.assign(b, b + n);
            GlobalUnlock(h);
            ok = n > 0;
        }
    }
    CloseClipboard();
    return ok;
}

bool writeClipboardPicture(const std::vector<uint8_t>& data) {
    UINT png = RegisterClipboardFormatW(L"PNG");
    if (!OpenClipboard(nullptr)) return false;
    EmptyClipboard();
    bool ok = false;
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, data.size());
    if (h) {
        void* p = GlobalLock(h);
        std::memcpy(p, data.data(), data.size());
        GlobalUnlock(h);
        ok = SetClipboardData(png, h) != nullptr;
        if (!ok) GlobalFree(h);
    }
    CloseClipboard();
    return ok;
}

std::string nativePath(const std::string& path) { return path; }

}  // namespace ct::host

#endif

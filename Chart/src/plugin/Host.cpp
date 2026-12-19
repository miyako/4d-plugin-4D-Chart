#include "Host.h"

#if defined(_WIN32)

#include <windows.h>
#include <string>
#include <algorithm>
#include <winspool.h>
#include <commdlg.h>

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

int32_t print(const PrintJob& job) {
    if (!job.raster) return 59;
    HDC dc = nullptr;
    if (job.dialog) {
        PRINTDLGW pd{};
        pd.lStructSize = sizeof(pd);
        pd.Flags = PD_RETURNDC | PD_NOSELECTION | PD_NOPAGENUMS | PD_USEDEVMODECOPIESANDCOLLATE;
        pd.hwndOwner = GetActiveWindow();
        if (!PrintDlgW(&pd)) return CommDlgExtendedError() ? 59 : 20;
        dc = pd.hDC;
        if (pd.hDevMode) GlobalFree(pd.hDevMode);
        if (pd.hDevNames) GlobalFree(pd.hDevNames);
    } else {
        DWORD size = 0;
        GetDefaultPrinterW(nullptr, &size);
        if (size == 0) return 59;
        std::wstring name(size, L'\0');
        if (!GetDefaultPrinterW(name.data(), &size)) return 59;
        dc = CreateDCW(L"WINSPOOL", name.c_str(), nullptr, nullptr);
    }
    if (!dc) return 59;
    int32_t result = 59;
    std::wstring title(job.title.begin(), job.title.end());
    DOCINFOW info{};
    info.cbSize = sizeof(info);
    info.lpszDocName = title.c_str();
    if (StartDocW(dc, &info) > 0) {
        if (StartPage(dc) > 0) {
            // Fit the page into the printable area, keeping the aspect ratio.
            double dpiX = GetDeviceCaps(dc, LOGPIXELSX), dpiY = GetDeviceCaps(dc, LOGPIXELSY);
            double printableW = GetDeviceCaps(dc, HORZRES), printableH = GetDeviceCaps(dc, VERTRES);
            double fit = std::min(1.0, std::min(printableW / (job.pageWidth * dpiX / 72.0),
                                                printableH / (job.pageHeight * dpiY / 72.0)));
            double scale = dpiX / 72.0 * fit;
            std::vector<uint8_t> pixels;
            int w = 0, h = 0;
            if (job.raster(scale, pixels, w, h) && w > 0 && h > 0) {
                BITMAPINFO bi{};
                bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
                bi.bmiHeader.biWidth = w;
                bi.bmiHeader.biHeight = -h;
                bi.bmiHeader.biPlanes = 1;
                bi.bmiHeader.biBitCount = 32;
                bi.bmiHeader.biCompression = BI_RGB;
                int destW = int(job.pageWidth * dpiX / 72.0 * fit), destH = int(job.pageHeight * dpiY / 72.0 * fit);
                int left = std::max(0, (int(printableW) - destW) / 2);
                StretchDIBits(dc, left, 0, destW, destH, 0, 0, w, h, pixels.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
                result = 0;
            }
            EndPage(dc);
        }
        if (result == 0) EndDoc(dc);
        else AbortDoc(dc);
    }
    DeleteDC(dc);
    return result;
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

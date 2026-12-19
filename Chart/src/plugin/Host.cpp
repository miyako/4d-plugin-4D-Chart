#include "Host.h"

#if defined(_WIN32)

#include <windows.h>
#include <imm.h>
#include <string>
#include <algorithm>
#include <cmath>
#include <commdlg.h>

#include <cstdio>
#include <cstdlib>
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
    if (target.printing) {
        // 4D's print DC is in device pixels; area coordinates are points (as arealist-pro does).
        SetMapMode(dc, MM_ANISOTROPIC);
        SetWindowExtEx(dc, 72, 72, nullptr);
        SetViewportExtEx(dc, GetDeviceCaps(dc, LOGPIXELSX), GetDeviceCaps(dc, LOGPIXELSY), nullptr);
    }
    SetStretchBltMode(dc, target.printing ? HALFTONE : COLORONCOLOR);
    if (target.printing) SetBrushOrgEx(dc, 0, 0, nullptr);
    StretchDIBits(dc, int(target.left), int(target.top), int(target.width + 0.5), int(target.height + 0.5), 0, 0, width,
                  height, pixels, &bmi, DIB_RGB_COLORS, SRCCOPY);
    RestoreDC(dc, saved);
}

namespace {

// A DEVMODE with only the paper and orientation fields set (points, as oriented). Printer drivers
// merge it with their defaults. Common sizes use their paper code, others a custom size.
DEVMODEW paperDevMode(double width, double height, int32_t orientation) {
    DEVMODEW dm{};
    dm.dmSize = sizeof(dm);
    dm.dmSpecVersion = DM_SPECVERSION;
    dm.dmFields = DM_ORIENTATION;
    dm.dmOrientation = orientation == 2 ? DMORIENT_LANDSCAPE : DMORIENT_PORTRAIT;
    double shortSide = std::min(width, height), longSide = std::max(width, height);
    struct Known { short code; double w, h; };
    static const Known known[] = {{DMPAPER_LETTER, 612, 792}, {DMPAPER_LEGAL, 612, 1008}, {DMPAPER_A4, 595.28, 841.89},
                                  {DMPAPER_A3, 841.89, 1190.55}, {DMPAPER_A5, 419.53, 595.28}};
    for (const auto& k : known) {
        if (std::abs(k.w - shortSide) < 2 && std::abs(k.h - longSide) < 2) {
            dm.dmFields |= DM_PAPERSIZE;
            dm.dmPaperSize = k.code;
            return dm;
        }
    }
    dm.dmFields |= DM_PAPERSIZE | DM_PAPERWIDTH | DM_PAPERLENGTH;
    dm.dmPaperSize = DMPAPER_USER;
    dm.dmPaperWidth = short(shortSide / 72.0 * 254.0 + 0.5);  // tenths of a millimetre, portrait
    dm.dmPaperLength = short(longSide / 72.0 * 254.0 + 0.5);
    return dm;
}

std::wstring widen(const std::string& utf8) {
    if (utf8.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), nullptr, 0);
    std::wstring out(size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), out.data(), n);
    return out;
}

// The system default printer; winspool.drv is loaded at run time so that the plugin's static
// imports stay system DLLs only.
std::wstring defaultPrinter() {
    using GetDefaultPrinterProc = BOOL(WINAPI*)(LPWSTR, LPDWORD);
    HMODULE spool = LoadLibraryW(L"winspool.drv");
    auto getDefaultPrinter =
        spool ? reinterpret_cast<GetDefaultPrinterProc>(GetProcAddress(spool, "GetDefaultPrinterW")) : nullptr;
    DWORD size = 0;
    if (getDefaultPrinter) getDefaultPrinter(nullptr, &size);
    std::wstring name(size, L'\0');
    bool found = size > 0 && getDefaultPrinter(name.data(), &size);
    if (spool) FreeLibrary(spool);
    if (!found) return {};
    name.resize(wcsnlen(name.c_str(), name.size()));
    return name;
}

// A DEVNAMES naming only the device, so that the print dialog starts on that printer.
HGLOBAL globalDevNames(const std::wstring& device) {
    const size_t header = sizeof(DEVNAMES) / sizeof(wchar_t);
    const size_t chars = header + 1 + device.size() + 1 + 1;  // driver "", device, output ""
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, chars * sizeof(wchar_t));
    if (!h) return nullptr;
    if (auto* names = static_cast<DEVNAMES*>(GlobalLock(h))) {
        auto* base = reinterpret_cast<wchar_t*>(names);
        names->wDriverOffset = WORD(header);
        names->wDeviceOffset = WORD(header + 1);
        std::memcpy(base + header + 1, device.data(), device.size() * sizeof(wchar_t));
        names->wOutputOffset = WORD(header + 1 + device.size() + 1);
        GlobalUnlock(h);
    }
    return h;
}

HGLOBAL globalDevMode(const DEVMODEW& dm) {
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, sizeof(dm));
    if (!h) return nullptr;
    if (void* p = GlobalLock(h)) {
        std::memcpy(p, &dm, sizeof(dm));
        GlobalUnlock(h);
    }
    return h;
}

}  // namespace

int32_t print(const PrintJob& job) {
    if (!job.raster) return 59;
    HDC dc = nullptr;
    // 4D's current printer, or the system default when 4D names none.
    std::wstring printer = widen(job.printer);
    if (printer.empty()) printer = defaultPrinter();
    DEVMODEW paper = paperDevMode(job.pageWidth, job.pageHeight, job.orientation);
    wcsncpy_s(paper.dmDeviceName, printer.c_str(), _TRUNCATE);
    std::wstring output = widen(job.outputPath);  // 4D's "file" destination
    // Like the PDF file destination on macOS, a file destination already says where the output
    // goes: no print dialog.
    if (job.dialog && output.empty()) {
        PRINTDLGW pd{};
        pd.lStructSize = sizeof(pd);
        pd.Flags = PD_RETURNDC | PD_NOSELECTION | PD_NOPAGENUMS | PD_USEDEVMODECOPIESANDCOLLATE;
        pd.hwndOwner = GetActiveWindow();
        if (!printer.empty()) pd.hDevNames = globalDevNames(printer);  // the dialog starts on that printer
        if (job.paper) pd.hDevMode = globalDevMode(paper);  // and with the Page Setup paper
        if (!PrintDlgW(&pd)) {
            if (pd.hDevMode) GlobalFree(pd.hDevMode);
            if (pd.hDevNames) GlobalFree(pd.hDevNames);
            return CommDlgExtendedError() ? 59 : 20;
        }
        dc = pd.hDC;
        if (pd.hDevMode) GlobalFree(pd.hDevMode);
        if (pd.hDevNames) GlobalFree(pd.hDevNames);
    } else {
        if (printer.empty()) return 59;
        dc = CreateDCW(L"WINSPOOL", printer.c_str(), nullptr, job.paper ? &paper : nullptr);
    }
    if (!dc) return 59;
    int32_t result = 59;
    std::wstring title = widen(job.title);
    DOCINFOW info{};
    info.cbSize = sizeof(info);
    info.lpszDocName = title.c_str();
    info.lpszOutput = output.empty() ? nullptr : output.c_str();
    if (StartDocW(dc, &info) > 0) {
        // Fit each page into the printable area, keeping the aspect ratio.
        double dpiX = GetDeviceCaps(dc, LOGPIXELSX), dpiY = GetDeviceCaps(dc, LOGPIXELSY);
        double printableW = GetDeviceCaps(dc, HORZRES), printableH = GetDeviceCaps(dc, VERTRES);
        double fit = std::min(1.0, std::min(printableW / (job.pageWidth * dpiX / 72.0),
                                            printableH / (job.pageHeight * dpiY / 72.0)));
        double scale = dpiX / 72.0 * fit;
        int destW = int(job.pageWidth * dpiX / 72.0 * fit), destH = int(job.pageHeight * dpiY / 72.0 * fit);
        int left = std::max(0, (int(printableW) - destW) / 2), top = 0;
        if (job.paper) {
            // Page Setup: the page is the whole sheet at 100%; the printable area starts at the
            // printer's physical offset.
            scale = dpiX / 72.0;
            destW = int(job.pageWidth * dpiX / 72.0 + 0.5);
            destH = int(job.pageHeight * dpiY / 72.0 + 0.5);
            left = -GetDeviceCaps(dc, PHYSICALOFFSETX);
            top = -GetDeviceCaps(dc, PHYSICALOFFSETY);
        }
        result = 0;
        for (int page = 0; page < job.pageCount && result == 0; ++page) {
            std::vector<uint8_t> pixels;
            int w = 0, h = 0;
            if (StartPage(dc) <= 0 || !job.raster(page, scale, pixels, w, h) || w <= 0 || h <= 0) {
                result = 59;
                break;
            }
            BITMAPINFO bi{};
            bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
            bi.bmiHeader.biWidth = w;
            bi.bmiHeader.biHeight = -h;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            bi.bmiHeader.biCompression = BI_RGB;
            StretchDIBits(dc, left, top, destW, destH, 0, 0, w, h, pixels.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
            if (EndPage(dc) <= 0) result = 59;
        }
        if (result == 0) EndDoc(dc);
        else AbortDoc(dc);
    }
    DeleteDC(dc);
    return result;
}

// --- Native text input (IMM32) --------------------------------------------------------------------
// While a text object is edited, the focused 4D window is subclassed: compositions are drawn inline
// by the editor (the system composition window is hidden), results are inserted, and the candidate
// window follows the caret. Other keys keep arriving through 4D's area events.

namespace {

struct InputState {
    TextInputClient* client = nullptr;
    HWND hwnd = nullptr;
    WNDPROC previous = nullptr;  // classic subclassing: no comctl32 v6 dependency
    AreaFrame area;
};
InputState gInput;

std::string utf8From(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr);
    std::string out(size_t(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), out.data(), n, nullptr, nullptr);
    return out;
}

bool tracing() {
    static const bool on = std::getenv("CT_TRACE") != nullptr;
    return on;
}

// While set, the composition strings come from the CT_IME_SELFTEST script instead of the IME.
struct ScriptedComposition {
    bool active = false;
    std::wstring composition, result;
};
ScriptedComposition gScripted;

std::wstring compositionString(HIMC imc, DWORD kind) {
    if (gScripted.active)
        return kind == GCS_RESULTSTR ? gScripted.result : kind == GCS_COMPSTR ? gScripted.composition : std::wstring();
    if (!imc) return {};
    LONG bytes = ImmGetCompositionStringW(imc, kind, nullptr, 0);
    if (bytes <= 0) return {};
    std::wstring w(size_t(bytes) / sizeof(wchar_t), L'\0');
    ImmGetCompositionStringW(imc, kind, w.data(), DWORD(bytes));
    return w;
}

void placeWindows(HWND hwnd) {
    double x = 0, y = 0, w = 1, h = 16;
    if (!gInput.client || !gInput.client->caretRect(x, y, w, h)) return;
    HIMC imc = ImmGetContext(hwnd);
    if (!imc) return;
    UINT dpi = GetDpiForWindow(hwnd);
    double k = dpi ? dpi / 96.0 : 1.0;
    POINT caret{LONG((gInput.area.left + x) * k), LONG((gInput.area.top + y) * k)};
    COMPOSITIONFORM cf{};
    cf.dwStyle = CFS_POINT;
    cf.ptCurrentPos = caret;
    ImmSetCompositionWindow(imc, &cf);
    CANDIDATEFORM cand{};
    cand.dwIndex = 0;
    cand.dwStyle = CFS_EXCLUDE;
    cand.ptCurrentPos = caret;
    cand.rcArea = {caret.x, caret.y, caret.x + LONG(w * k), caret.y + LONG(h * k)};
    ImmSetCandidateWindow(imc, &cand);
    ImmReleaseContext(hwnd, imc);
}

void invalidateArea(HWND hwnd) {
    UINT dpi = GetDpiForWindow(hwnd);
    double k = dpi ? dpi / 96.0 : 1.0;
    RECT r{LONG(gInput.area.left * k), LONG(gInput.area.top * k), LONG((gInput.area.left + gInput.area.width) * k),
           LONG((gInput.area.top + gInput.area.height) * k)};
    InvalidateRect(hwnd, &r, FALSE);
}

LRESULT CALLBACK inputProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    TextInputClient* client = gInput.client;
    if (client && hwnd == gInput.hwnd) {
        switch (msg) {
            case WM_IME_SETCONTEXT:
                lp &= ~LPARAM(ISC_SHOWUICOMPOSITIONWINDOW);  // the editor draws the composition
                break;
            case WM_IME_STARTCOMPOSITION:
                placeWindows(hwnd);
                return 0;
            case WM_IME_COMPOSITION: {
                HIMC imc = gScripted.active ? nullptr : ImmGetContext(hwnd);
                if (imc || gScripted.active) {
                    if (lp & GCS_RESULTSTR) client->insertText(utf8From(compositionString(imc, GCS_RESULTSTR)));
                    if (lp & GCS_COMPSTR) {
                        std::wstring comp = compositionString(imc, GCS_COMPSTR);
                        LONG cursor = (lp & GCS_CURSORPOS) && imc ? ImmGetCompositionStringW(imc, GCS_CURSORPOS, nullptr, 0)
                                                                  : LONG(comp.size());
                        cursor = std::clamp<LONG>(cursor, 0, LONG(comp.size()));
                        // The editor counts code points; the cursor is in UTF-16 units.
                        int32_t points = 0;
                        for (LONG i = 0; i < cursor; ++i)
                            if ((comp[size_t(i)] & 0xFC00) != 0xDC00) ++points;
                        client->setMarkedText(utf8From(comp), points);
                    }
                    if (imc) ImmReleaseContext(hwnd, imc);
                }
                placeWindows(hwnd);
                invalidateArea(hwnd);
                return 0;
            }
            case WM_IME_ENDCOMPOSITION:
                client->setMarkedText(std::string(), 0);
                invalidateArea(hwnd);
                return 0;
            default:
                break;
        }
    }
    WNDPROC previous = hwnd == gInput.hwnd ? gInput.previous : nullptr;
    return previous ? CallWindowProcW(previous, hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

// CT_IME_SELFTEST=1: exercise the input path the way the system does, without an IME. Real key
// messages go through 4D's message loop (TranslateMessage, the subclassed window, 4D's area key
// events), then the window receives the messages an IME sends for a composition (にほん) and its
// commit (日本), with the strings taken from gScripted. Used by the form_test_ime check.
struct SelfTest {
    UINT_PTR timer = 0;
    ULONGLONG start = 0;
    int stage = 0;
};
SelfTest gSelfTest;

void stopSelfTest() {
    if (gSelfTest.timer) KillTimer(nullptr, gSelfTest.timer);
    gSelfTest = SelfTest{};
}

void postKey(HWND hwnd, wchar_t c) {
    UINT vk = UINT(LOBYTE(VkKeyScanW(c)));
    LPARAM scan = LPARAM(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC)) << 16;
    PostMessageW(hwnd, WM_KEYDOWN, vk, scan | 1);
    PostMessageW(hwnd, WM_KEYUP, vk, scan | 1 | (LPARAM(1) << 30) | (LPARAM(1) << 31));
}

void sendScripted(HWND hwnd, const wchar_t* composition, const wchar_t* result, LPARAM flags) {
    gScripted.active = true;
    gScripted.composition = composition;
    gScripted.result = result;
    SendMessageW(hwnd, WM_IME_COMPOSITION, 0, flags);
    gScripted = ScriptedComposition{};
}

void CALLBACK selfTestTick(HWND, UINT, UINT_PTR, DWORD) {
    HWND hwnd = gInput.hwnd;
    if (!gInput.client || !IsWindow(hwnd)) {
        stopSelfTest();
        return;
    }
    ULONGLONG elapsed = GetTickCount64() - gSelfTest.start;
    if (gSelfTest.stage == 0 && elapsed >= 150) {
        postKey(hwnd, L'a');
        postKey(hwnd, L'b');
        gSelfTest.stage = 1;
    } else if (gSelfTest.stage == 1 && elapsed >= 400) {
        SendMessageW(hwnd, WM_IME_STARTCOMPOSITION, 0, 0);
        sendScripted(hwnd, L"にほん", L"", GCS_COMPSTR | GCS_COMPATTR | GCS_CURSORPOS);
        if (tracing()) std::fprintf(stderr, "CT selftest marked\n");
        gSelfTest.stage = 2;
    } else if (gSelfTest.stage == 2 && elapsed >= 1000) {
        double x = 0, y = 0, w = 0, h = 0;
        if (tracing() && gInput.client->caretRect(x, y, w, h))
            std::fprintf(stderr, "CT selftest caret area=%.0f,%.0f %.0fx%.0f\n", x, y, w, h);
        sendScripted(hwnd, L"", L"日本", GCS_RESULTSTR | GCS_COMPSTR);
        SendMessageW(hwnd, WM_IME_ENDCOMPOSITION, 0, 0);
        if (tracing()) std::fprintf(stderr, "CT selftest committed\n");
        stopSelfTest();
    }
}

}  // namespace

bool beginTextInput(TextInputClient* client, const AreaFrame& frame) {
    if (gInput.client == client) {
        gInput.area = frame;
        return true;
    }
    if (gInput.client) endTextInput(gInput.client);
    HWND hwnd = GetFocus();
    if (!hwnd) return false;
    gInput.client = client;
    gInput.hwnd = hwnd;
    gInput.area = frame;
    gInput.previous = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(inputProc)));
    if (!gInput.previous) {
        gInput = InputState{};
        return false;
    }
    if (tracing()) std::fprintf(stderr, "CT text input begin hwnd=%p\n", static_cast<void*>(hwnd));
    if (std::getenv("CT_IME_SELFTEST")) {
        stopSelfTest();
        gSelfTest.start = GetTickCount64();
        gSelfTest.timer = SetTimer(nullptr, 0, 50, selfTestTick);
    }
    return true;
}

void endTextInput(TextInputClient* client) {
    if (!gInput.client || gInput.client != client) return;
    stopSelfTest();
    HWND hwnd = gInput.hwnd;
    WNDPROC previous = gInput.previous;
    gInput.client = nullptr;  // messages from here on pass straight through
    if (IsWindow(hwnd)) {
        if (HIMC imc = ImmGetContext(hwnd)) {
            ImmNotifyIME(imc, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
            ImmReleaseContext(hwnd, imc);
        }
        // Restore only if nobody subclassed the window after us; otherwise stay in the chain as a
        // pass-through (gInput keeps the previous procedure for that).
        bool restored = GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == reinterpret_cast<LONG_PTR>(inputProc);
        if (restored) {
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous));
            gInput = InputState{};
        }
        if (tracing()) std::fprintf(stderr, "CT text input end (%s)\n", restored ? "restored" : "pass-through");
    } else {
        gInput = InputState{};
        if (tracing()) std::fprintf(stderr, "CT text input end (window gone)\n");
    }
}

bool textInputActive(const TextInputClient* client) { return gInput.client && gInput.client == client; }
bool textInputOwnsFocus(const TextInputClient*) { return false; }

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

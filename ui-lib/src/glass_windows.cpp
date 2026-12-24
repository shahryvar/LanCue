#include "lancueui/glass.h"

// windows.h first: dwmapi.h depends on its types.
#include <windows.h>

#include <dwmapi.h>

#if defined(_MSC_VER)
#pragma comment(lib, "dwmapi.lib")
#endif

// Newer than some SDK/MinGW headers; values are from Microsoft's dwmapi.h.
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWA_SYSTEMBACKDROP_TYPE
#define DWMWA_SYSTEMBACKDROP_TYPE 38
#endif

namespace lancue::ui {

namespace {

constexpr int kRoundCorners = 2;            // DWMWCP_ROUND
constexpr int kAcrylicBackdrop = 3;         // DWMSBT_TRANSIENTWINDOW
constexpr DWORD kWindows11Build = 22000;    // rounded corners
constexpr DWORD kWindows11_22H2Build = 22621; // DWMWA_SYSTEMBACKDROP_TYPE

// GetVersionEx lies to apps without a manifest; RtlGetVersion doesn't.
DWORD windowsBuildNumber() {
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) {
        return 0;
    }
    const auto rtlGetVersion = reinterpret_cast<RtlGetVersionFn>(reinterpret_cast<void*>(GetProcAddress(ntdll, "RtlGetVersion")));
    if (!rtlGetVersion) {
        return 0;
    }
    OSVERSIONINFOW info{};
    info.dwOSVersionInfoSize = sizeof(info);
    return rtlGetVersion(&info) == 0 ? info.dwBuildNumber : 0;
}

} // namespace

GlassBackdrop enableWindowGlass(std::uintptr_t nativeWindowId, bool darkTheme) {
    // The Win32 call instead of getenv(): MSVC marks getenv as unsafe.
    if (!nativeWindowId || GetEnvironmentVariableW(L"LANCUE_NO_GLASS", nullptr, 0) != 0) {
        return GlassBackdrop::None;
    }
    const HWND hwnd = reinterpret_cast<HWND>(nativeWindowId);
    const DWORD build = windowsBuildNumber();

    // Best effort: these only tune how the material looks; failing is fine.
    const BOOL dark = darkTheme ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
    if (build >= kWindows11Build) {
        // Without this the blur would show in a square, behind our own rounded corners.
        const int corner = kRoundCorners;
        DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));
    }

    if (build >= kWindows11_22H2Build) {
        const MARGINS wholeWindow{-1, -1, -1, -1};
        const int type = kAcrylicBackdrop;
        if (SUCCEEDED(DwmExtendFrameIntoClientArea(hwnd, &wholeWindow)) &&
            SUCCEEDED(DwmSetWindowAttribute(hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &type, sizeof(type)))) {
            return GlassBackdrop::Acrylic;
        }
    }

    // Windows 10 and early Windows 11: the older plain blur-behind.
    DWM_BLURBEHIND blur{};
    blur.dwFlags = DWM_BB_ENABLE;
    blur.fEnable = TRUE;
    blur.hRgnBlur = nullptr; // the whole window
    if (SUCCEEDED(DwmEnableBlurBehindWindow(hwnd, &blur))) {
        return GlassBackdrop::BlurBehind;
    }
    return GlassBackdrop::None;
}

} // namespace lancue::ui

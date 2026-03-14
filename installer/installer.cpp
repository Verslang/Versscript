// Versscript Installer - Modern Native Win32 GUI Installer
// Style: Visual Studio 2022 Installer inspired dark theme
// Builds with: cl /std:c++20 /EHsc /DUNICODE /D_UNICODE installer.cpp /Fe:VersscriptSetup.exe
//              user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib comctl32.lib dwmapi.lib shlwapi.lib

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <functional>
#include <thread>
#include <atomic>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace fs = std::filesystem;

// ========================= Theme Colors (VS 2022 Dark) =========================
namespace Theme {
    constexpr COLORREF BgDark       = RGB(30, 30, 30);
    constexpr COLORREF BgPanel      = RGB(37, 37, 38);
    constexpr COLORREF BgCard       = RGB(45, 45, 48);
    constexpr COLORREF BgInput      = RGB(51, 51, 55);
    constexpr COLORREF BgHover      = RGB(62, 62, 66);
    constexpr COLORREF Accent       = RGB(0, 122, 204);
    constexpr COLORREF AccentHover  = RGB(28, 151, 234);
    constexpr COLORREF AccentPress  = RGB(0, 100, 180);
    constexpr COLORREF Success      = RGB(78, 201, 176);
    constexpr COLORREF Warning      = RGB(206, 145, 52);
    constexpr COLORREF Error        = RGB(244, 71, 71);
    constexpr COLORREF TextPrimary  = RGB(204, 204, 204);
    constexpr COLORREF TextSecondary= RGB(153, 153, 153);
    constexpr COLORREF TextDim      = RGB(106, 106, 106);
    constexpr COLORREF Border       = RGB(63, 63, 70);
    constexpr COLORREF CheckOn      = RGB(0, 122, 204);
    constexpr COLORREF CheckOff     = RGB(63, 63, 70);
    constexpr COLORREF ProgressBg   = RGB(51, 51, 55);
    constexpr COLORREF ProgressFill = RGB(0, 122, 204);
    constexpr COLORREF SidebarBg    = RGB(37, 37, 38);
    constexpr COLORREF White        = RGB(255, 255, 255);
}

// ========================= Global State =========================
struct InstallerState {
    HWND hWnd = nullptr;
    HINSTANCE hInst = nullptr;
    int currentPage = 0;      // 0=welcome, 1=components, 2=location, 3=installing, 4=complete
    bool isInstalling = false;
    std::atomic<bool> installDone{false};
    std::atomic<int> progress{0};
    std::atomic<bool> installSuccess{true};
    std::wstring statusText = L"Ready to install";

    // Installer mode: 0=Install, 1=Update, 2=Uninstall
    int installerMode = 0;
    bool existingInstallFound = false;
    std::wstring existingInstallDir;
    std::wstring existingVersion;

    // Advanced: install from ZIP
    bool installFromZip = false;
    std::wstring zipPath;

    // Installation options
    bool installLanguage = true;
    bool installVSCode = true;
    bool installExamples = true;
    bool installDocs = true;
    bool addToPath = true;
    bool registerFileAssoc = true;
    bool createDesktopShortcut = false;
    bool createStartMenu = true;

    // Paths
    std::wstring installDir = L"C:\\Program Files\\Versscript";
    std::wstring sourceDir;    // Directory where installer.exe lives (contains build/, vscode-extension/, etc.)

    // VS Code detection
    bool vscodeDetected = false;
    std::wstring vscodePath;

    // Fonts
    HFONT fontTitle = nullptr;
    HFONT fontSubtitle = nullptr;
    HFONT fontBody = nullptr;
    HFONT fontSmall = nullptr;
    HFONT fontBold = nullptr;
    HFONT fontIcon = nullptr;

    // Brushes
    HBRUSH brBgDark = nullptr;
    HBRUSH brBgPanel = nullptr;
    HBRUSH brBgCard = nullptr;
    HBRUSH brAccent = nullptr;
    HBRUSH brSuccess = nullptr;

    // Buttons hover state
    int hoverButton = -1;
    bool buttonPressed = false;

    // Scrolling
    int scrollOffset = 0;

    // Install log
    std::vector<std::wstring> installLog;
};

static InstallerState g;

// ========================= Utility Functions =========================
static void DetectSourceDir() {
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    g.sourceDir = fs::path(exePath).parent_path().wstring();

    // Check if we're in installer/ subfolder — if so, go up one level
    if (fs::exists(fs::path(g.sourceDir) / L"..\\build\\verss.exe")) {
        g.sourceDir = fs::path(g.sourceDir).parent_path().wstring();
    }
}

static void DetectExistingInstall() {
    HKEY hKey;
    std::wstring uninstKey = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Versscript";
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, uninstKey.c_str(), 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        wchar_t buf[512] = {};
        DWORD bufSize = sizeof(buf);
        if (RegQueryValueExW(hKey, L"InstallLocation", nullptr, nullptr, (LPBYTE)buf, &bufSize) == ERROR_SUCCESS) {
            g.existingInstallDir = buf;
        }
        bufSize = sizeof(buf);
        if (RegQueryValueExW(hKey, L"DisplayVersion", nullptr, nullptr, (LPBYTE)buf, &bufSize) == ERROR_SUCCESS) {
            g.existingVersion = buf;
        }
        RegCloseKey(hKey);

        if (!g.existingInstallDir.empty() && fs::exists(g.existingInstallDir)) {
            g.existingInstallFound = true;
            g.installDir = g.existingInstallDir;
        }
    }
}

static bool DetectVSCode() {
    // Check common VS Code paths
    const wchar_t* paths[] = {
        L"C:\\Program Files\\Microsoft VS Code\\Code.exe",
        L"C:\\Users",  // placeholder, we'll also try the environment
    };

    // Check Program Files
    if (fs::exists(L"C:\\Program Files\\Microsoft VS Code\\Code.exe")) {
        g.vscodePath = L"C:\\Program Files\\Microsoft VS Code\\Code.exe";
        g.vscodeDetected = true;
        return true;
    }

    // Check via PATH (where code.exe)
    wchar_t pathBuf[32768];
    if (SearchPathW(nullptr, L"code.cmd", nullptr, 32768, pathBuf, nullptr)) {
        g.vscodeDetected = true;
        g.vscodePath = pathBuf;
        return true;
    }
    if (SearchPathW(nullptr, L"code.exe", nullptr, 32768, pathBuf, nullptr)) {
        g.vscodeDetected = true;
        g.vscodePath = pathBuf;
        return true;
    }

    // Check user's AppData
    wchar_t* localAppData = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData))) {
        std::wstring codePath = std::wstring(localAppData) + L"\\Programs\\Microsoft VS Code\\Code.exe";
        CoTaskMemFree(localAppData);
        if (fs::exists(codePath)) {
            g.vscodePath = codePath;
            g.vscodeDetected = true;
            return true;
        }
    }

    g.vscodeDetected = false;
    return false;
}

static bool IsAdmin() {
    BOOL isAdmin = FALSE;
    PSID adminGroup = nullptr;
    SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
    if (AllocateAndInitializeSid(&ntAuth, 2, SECURITY_BUILTIN_DOMAIN_RID,
        DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &adminGroup)) {
        CheckTokenMembership(nullptr, adminGroup, &isAdmin);
        FreeSid(adminGroup);
    }
    return isAdmin != FALSE;
}

static void RelaunchAsAdmin() {
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    ShellExecuteW(nullptr, L"runas", exePath, nullptr, nullptr, SW_SHOW);
}

static void AddLog(const std::wstring& msg) {
    g.installLog.push_back(msg);
    g.statusText = msg;
}

// Simple ZIP extraction using Windows Shell API
static bool ExtractZip(const std::wstring& zipFile, const std::wstring& destDir) {
    // Use PowerShell's Expand-Archive for reliable extraction
    fs::create_directories(destDir);
    std::wstring cmd = L"powershell -NoProfile -Command \"Expand-Archive -Path '";
    cmd += zipFile;
    cmd += L"' -DestinationPath '";
    cmd += destDir;
    cmd += L"' -Force\"";

    int len = WideCharToMultiByte(CP_UTF8, 0, cmd.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string cmdA(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, cmd.c_str(), -1, cmdA.data(), len, nullptr, nullptr);

    FILE* pipe = _popen(cmdA.c_str(), "r");
    if (!pipe) return false;
    char buf[256];
    while (fgets(buf, sizeof(buf), pipe)) {}
    return _pclose(pipe) == 0;
}

// Browse for ZIP file dialog
static std::wstring BrowseForZipFile() {
    wchar_t filename[MAX_PATH] = {};
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.hWnd;
    ofn.lpstrFilter = L"ZIP Archives\0*.zip\0All Files\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    ofn.lpstrTitle = L"Select Versscript ZIP Package";
    if (GetOpenFileNameW(&ofn)) {
        return filename;
    }
    return L"";
}

// ========================= Drawing Helpers =========================
static void FillRect(HDC hdc, int x, int y, int w, int h, COLORREF color) {
    HBRUSH br = CreateSolidBrush(color);
    RECT rc = { x, y, x + w, y + h };
    ::FillRect(hdc, &rc, br);
    DeleteObject(br);
}

static void DrawRoundRect(HDC hdc, int x, int y, int w, int h, int r, COLORREF fill, COLORREF border) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HBRUSH oldBr = (HBRUSH)SelectObject(hdc, br);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    RoundRect(hdc, x, y, x + w, y + h, r, r);
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(br);
    DeleteObject(pen);
}

static void DrawText(HDC hdc, const std::wstring& text, int x, int y, COLORREF color, HFONT font, UINT align = DT_LEFT) {
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    HFONT oldFont = (HFONT)SelectObject(hdc, font);
    RECT rc = { x, y, x + 2000, y + 200 };  // large rect, we clip manually
    ::DrawTextW(hdc, text.c_str(), -1, &rc, align | DT_NOCLIP | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
}

static SIZE MeasureText(HDC hdc, const std::wstring& text, HFONT font) {
    HFONT oldFont = (HFONT)SelectObject(hdc, font);
    SIZE sz;
    GetTextExtentPoint32W(hdc, text.c_str(), (int)text.length(), &sz);
    SelectObject(hdc, oldFont);
    return sz;
}

// ========================= Custom Button Drawing =========================
struct ButtonRect { int x, y, w, h; };

static ButtonRect g_buttons[6];  // max 6 buttons on screen
static int g_buttonCount = 0;

static void DrawButton(HDC hdc, int idx, const std::wstring& text, int x, int y, int w, int h,
                        bool primary = false, bool enabled = true) {
    if (idx < 6) {
        g_buttons[idx] = { x, y, w, h };
        if (idx >= g_buttonCount) g_buttonCount = idx + 1;
    }

    COLORREF fill, border, textColor;
    if (!enabled) {
        fill = Theme::BgCard;
        border = Theme::Border;
        textColor = Theme::TextDim;
    } else if (primary) {
        fill = (g.hoverButton == idx && g.buttonPressed) ? Theme::AccentPress :
               (g.hoverButton == idx) ? Theme::AccentHover : Theme::Accent;
        border = fill;
        textColor = Theme::White;
    } else {
        fill = (g.hoverButton == idx && g.buttonPressed) ? Theme::BgInput :
               (g.hoverButton == idx) ? Theme::BgHover : Theme::BgCard;
        border = Theme::Border;
        textColor = Theme::TextPrimary;
    }

    DrawRoundRect(hdc, x, y, w, h, 6, fill, border);
    
    // Center text
    SIZE sz = MeasureText(hdc, text, g.fontBody);
    int tx = x + (w - sz.cx) / 2;
    int ty = y + (h - sz.cy) / 2;
    DrawText(hdc, text, tx, ty, textColor, g.fontBody);
}

// ========================= Checkbox Drawing =========================
struct CheckboxItem {
    int x, y, w, h;
    bool* value;
    std::wstring label;
    std::wstring description;
    bool enabled;
};

static std::vector<CheckboxItem> g_checkboxes;

static void DrawCheckbox(HDC hdc, int x, int y, bool checked, bool enabled, const std::wstring& label,
                          const std::wstring& desc = L"") {
    int boxSize = 18;
    int boxY = y + 2;

    // Checkbox box
    COLORREF boxFill = checked ? Theme::CheckOn : Theme::BgInput;
    COLORREF boxBorder = checked ? Theme::CheckOn : Theme::CheckOff;
    if (!enabled) {
        boxFill = Theme::BgCard;
        boxBorder = Theme::TextDim;
    }
    DrawRoundRect(hdc, x, boxY, boxSize, boxSize, 4, boxFill, boxBorder);

    // Checkmark
    if (checked) {
        HPEN pen = CreatePen(PS_SOLID, 2, Theme::White);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        MoveToEx(hdc, x + 4, boxY + 9, nullptr);
        LineTo(hdc, x + 7, boxY + 13);
        LineTo(hdc, x + 14, boxY + 5);
        SelectObject(hdc, oldPen);
        DeleteObject(pen);
    }

    // Label
    COLORREF labelColor = enabled ? Theme::TextPrimary : Theme::TextDim;
    DrawText(hdc, label, x + boxSize + 10, y, labelColor, g.fontBold);

    // Description
    if (!desc.empty()) {
        DrawText(hdc, desc, x + boxSize + 10, y + 22, Theme::TextSecondary, g.fontSmall);
    }
}

// ========================= Page Drawing Functions =========================

static void DrawSidebar(HDC hdc, [[maybe_unused]] int totalW, int totalH) {
    int sideW = 240;
    FillRect(hdc, 0, 0, sideW, totalH, Theme::SidebarBg);

    // Versscript logo area
    DrawText(hdc, L"V", 30, 30, Theme::Accent, g.fontTitle);
    DrawText(hdc, L"Versscript", 70, 38, Theme::TextPrimary, g.fontSubtitle);
    DrawText(hdc, L"Language Installer", 70, 62, Theme::TextSecondary, g.fontSmall);

    // Version
    DrawText(hdc, L"v1.2.0", 30, 95, Theme::TextDim, g.fontSmall);

    // Separator line
    HPEN pen = CreatePen(PS_SOLID, 1, Theme::Border);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    MoveToEx(hdc, 20, 120, nullptr);
    LineTo(hdc, sideW - 20, 120);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);

    // Step indicators
    const wchar_t* defaultSteps[] = { L"Welcome", L"Components", L"Location", L"Installing", L"Complete" };
    const wchar_t* uninstallSteps[] = { L"Welcome", L"", L"", L"Uninstalling", L"Complete" };
    const wchar_t* updateSteps[] = { L"Welcome", L"Components", L"Location", L"Updating", L"Complete" };

    const wchar_t** steps = defaultSteps;
    if (g.installerMode == 2) steps = uninstallSteps;
    else if (g.installerMode == 1) steps = updateSteps;
    const wchar_t* icons[] = { L"\x2022", L"\x2022", L"\x2022", L"\x2022", L"\x2022" };

    for (int i = 0; i < 5; i++) {
        // Skip empty step labels (uninstall mode hides Components/Location)
        if (steps[i][0] == L'\0') continue;

        int sy = 140 + i * 44;
        COLORREF circleColor, textColor;

        if (i < g.currentPage) {
            circleColor = Theme::Success;
            textColor = Theme::TextSecondary;
        } else if (i == g.currentPage) {
            circleColor = Theme::Accent;
            textColor = Theme::TextPrimary;

            // Active indicator bar
            FillRect(hdc, 0, sy - 2, 3, 30, Theme::Accent);
        } else {
            circleColor = Theme::TextDim;
            textColor = Theme::TextDim;
        }

        // Step circle
        HBRUSH br = CreateSolidBrush(circleColor);
        HBRUSH oldBr = (HBRUSH)SelectObject(hdc, br);
        HPEN circlePen = CreatePen(PS_SOLID, 1, circleColor);
        HPEN oldP = (HPEN)SelectObject(hdc, circlePen);
        Ellipse(hdc, 30, sy + 4, 46, sy + 20);
        SelectObject(hdc, oldBr);
        SelectObject(hdc, oldP);
        DeleteObject(br);
        DeleteObject(circlePen);

        // Step number in circle (or checkmark for completed)
        if (i < g.currentPage) {
            // Checkmark for completed
            HPEN chkPen = CreatePen(PS_SOLID, 2, Theme::BgDark);
            HPEN oldChk = (HPEN)SelectObject(hdc, chkPen);
            MoveToEx(hdc, 34, sy + 12, nullptr);
            LineTo(hdc, 37, sy + 16);
            LineTo(hdc, 42, sy + 8);
            SelectObject(hdc, oldChk);
            DeleteObject(chkPen);
        } else {
            std::wstring num = std::to_wstring(i + 1);
            SIZE sz = MeasureText(hdc, num, g.fontSmall);
            DrawText(hdc, num, 38 - sz.cx / 2, sy + 4, (i == g.currentPage) ? Theme::White : Theme::BgDark, g.fontSmall);
        }

        DrawText(hdc, steps[i], 56, sy + 3, textColor, (i == g.currentPage) ? g.fontBold : g.fontBody);
    }

    // Footer
    DrawText(hdc, L"\xA9 2025 Lonidev", 30, totalH - 40, Theme::TextDim, g.fontSmall);

    // Separator right edge
    pen = CreatePen(PS_SOLID, 1, Theme::Border);
    oldPen = (HPEN)SelectObject(hdc, pen);
    MoveToEx(hdc, sideW, 0, nullptr);
    LineTo(hdc, sideW, totalH);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
}

static void DrawWelcomePage(HDC hdc, int cx, int cy) {
    int left = 270;
    g_buttonCount = 0;
    g_checkboxes.clear();

    if (g.existingInstallFound) {
        // Existing installation detected — show mode selection
        DrawText(hdc, L"Versscript Detected", left, 40, Theme::TextPrimary, g.fontTitle);
        DrawText(hdc, L"An existing Versscript installation was found on this system.",
                 left, 82, Theme::TextSecondary, g.fontBody);

        // Existing info card
        int cardY = 130;
        int cardW = cx - left - 40;
        DrawRoundRect(hdc, left, cardY, cardW, 70, 8, Theme::BgCard, Theme::Border);
        DrawText(hdc, L"\x2714  Installed Version: " + g.existingVersion,
                 left + 20, cardY + 12, Theme::Success, g.fontBold);
        DrawText(hdc, g.existingInstallDir,
                 left + 20, cardY + 38, Theme::TextDim, g.fontSmall);

        // Mode selection
        int modeY = cardY + 95;
        DrawText(hdc, L"What would you like to do?", left, modeY, Theme::TextPrimary, g.fontBold);
        modeY += 34;

        // Mode radio-style checkboxes (drawn as cards)
        struct ModeOption {
            const wchar_t* icon;
            const wchar_t* title;
            const wchar_t* desc;
        } modes[] = {
            { L"\x21BB", L"Update Versscript",    L"Update to the latest version, preserving your settings" },
            { L"\x2716", L"Uninstall Versscript",  L"Remove Versscript and all components from this system" },
            { L"\x2699", L"Reinstall / Modify",    L"Fresh install or change installed components" },
        };

        for (int i = 0; i < 3; i++) {
            int y = modeY + i * 75;
            bool selected = (g.installerMode == (i == 0 ? 1 : (i == 1 ? 2 : 0)));
            COLORREF fill = selected ? Theme::BgInput : Theme::BgCard;
            COLORREF border = selected ? Theme::Accent : Theme::Border;

            DrawRoundRect(hdc, left, y, cardW, 62, 8, fill, border);

            if (selected) {
                // Selection indicator
                HBRUSH br = CreateSolidBrush(Theme::Accent);
                HBRUSH oldBr = (HBRUSH)SelectObject(hdc, br);
                HPEN pen = CreatePen(PS_SOLID, 1, Theme::Accent);
                HPEN oldP = (HPEN)SelectObject(hdc, pen);
                RoundRect(hdc, left, y, left + 4, y + 62, 2, 2);
                SelectObject(hdc, oldBr);
                SelectObject(hdc, oldP);
                DeleteObject(br);
                DeleteObject(pen);
            }

            DrawText(hdc, modes[i].icon, left + 20, y + 12, selected ? Theme::Accent : Theme::TextDim, g.fontBody);
            DrawText(hdc, modes[i].title, left + 48, y + 10, Theme::TextPrimary, g.fontBold);
            DrawText(hdc, modes[i].desc, left + 48, y + 34, Theme::TextSecondary, g.fontSmall);

            // Store clickable region as checkbox
            bool* modeVal = nullptr;
            // We'll use a special hit area for mode selection — handled in WM_LBUTTONUP
            g_checkboxes.push_back({ left, y, cardW, 62, nullptr,
                                     modes[i].title, modes[i].desc, true });
        }
    } else {
        // Fresh install — original welcome screen
        DrawText(hdc, L"Welcome to Versscript", left, 40, Theme::TextPrimary, g.fontTitle);
        DrawText(hdc, L"The modern scripting language for creative developers",
                 left, 82, Theme::TextSecondary, g.fontBody);

        // Feature cards
        int cardY = 130;
        int cardW = cx - left - 40;
        int cardH = 70;

        struct Feature {
            const wchar_t* icon;
            const wchar_t* title;
            const wchar_t* desc;
        } features[] = {
            { L"\x25B6", L"Fast & Lightweight",    L"C++20 powered runtime with 500+ built-in functions" },
            { L"\x2699", L"95+ Modules",           L"File I/O, HTTP, crypto, window, server, and more" },
            { L"\x270E", L"VS Code Integration",   L"Syntax highlighting, autocomplete, and IntelliSense" },
            { L"\x2615", L"Easy to Learn",         L"Clean syntax inspired by modern languages" },
        };

        for (int i = 0; i < 4; i++) {
            int y = cardY + i * (cardH + 12);
            DrawRoundRect(hdc, left, y, cardW, cardH, 8, Theme::BgCard, Theme::Border);

            // Icon circle
            HBRUSH iconBr = CreateSolidBrush(Theme::Accent);
            HBRUSH oldBr = (HBRUSH)SelectObject(hdc, iconBr);
            HPEN iconPen = CreatePen(PS_SOLID, 1, Theme::Accent);
            HPEN oldP = (HPEN)SelectObject(hdc, iconPen);
            Ellipse(hdc, left + 16, y + 17, left + 50, y + 51);
            SelectObject(hdc, oldBr);
            SelectObject(hdc, oldP);
            DeleteObject(iconBr);
            DeleteObject(iconPen);

            DrawText(hdc, features[i].icon, left + 25, y + 20, Theme::White, g.fontBody);
            DrawText(hdc, features[i].title, left + 66, y + 14, Theme::TextPrimary, g.fontBold);
            DrawText(hdc, features[i].desc, left + 66, y + 38, Theme::TextSecondary, g.fontSmall);
        }

        // System info
        int infoY = cardY + 4 * (cardH + 12) + 10;
        if (!IsAdmin()) {
            DrawText(hdc, L"\x26A0  This installer requires administrator privileges.",
                     left, infoY, Theme::Warning, g.fontSmall);
            DrawText(hdc, L"Click 'Next' to restart as administrator.",
                     left, infoY + 20, Theme::TextDim, g.fontSmall);
        } else {
            DrawText(hdc, L"\x2714  Running with administrator privileges",
                     left, infoY, Theme::Success, g.fontSmall);
        }
    }

    // Buttons
    int btnY = cy - 60;
    DrawButton(hdc, 0, L"Next", cx - 140, btnY, 110, 38, true, true);
    DrawButton(hdc, 1, L"Cancel", cx - 260, btnY, 110, 38, false, true);
}

static void DrawComponentsPage(HDC hdc, int cx, int cy) {
    int left = 270;
    g_buttonCount = 0;
    g_checkboxes.clear();

    DrawText(hdc, L"Select Components", left, 40, Theme::TextPrimary, g.fontTitle);
    DrawText(hdc, L"Choose what to install with Versscript",
             left, 76, Theme::TextSecondary, g.fontBody);

    // Scrollable content area
    int contentTop = 110;
    int contentBottom = cy - 70;
    int contentH = contentBottom - contentTop;

    // Calculate total content height
    int spacing = 46;
    int sectionGap = 6;
    int headerH = 24;
    int statusH = 22;
    int totalContentH = 3 * spacing + sectionGap + headerH + statusH + spacing + sectionGap + 8 + headerH + 4 * spacing
                      + sectionGap + 8 + headerH + spacing + (g.installFromZip ? 46 : 0);
    bool needsScroll = totalContentH > contentH;

    // Clamp scroll offset
    if (needsScroll) {
        int maxScroll = totalContentH - contentH + 10;
        if (g.scrollOffset < 0) g.scrollOffset = 0;
        if (g.scrollOffset > maxScroll) g.scrollOffset = maxScroll;
    } else {
        g.scrollOffset = 0;
    }

    // Clip content area
    HRGN clipRgn = CreateRectRgn(left, contentTop, cx - 10, contentBottom);
    SelectClipRgn(hdc, clipRgn);

    int y = contentTop - g.scrollOffset;

    // Checkboxes
    auto addCheck = [&](bool* val, const std::wstring& label, const std::wstring& desc, bool enabled = true) {
        DrawCheckbox(hdc, left + 10, y, *val, enabled, label, desc);
        g_checkboxes.push_back({ left + 10, y, 500, 40, val, label, desc, enabled });
        y += spacing;
    };

    addCheck(&g.installLanguage, L"Versscript Language Runtime",
             L"Core runtime, compiler, and REPL (verss.exe) \x2014 Required", true);

    addCheck(&g.installExamples, L"Example Scripts",
             L"Calculator, GUI demos, test scripts, and more");

    addCheck(&g.installDocs, L"Documentation",
             L"Language reference, module docs, and permissions guide");

    y += sectionGap;

    // VS Code section header
    DrawText(hdc, L"IDE Integration", left + 10, y, Theme::Accent, g.fontBold);
    y += headerH;

    if (g.vscodeDetected) {
        DrawText(hdc, L"\x2714  VS Code detected", left + 10, y, Theme::Success, g.fontSmall);
    } else {
        DrawText(hdc, L"\x2716  VS Code not detected", left + 10, y, Theme::Warning, g.fontSmall);
    }
    y += statusH;

    addCheck(&g.installVSCode, L"VS Code Extension",
             g.vscodeDetected ? L"Syntax highlighting, autocomplete, IntelliSense"
                              : L"VS Code not found \x2014 install VS Code first",
             g.vscodeDetected);

    y += sectionGap + 8;

    // System Integration section
    DrawText(hdc, L"System Integration", left + 10, y, Theme::Accent, g.fontBold);
    y += headerH;

    addCheck(&g.addToPath, L"Add to System PATH",
             L"Run 'verss' from any terminal window");

    addCheck(&g.registerFileAssoc, L"Register File Associations",
             L"Associate .vs and .verss files with Versscript");

    addCheck(&g.createStartMenu, L"Create Start Menu Entry",
             L"Add Versscript to Start Menu programs");

    addCheck(&g.createDesktopShortcut, L"Create Desktop Shortcut",
             L"Add a shortcut to Versscript REPL on the Desktop");

    y += sectionGap + 8;

    // Advanced Build Options section
    DrawText(hdc, L"Advanced Build Options", left + 10, y, Theme::Accent, g.fontBold);
    y += headerH;

    addCheck(&g.installFromZip, L"Install from ZIP Package",
             L"Use a pre-built ZIP archive instead of the bundled files");

    if (g.installFromZip) {
        // Show ZIP path and Browse button
        int pathW = cx - left - 200;
        std::wstring displayPath = g.zipPath.empty() ? L"No ZIP file selected..." : g.zipPath;
        COLORREF pathColor = g.zipPath.empty() ? Theme::TextDim : Theme::TextPrimary;
        DrawRoundRect(hdc, left + 30, y, pathW, 32, 4, Theme::BgInput, Theme::Border);
        DrawText(hdc, displayPath, left + 40, y + 7, pathColor, g.fontSmall);

        // Browse button for ZIP
        DrawButton(hdc, 4, L"Browse...", left + pathW + 40, y, 100, 32, false);
        y += 46;
    }

    // Remove clip region
    SelectClipRgn(hdc, nullptr);
    DeleteObject(clipRgn);

    // Draw scrollbar if needed
    if (needsScroll) {
        int sbX = cx - 22;
        int sbH = contentH;
        int sbTop = contentTop;

        // Track
        DrawRoundRect(hdc, sbX, sbTop, 8, sbH, 4, Theme::BgInput, Theme::BgInput);

        // Thumb
        int thumbH = (int)((double)contentH / totalContentH * sbH);
        if (thumbH < 30) thumbH = 30;
        int thumbY = sbTop + (int)((double)g.scrollOffset / (totalContentH - contentH + 10) * (sbH - thumbH));
        DrawRoundRect(hdc, sbX, thumbY, 8, thumbH, 4, Theme::TextDim, Theme::TextDim);
    }

    // Buttons
    int btnY = cy - 60;
    DrawButton(hdc, 0, L"Next", cx - 140, btnY, 110, 38, true);
    DrawButton(hdc, 1, L"Back", cx - 260, btnY, 110, 38, false);
    DrawButton(hdc, 2, L"Cancel", left, btnY, 110, 38, false);
}

static void DrawLocationPage(HDC hdc, int cx, int cy) {
    int left = 270;
    g_buttonCount = 0;
    g_checkboxes.clear();

    DrawText(hdc, L"Installation Location", left, 40, Theme::TextPrimary, g.fontTitle);
    DrawText(hdc, L"Choose where to install Versscript",
             left, 82, Theme::TextSecondary, g.fontBody);

    int y = 140;

    // Location label
    DrawText(hdc, L"Install directory:", left + 10, y, Theme::TextPrimary, g.fontBold);
    y += 30;

    // Path input box
    int pathW = cx - left - 170;
    DrawRoundRect(hdc, left + 10, y, pathW, 36, 4, Theme::BgInput, Theme::Border);
    DrawText(hdc, g.installDir, left + 20, y + 8, Theme::TextPrimary, g.fontBody);

    // Browse button
    DrawButton(hdc, 3, L"Browse...", left + pathW + 20, y, 110, 36, false);
    y += 60;

    // Disk space info
    try {
        auto spaceInfo = fs::space(fs::path(g.installDir).root_path());
        double freeGB = (double)spaceInfo.available / (1024.0 * 1024.0 * 1024.0);
        std::wstring spaceText = L"Available disk space: " + std::to_wstring((int)freeGB) + L" GB";
        DrawText(hdc, spaceText, left + 10, y, Theme::TextSecondary, g.fontSmall);
    } catch (...) {
        DrawText(hdc, L"Could not determine available disk space", left + 10, y, Theme::Warning, g.fontSmall);
    }
    y += 25;

    DrawText(hdc, L"Required space: ~5 MB", left + 10, y, Theme::TextSecondary, g.fontSmall);
    y += 50;

    // Installation summary
    DrawText(hdc, L"Installation Summary", left + 10, y, Theme::Accent, g.fontBold);
    y += 30;

    auto summaryItem = [&](const std::wstring& label, bool enabled) {
        std::wstring icon = enabled ? L"\x2714" : L"\x2716";
        COLORREF color = enabled ? Theme::Success : Theme::TextDim;
        DrawText(hdc, icon + L"  " + label, left + 20, y, color, g.fontBody);
        y += 26;
    };

    summaryItem(L"Versscript Runtime", g.installLanguage);
    summaryItem(L"Example Scripts", g.installExamples);
    summaryItem(L"Documentation", g.installDocs);
    summaryItem(L"VS Code Extension", g.installVSCode && g.vscodeDetected);
    summaryItem(L"Add to PATH", g.addToPath);
    summaryItem(L"File Associations", g.registerFileAssoc);
    summaryItem(L"Start Menu Entry", g.createStartMenu);
    summaryItem(L"Desktop Shortcut", g.createDesktopShortcut);

    // Buttons
    int btnY = cy - 60;
    DrawButton(hdc, 0, L"Install", cx - 140, btnY, 110, 38, true);
    DrawButton(hdc, 1, L"Back", cx - 260, btnY, 110, 38, false);
    DrawButton(hdc, 2, L"Cancel", left, btnY, 110, 38, false);
}

static void DrawInstallingPage(HDC hdc, int cx, int cy) {
    int left = 270;
    g_buttonCount = 0;
    g_checkboxes.clear();

    std::wstring pageTitle, pageDesc;
    if (g.installerMode == 2) {
        pageTitle = L"Uninstalling Versscript";
        pageDesc = L"Please wait while Versscript is being removed...";
    } else if (g.installerMode == 1) {
        pageTitle = L"Updating Versscript";
        pageDesc = L"Please wait while Versscript is being updated...";
    } else {
        pageTitle = L"Installing Versscript";
        pageDesc = L"Please wait while Versscript is being installed...";
    }

    DrawText(hdc, pageTitle, left, 40, Theme::TextPrimary, g.fontTitle);
    DrawText(hdc, pageDesc, left, 82, Theme::TextSecondary, g.fontBody);

    int y = 150;
    int barW = cx - left - 60;

    // Overall progress bar
    DrawText(hdc, L"Overall Progress", left + 10, y, Theme::TextPrimary, g.fontBold);
    y += 30;

    // Progress bar background
    DrawRoundRect(hdc, left + 10, y, barW, 24, 12, Theme::ProgressBg, Theme::ProgressBg);

    // Progress bar fill
    int fillW = (int)((double)g.progress * barW / 100.0);
    if (fillW > 0) {
        // Clip to rounded rect
        HRGN rgn = CreateRoundRectRgn(left + 10, y, left + 10 + fillW, y + 24, 12, 12);
        SelectClipRgn(hdc, rgn);
        DrawRoundRect(hdc, left + 10, y, barW, 24, 12, Theme::ProgressFill, Theme::ProgressFill);
        SelectClipRgn(hdc, nullptr);
        DeleteObject(rgn);
    }

    // Progress percentage
    std::wstring pctText = std::to_wstring((int)g.progress) + L"%";
    SIZE pctSize = MeasureText(hdc, pctText, g.fontSmall);
    DrawText(hdc, pctText, left + 10 + barW / 2 - pctSize.cx / 2, y + 4, Theme::White, g.fontSmall);
    y += 50;

    // Status text
    DrawText(hdc, g.statusText, left + 10, y, Theme::TextSecondary, g.fontBody);
    y += 40;

    // Install log (last 10 entries)
    DrawRoundRect(hdc, left + 10, y, barW, cy - y - 80, 8, Theme::BgCard, Theme::Border);
    int logY = y + 10;
    int startIdx = g.installLog.size() > 12 ? (int)(g.installLog.size() - 12) : 0;
    for (int i = startIdx; i < (int)g.installLog.size() && logY < cy - 100; i++) {
        COLORREF logColor = Theme::TextSecondary;
        if (g.installLog[i].find(L"\x2714") != std::wstring::npos) logColor = Theme::Success;
        else if (g.installLog[i].find(L"\x2716") != std::wstring::npos) logColor = Theme::Error;
        else if (g.installLog[i].find(L"\x26A0") != std::wstring::npos) logColor = Theme::Warning;

        DrawText(hdc, g.installLog[i], left + 22, logY, logColor, g.fontSmall);
        logY += 20;
    }
}

static void DrawCompletePage(HDC hdc, int cx, int cy) {
    int left = 270;
    g_buttonCount = 0;
    g_checkboxes.clear();

    if (g.installSuccess) {
        // Success icon (large circle with checkmark)
        int iconX = left + (cx - left) / 2 - 35;
        int iconY = 60;
        HBRUSH br = CreateSolidBrush(Theme::Success);
        HBRUSH oldBr = (HBRUSH)SelectObject(hdc, br);
        HPEN pen = CreatePen(PS_SOLID, 1, Theme::Success);
        HPEN oldP = (HPEN)SelectObject(hdc, pen);
        Ellipse(hdc, iconX, iconY, iconX + 70, iconY + 70);
        SelectObject(hdc, oldBr);
        SelectObject(hdc, oldP);
        DeleteObject(br);
        DeleteObject(pen);

        // checkmark in circle
        HPEN chkPen = CreatePen(PS_SOLID, 4, Theme::BgDark);
        HPEN oldChk = (HPEN)SelectObject(hdc, chkPen);
        MoveToEx(hdc, iconX + 18, iconY + 36, nullptr);
        LineTo(hdc, iconX + 30, iconY + 50);
        LineTo(hdc, iconX + 52, iconY + 22);
        SelectObject(hdc, oldChk);
        DeleteObject(chkPen);

        std::wstring titleText, descText;
        if (g.installerMode == 2) {
            titleText = L"Uninstallation Complete!";
            descText = L"Versscript has been successfully removed from your system.";
        } else if (g.installerMode == 1) {
            titleText = L"Update Complete!";
            descText = L"Versscript has been successfully updated on your system.";
        } else {
            titleText = L"Installation Complete!";
            descText = L"Versscript has been successfully installed on your system.";
        }

        DrawText(hdc, titleText, left, 160, Theme::TextPrimary, g.fontTitle);
        DrawText(hdc, descText, left, 200, Theme::TextSecondary, g.fontBody);

        int y = 260;

        if (g.installerMode != 2) {
            // Show tips for install/update only
            DrawText(hdc, L"Getting Started", left + 10, y, Theme::Accent, g.fontBold);
            y += 36;

            struct Tip { const wchar_t* cmd; const wchar_t* desc; };
            Tip tips[] = {
                { L"verss run script.vs",     L"Run a Versscript file" },
                { L"verss repl",              L"Start interactive REPL" },
                { L"verss compile script.vs", L"Compile to executable" },
                { L"verss --help",            L"Show help and commands" },
            };
            for (auto& tip : tips) {
                DrawRoundRect(hdc, left + 10, y, cx - left - 60, 40, 6, Theme::BgCard, Theme::Border);
                DrawText(hdc, tip.cmd, left + 24, y + 4, Theme::Accent, g.fontBold);
                DrawText(hdc, tip.desc, left + 24, y + 22, Theme::TextDim, g.fontSmall);
                y += 50;
            }

            y += 10;
            DrawText(hdc, L"\x26A0  Please restart your terminal for PATH changes to take effect.",
                     left, y, Theme::Warning, g.fontSmall);
        } else {
            DrawText(hdc, L"All Versscript files, registry entries, and shortcuts have been removed.",
                     left, y, Theme::TextSecondary, g.fontBody);
            y += 30;
            DrawText(hdc, L"Thank you for using Versscript!",
                     left, y, Theme::TextDim, g.fontBody);
        }
    } else {
        DrawText(hdc, L"Installation Failed", left, 60, Theme::Error, g.fontTitle);
        DrawText(hdc, L"An error occurred during installation. Please check the log below.",
                 left, 100, Theme::TextSecondary, g.fontBody);

        // Show last log entries
        int y = 160;
        DrawRoundRect(hdc, left + 10, y, cx - left - 60, cy - y - 80, 8, Theme::BgCard, Theme::Border);
        int logY = y + 10;
        for (auto& entry : g.installLog) {
            if (logY > cy - 100) break;
            COLORREF c = entry.find(L"\x2716") != std::wstring::npos ? Theme::Error : Theme::TextSecondary;
            DrawText(hdc, entry, left + 22, logY, c, g.fontSmall);
            logY += 20;
        }
    }

    // Buttons
    int btnY = cy - 60;
    DrawButton(hdc, 0, L"Finish", cx - 140, btnY, 110, 38, true);
}

// ========================= Main Paint =========================
static void PaintWindow(HDC hdc, int cx, int cy) {
    // Background
    FillRect(hdc, 0, 0, cx, cy, Theme::BgDark);

    // Sidebar
    DrawSidebar(hdc, cx, cy);

    // Content area
    switch (g.currentPage) {
        case 0: DrawWelcomePage(hdc, cx, cy); break;
        case 1: DrawComponentsPage(hdc, cx, cy); break;
        case 2: DrawLocationPage(hdc, cx, cy); break;
        case 3: DrawInstallingPage(hdc, cx, cy); break;
        case 4: DrawCompletePage(hdc, cx, cy); break;
    }
}

// ========================= Installation Logic =========================

static bool CopyDir(const fs::path& src, const fs::path& dst) {
    try {
        fs::create_directories(dst);
        for (auto& entry : fs::directory_iterator(src)) {
            auto dest = dst / entry.path().filename();
            if (entry.is_directory()) {
                CopyDir(entry.path(), dest);
            } else {
                fs::copy_file(entry.path(), dest, fs::copy_options::overwrite_existing);
            }
        }
        return true;
    } catch (...) {
        return false;
    }
}

static void DoUninstall() {
    g.isInstalling = true;
    g.installSuccess = true;
    g.progress = 0;
    g.installLog.clear();

    auto setProgress = [](int pct, const std::wstring& msg) {
        g.progress = pct;
        g.statusText = msg;
        AddLog(msg);
        InvalidateRect(g.hWnd, nullptr, FALSE);
        Sleep(120);
    };

    fs::path installDir = g.existingInstallDir.empty() ? g.installDir : g.existingInstallDir;
    fs::path binDir = installDir / L"bin";

    setProgress(5, L"Starting Versscript uninstallation...");

    // ---- Remove file associations ----
    setProgress(10, L"Removing file associations...");
    {
        RegDeleteTreeW(HKEY_CLASSES_ROOT, L".vs");
        RegDeleteTreeW(HKEY_CLASSES_ROOT, L".verss");
        RegDeleteTreeW(HKEY_CLASSES_ROOT, L"VersscriptFile");
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
        setProgress(20, L"\x2714  Removed file associations");
    }

    // ---- Remove from PATH ----
    setProgress(25, L"Removing from system PATH...");
    {
        HKEY hKey;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment",
            0, KEY_READ | KEY_WRITE, &hKey) == ERROR_SUCCESS) {

            wchar_t pathData[32768] = {};
            DWORD pathSize = sizeof(pathData);
            DWORD type = REG_EXPAND_SZ;
            RegQueryValueExW(hKey, L"Path", nullptr, &type, (LPBYTE)pathData, &pathSize);

            std::wstring currentPath = pathData;
            std::wstring binPath = binDir.wstring();

            // Remove binPath from PATH (case-insensitive)
            std::wstring pathLower = currentPath;
            std::wstring binLower = binPath;
            for (auto& c : pathLower) c = towlower(c);
            for (auto& c : binLower) c = towlower(c);

            auto pos = pathLower.find(binLower);
            if (pos != std::wstring::npos) {
                std::wstring newPath = currentPath;
                // Remove the entry and any adjacent semicolons
                size_t endPos = pos + binPath.size();
                if (endPos < newPath.size() && newPath[endPos] == L';') endPos++;
                else if (pos > 0 && newPath[pos - 1] == L';') pos--;
                newPath.erase(pos, endPos - pos);

                RegSetValueExW(hKey, L"Path", 0, REG_EXPAND_SZ,
                    (const BYTE*)newPath.c_str(), (DWORD)((newPath.size() + 1) * sizeof(wchar_t)));
                SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                    (LPARAM)L"Environment", SMTO_ABORTIFHUNG, 5000, nullptr);
                setProgress(35, L"\x2714  Removed from system PATH");
            } else {
                setProgress(35, L"\x2714  Not found in system PATH");
            }
            RegCloseKey(hKey);
        }
    }

    // ---- Remove Start Menu entry ----
    setProgress(40, L"Removing Start Menu entry...");
    {
        wchar_t* startMenuPath = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_CommonPrograms, 0, nullptr, &startMenuPath))) {
            fs::path menuDir = fs::path(startMenuPath) / L"Versscript";
            CoTaskMemFree(startMenuPath);
            try {
                if (fs::exists(menuDir)) {
                    fs::remove_all(menuDir);
                    setProgress(50, L"\x2714  Removed Start Menu entry");
                } else {
                    setProgress(50, L"\x2714  No Start Menu entry found");
                }
            } catch (...) {
                setProgress(50, L"\x26A0  Could not remove Start Menu entry");
            }
        }
    }

    // ---- Remove Desktop shortcut ----
    setProgress(55, L"Removing desktop shortcut...");
    {
        wchar_t* desktopPath = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_PublicDesktop, 0, nullptr, &desktopPath))) {
            fs::path lnk = fs::path(desktopPath) / L"Versscript REPL.lnk";
            CoTaskMemFree(desktopPath);
            try {
                if (fs::exists(lnk)) {
                    fs::remove(lnk);
                    setProgress(65, L"\x2714  Removed desktop shortcut");
                } else {
                    setProgress(65, L"\x2714  No desktop shortcut found");
                }
            } catch (...) {
                setProgress(65, L"\x26A0  Could not remove desktop shortcut");
            }
        }
    }

    // ---- Remove installation directory ----
    setProgress(70, L"Removing installation files...");
    {
        try {
            if (fs::exists(installDir)) {
                fs::remove_all(installDir);
                setProgress(85, L"\x2714  Removed installation directory");
            } else {
                setProgress(85, L"\x2714  Installation directory not found");
            }
        } catch (...) {
            setProgress(85, L"\x26A0  Could not fully remove installation directory");
        }
    }

    // ---- Remove registry uninstall entry ----
    setProgress(90, L"Removing registry entries...");
    {
        RegDeleteTreeW(HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Versscript");
        setProgress(95, L"\x2714  Removed registry entries");
    }

    setProgress(100, L"\x2714  Versscript has been uninstalled successfully!");
    g.installDone = true;
}

static void DoInstall() {
    g.isInstalling = true;
    g.installSuccess = true;
    g.progress = 0;
    g.installLog.clear();

    auto setProgress = [](int pct, const std::wstring& msg) {
        g.progress = pct;
        g.statusText = msg;
        AddLog(msg);
        InvalidateRect(g.hWnd, nullptr, FALSE);
        Sleep(120); // Small delay for visual feedback
    };

    fs::path installDir = g.installDir;
    fs::path binDir = installDir / L"bin";
    fs::path srcDir = g.sourceDir;

    // If installing from ZIP, extract it first and use extracted dir as source
    fs::path tempExtractDir;
    if (g.installFromZip && !g.zipPath.empty()) {
        setProgress(2, L"Extracting ZIP package...");
        wchar_t tempPath[MAX_PATH];
        GetTempPathW(MAX_PATH, tempPath);
        tempExtractDir = fs::path(tempPath) / L"VersscriptZipExtract";

        // Clean up any previous extraction
        try { fs::remove_all(tempExtractDir); } catch (...) {}

        if (ExtractZip(g.zipPath, tempExtractDir.wstring())) {
            setProgress(5, L"\x2714  Extracted ZIP package");
            // Use extracted directory as the source
            // Check if the ZIP has a single root folder or direct contents
            int dirCount = 0;
            fs::path singleDir;
            for (auto& entry : fs::directory_iterator(tempExtractDir)) {
                if (entry.is_directory()) { singleDir = entry.path(); dirCount++; }
            }
            if (dirCount == 1) {
                srcDir = singleDir; // ZIP had a single root folder
            } else {
                srcDir = tempExtractDir;
            }
        } else {
            setProgress(5, L"\x2716  Failed to extract ZIP package");
            g.installSuccess = false;
            g.installDone = true;
            return;
        }
    }

    setProgress(5, L"Creating installation directory...");

    try {
        fs::create_directories(binDir);
        setProgress(8, L"\x2714  Created " + installDir.wstring());
    } catch (...) {
        setProgress(8, L"\x2716  Failed to create installation directory");
        g.installSuccess = false;
        g.installDone = true;
        return;
    }

    // ---- Copy verss.exe ----
    if (g.installLanguage) {
        setProgress(10, L"Installing Versscript runtime...");
        fs::path srcExe = srcDir / L"build" / L"verss.exe";
        if (fs::exists(srcExe)) {
            try {
                fs::copy_file(srcExe, binDir / L"verss.exe", fs::copy_options::overwrite_existing);
                setProgress(25, L"\x2714  Installed verss.exe");
            } catch (const std::exception& e) {
                std::string err = e.what();
                setProgress(25, L"\x2716  Failed to copy verss.exe");
                g.installSuccess = false;
            }
        } else {
            setProgress(25, L"\x2716  verss.exe not found in build directory");
            g.installSuccess = false;
        }
    }

    // ---- Copy Examples ----
    if (g.installExamples) {
        setProgress(30, L"Installing example scripts...");
        fs::path examplesDir = srcDir / L"examples";
        if (fs::exists(examplesDir)) {
            fs::path destExamples = installDir / L"examples";
            try {
                fs::create_directories(destExamples);
                int count = 0;
                for (auto& f : fs::directory_iterator(examplesDir)) {
                    if (f.path().extension() == L".vs") {
                        fs::copy_file(f.path(), destExamples / f.path().filename(), fs::copy_options::overwrite_existing);
                        count++;
                    }
                }
                setProgress(40, L"\x2714  Installed " + std::to_wstring(count) + L" example scripts");
            } catch (...) {
                setProgress(40, L"\x26A0  Some examples could not be copied");
            }
        } else {
            setProgress(40, L"\x26A0  Examples directory not found");
        }
    } else {
        setProgress(40, L"Skipping examples");
    }

    // ---- Copy Documentation ----
    if (g.installDocs) {
        setProgress(45, L"Installing documentation...");
        fs::path docsDir = srcDir / L"docs";
        if (fs::exists(docsDir)) {
            fs::path destDocs = installDir / L"docs";
            try {
                CopyDir(docsDir, destDocs);
                setProgress(50, L"\x2714  Installed documentation");
            } catch (...) {
                setProgress(50, L"\x26A0  Some docs could not be copied");
            }
        }
    } else {
        setProgress(50, L"Skipping documentation");
    }

    // ---- Install VS Code Extension ----
    if (g.installVSCode && g.vscodeDetected) {
        setProgress(55, L"Installing VS Code extension...");

        // Find the .vsix file
        fs::path vsixDir = srcDir / L"vscode-extension";
        std::wstring vsixFile;
        if (fs::exists(vsixDir)) {
            // Find latest .vsix
            for (auto& f : fs::directory_iterator(vsixDir)) {
                if (f.path().extension() == L".vsix") {
                    vsixFile = f.path().wstring();
                }
            }
        }

        if (!vsixFile.empty()) {
            // Use 'code --install-extension' command
            std::wstring cmd = L"code --install-extension \"" + vsixFile + L"\" --force";
            // Convert wide to narrow using WideCharToMultiByte
            int len = WideCharToMultiByte(CP_UTF8, 0, cmd.c_str(), -1, nullptr, 0, nullptr, nullptr);
            std::string cmdA(len, '\0');
            WideCharToMultiByte(CP_UTF8, 0, cmd.c_str(), -1, cmdA.data(), len, nullptr, nullptr);

            FILE* pipe = _popen(cmdA.c_str(), "r");
            if (pipe) {
                char buf[256];
                std::string output;
                while (fgets(buf, sizeof(buf), pipe)) output += buf;
                int ret = _pclose(pipe);
                if (ret == 0) {
                    setProgress(65, L"\x2714  Installed VS Code extension");
                } else {
                    setProgress(65, L"\x26A0  VS Code extension install returned code " + std::to_wstring(ret));
                }
            } else {
                setProgress(65, L"\x26A0  Could not run 'code' command");
            }
        } else {
            setProgress(65, L"\x26A0  No .vsix file found in vscode-extension/");
        }
    } else {
        setProgress(65, L"Skipping VS Code extension");
    }

    // ---- Add to PATH ----
    if (g.addToPath) {
        setProgress(70, L"Adding Versscript to system PATH...");

        HKEY hKey;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment",
            0, KEY_READ | KEY_WRITE, &hKey) == ERROR_SUCCESS) {

            wchar_t pathData[32768] = {};
            DWORD pathSize = sizeof(pathData);
            DWORD type = REG_EXPAND_SZ;
            RegQueryValueExW(hKey, L"Path", nullptr, &type, (LPBYTE)pathData, &pathSize);

            std::wstring currentPath = pathData;
            std::wstring binPath = binDir.wstring();

            // Check if already in PATH (case-insensitive)
            std::wstring pathLower = currentPath;
            std::wstring binLower = binPath;
            for (auto& c : pathLower) c = towlower(c);
            for (auto& c : binLower) c = towlower(c);

            if (pathLower.find(binLower) == std::wstring::npos) {
                std::wstring newPath = currentPath;
                if (!newPath.empty() && newPath.back() != L';') newPath += L';';
                newPath += binPath;
                RegSetValueExW(hKey, L"Path", 0, REG_EXPAND_SZ,
                    (const BYTE*)newPath.c_str(), (DWORD)((newPath.size() + 1) * sizeof(wchar_t)));
                setProgress(75, L"\x2714  Added to system PATH");
                // Broadcast change
                SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                    (LPARAM)L"Environment", SMTO_ABORTIFHUNG, 5000, nullptr);
            } else {
                setProgress(75, L"\x2714  Already in system PATH");
            }
            RegCloseKey(hKey);
        } else {
            setProgress(75, L"\x26A0  Could not modify system PATH (access denied?)");
        }
    } else {
        setProgress(75, L"Skipping PATH modification");
    }

    // ---- File Associations ----
    if (g.registerFileAssoc) {
        setProgress(80, L"Registering file associations...");

        HKEY hKey;
        std::wstring verssExe = (binDir / L"verss.exe").wstring();

        // .vs extension
        if (RegCreateKeyExW(HKEY_CLASSES_ROOT, L".vs", 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {
            RegSetValueExW(hKey, nullptr, 0, REG_SZ, (const BYTE*)L"VersscriptFile", 30);
            RegCloseKey(hKey);
        }
        // .verss extension
        if (RegCreateKeyExW(HKEY_CLASSES_ROOT, L".verss", 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {
            RegSetValueExW(hKey, nullptr, 0, REG_SZ, (const BYTE*)L"VersscriptFile", 30);
            RegCloseKey(hKey);
        }
        // VersscriptFile type
        if (RegCreateKeyExW(HKEY_CLASSES_ROOT, L"VersscriptFile", 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {
            RegSetValueExW(hKey, nullptr, 0, REG_SZ, (const BYTE*)L"Versscript File", 32);
            RegCloseKey(hKey);
        }
        // Shell open command
        std::wstring cmdKey = L"VersscriptFile\\shell\\open\\command";
        if (RegCreateKeyExW(HKEY_CLASSES_ROOT, cmdKey.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {
            std::wstring openCmd = L"\"" + verssExe + L"\" run \"%1\"";
            RegSetValueExW(hKey, nullptr, 0, REG_SZ, (const BYTE*)openCmd.c_str(), (DWORD)((openCmd.size() + 1) * sizeof(wchar_t)));
            RegCloseKey(hKey);
        }

        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
        setProgress(85, L"\x2714  Registered .vs and .verss file associations");
    } else {
        setProgress(85, L"Skipping file associations");
    }

    // ---- Create Start Menu Entry ----
    if (g.createStartMenu) {
        setProgress(88, L"Creating Start Menu entry...");

        wchar_t* startMenuPath = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_CommonPrograms, 0, nullptr, &startMenuPath))) {
            fs::path menuDir = fs::path(startMenuPath) / L"Versscript";
            CoTaskMemFree(startMenuPath);
            try {
                fs::create_directories(menuDir);

                // Create shortcut using COM
                CoInitialize(nullptr);
                IShellLinkW* psl = nullptr;
                if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                    IID_IShellLinkW, (void**)&psl))) {

                    std::wstring exePath = (binDir / L"verss.exe").wstring();
                    psl->SetPath(exePath.c_str());
                    psl->SetArguments(L"repl");
                    psl->SetDescription(L"Versscript Interactive REPL");
                    psl->SetWorkingDirectory(binDir.wstring().c_str());

                    IPersistFile* ppf = nullptr;
                    if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (void**)&ppf))) {
                        std::wstring lnkPath = (menuDir / L"Versscript REPL.lnk").wstring();
                        ppf->Save(lnkPath.c_str(), TRUE);
                        ppf->Release();
                    }
                    psl->Release();
                }
                CoUninitialize();
                setProgress(90, L"\x2714  Created Start Menu entry");
            } catch (...) {
                setProgress(90, L"\x26A0  Could not create Start Menu entry");
            }
        }
    } else {
        setProgress(90, L"Skipping Start Menu entry");
    }

    // ---- Create Desktop Shortcut ----
    if (g.createDesktopShortcut) {
        setProgress(92, L"Creating desktop shortcut...");

        wchar_t* desktopPath = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_PublicDesktop, 0, nullptr, &desktopPath))) {
            CoInitialize(nullptr);
            IShellLinkW* psl = nullptr;
            if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                IID_IShellLinkW, (void**)&psl))) {

                std::wstring exePath = (binDir / L"verss.exe").wstring();
                psl->SetPath(exePath.c_str());
                psl->SetArguments(L"repl");
                psl->SetDescription(L"Versscript Interactive REPL");

                IPersistFile* ppf = nullptr;
                if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (void**)&ppf))) {
                    std::wstring lnkPath = std::wstring(desktopPath) + L"\\Versscript REPL.lnk";
                    ppf->Save(lnkPath.c_str(), TRUE);
                    ppf->Release();
                }
                psl->Release();
            }
            CoTaskMemFree(desktopPath);
            CoUninitialize();
            setProgress(94, L"\x2714  Created desktop shortcut");
        }
    } else {
        setProgress(94, L"Skipping desktop shortcut");
    }

    // ---- Write Uninstaller Registry Info ----
    setProgress(96, L"Writing uninstall information...");
    {
        HKEY hKey;
        std::wstring uninstKey = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Versscript";
        if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, uninstKey.c_str(), 0, nullptr, 0,
            KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {

            auto setRegStr = [&](const wchar_t* name, const std::wstring& val) {
                RegSetValueExW(hKey, name, 0, REG_SZ,
                    (const BYTE*)val.c_str(), (DWORD)((val.size() + 1) * sizeof(wchar_t)));
            };
            auto setRegDword = [&](const wchar_t* name, DWORD val) {
                RegSetValueExW(hKey, name, 0, REG_DWORD, (const BYTE*)&val, sizeof(DWORD));
            };

            setRegStr(L"DisplayName", L"Versscript");
            setRegStr(L"DisplayVersion", L"1.2.0");
            setRegStr(L"Publisher", L"Lonidev");
            setRegStr(L"InstallLocation", installDir.wstring());
            setRegStr(L"UninstallString", (binDir / L"verss.exe").wstring() + L" --uninstall");
            setRegDword(L"NoModify", 1);
            setRegDword(L"NoRepair", 1);
            // Estimated size in KB
            DWORD sizeKB = 5000;
            try {
                auto sz = fs::space(installDir);
                sizeKB = (DWORD)((fs::space(installDir).capacity - fs::space(installDir).available) / 1024);
            } catch (...) {}
            setRegDword(L"EstimatedSize", sizeKB);

            RegCloseKey(hKey);
        }
        setProgress(98, L"\x2714  Written uninstall information to registry");
    }

    // Done!
    setProgress(100, g.installSuccess ? L"\x2714  Installation complete!" : L"\x2716  Installation finished with errors");

    // Clean up temp extraction directory if used
    if (!tempExtractDir.empty()) {
        try { fs::remove_all(tempExtractDir); } catch (...) {}
    }

    g.installDone = true;
    g.isInstalling = false;
    InvalidateRect(g.hWnd, nullptr, FALSE);
}

// ========================= Event Handlers =========================

static void OnButtonClick(int idx) {
    switch (g.currentPage) {
        case 0: // Welcome
            if (idx == 0) { // Next
                if (!IsAdmin()) {
                    RelaunchAsAdmin();
                    PostQuitMessage(0);
                    return;
                }
                if (g.installerMode == 2) {
                    // Uninstall: skip to Installing page directly
                    g.currentPage = 3;
                    InvalidateRect(g.hWnd, nullptr, FALSE);
                    std::thread([]() {
                        DoUninstall();
                        Sleep(800);
                        g.currentPage = 4;
                        InvalidateRect(g.hWnd, nullptr, FALSE);
                    }).detach();
                } else {
                    g.scrollOffset = 0;
                    g.currentPage = 1;
                }
            } else if (idx == 1) { // Cancel
                if (MessageBoxW(g.hWnd, L"Are you sure you want to cancel the installation?",
                    L"Versscript Installer", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    PostQuitMessage(0);
                }
            }
            break;

        case 1: // Components
            if (idx == 0) { // Next
                if (g.installFromZip && g.zipPath.empty()) {
                    MessageBoxW(g.hWnd, L"Please select a ZIP file or uncheck 'Install from ZIP Package'.",
                        L"Versscript Installer", MB_OK | MB_ICONWARNING);
                    return;
                }
                g.currentPage = 2;
            } else if (idx == 1) { // Back
                g.currentPage = 0;
            } else if (idx == 2) { // Cancel
                if (MessageBoxW(g.hWnd, L"Are you sure you want to cancel?",
                    L"Versscript Installer", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    PostQuitMessage(0);
                }
            } else if (idx == 4) { // Browse ZIP
                BrowseForZipFile();
            }
            break;

        case 2: // Location
            if (idx == 0) { // Install
                g.currentPage = 3;
                InvalidateRect(g.hWnd, nullptr, FALSE);
                // Start install in background thread
                std::thread([]() {
                    DoInstall();
                    // Advance page when complete
                    Sleep(800);
                    g.currentPage = 4;
                    InvalidateRect(g.hWnd, nullptr, FALSE);
                }).detach();
            } else if (idx == 1) { // Back
                g.scrollOffset = 0;
                g.currentPage = 1;
            } else if (idx == 2) { // Cancel
                if (MessageBoxW(g.hWnd, L"Are you sure you want to cancel?",
                    L"Versscript Installer", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    PostQuitMessage(0);
                }
            } else if (idx == 3) { // Browse
                BROWSEINFOW bi = {};
                bi.hwndOwner = g.hWnd;
                bi.lpszTitle = L"Select installation directory:";
                bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
                LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
                if (pidl) {
                    wchar_t path[MAX_PATH];
                    if (SHGetPathFromIDListW(pidl, path)) {
                        g.installDir = std::wstring(path) + L"\\Versscript";
                    }
                    CoTaskMemFree(pidl);
                }
            }
            break;

        case 4: // Complete
            if (idx == 0) { // Finish
                PostQuitMessage(0);
            }
            break;
    }
    InvalidateRect(g.hWnd, nullptr, FALSE);
}

// ========================= Window Procedure =========================

static int HitTestButton(int x, int y) {
    for (int i = 0; i < g_buttonCount; i++) {
        auto& b = g_buttons[i];
        if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) {
            return i;
        }
    }
    return -1;
}

static int HitTestCheckbox(int x, int y) {
    for (int i = 0; i < (int)g_checkboxes.size(); i++) {
        auto& cb = g_checkboxes[i];
        // Skip checkboxes scrolled outside visible content area (page 1)
        if (g.currentPage == 1) {
            RECT rc;
            GetClientRect(g.hWnd, &rc);
            int contentTop = 110;
            int contentBottom = rc.bottom - 70;
            if (cb.y + cb.h < contentTop || cb.y > contentBottom) continue;
        }
        if (cb.enabled && x >= cb.x && x < cb.x + cb.w && y >= cb.y && y < cb.y + cb.h) {
            return i;
        }
    }
    return -1;
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            // Enable dark title bar on Windows 10/11
            BOOL darkMode = TRUE;
            DwmSetWindowAttribute(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &darkMode, sizeof(darkMode));
            // Set timer for progress animation on installing page
            SetTimer(hwnd, 1, 100, nullptr);
            return 0;
        }

        case WM_TIMER: {
            if (g.currentPage == 3) {
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            RECT rc;
            GetClientRect(hwnd, &rc);
            int cx = rc.right, cy = rc.bottom;

            // Double-buffer
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBm = CreateCompatibleBitmap(hdc, cx, cy);
            HBITMAP oldBm = (HBITMAP)SelectObject(memDC, memBm);

            PaintWindow(memDC, cx, cy);

            BitBlt(hdc, 0, 0, cx, cy, memDC, 0, 0, SRCCOPY);

            SelectObject(memDC, oldBm);
            DeleteObject(memBm);
            DeleteDC(memDC);

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_MOUSEMOVE: {
            int x = LOWORD(lParam), y = HIWORD(lParam);
            int btn = HitTestButton(x, y);
            if (btn != g.hoverButton) {
                g.hoverButton = btn;
                InvalidateRect(hwnd, nullptr, FALSE);
            }

            // Track mouse leave for hover reset
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            return 0;
        }

        case WM_MOUSELEAVE: {
            if (g.hoverButton != -1) {
                g.hoverButton = -1;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_MOUSEWHEEL: {
            if (g.currentPage == 1) {
                int delta = GET_WHEEL_DELTA_WPARAM(wParam);
                g.scrollOffset -= delta / 3;
                if (g.scrollOffset < 0) g.scrollOffset = 0;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            int x = LOWORD(lParam), y = HIWORD(lParam);
            int btn = HitTestButton(x, y);
            if (btn >= 0) {
                g.buttonPressed = true;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            int x = LOWORD(lParam), y = HIWORD(lParam);
            g.buttonPressed = false;

            // Button click
            int btn = HitTestButton(x, y);
            if (btn >= 0) {
                OnButtonClick(btn);
                return 0;
            }

            // Checkbox click
            int cb = HitTestCheckbox(x, y);
            if (cb >= 0 && g_checkboxes[cb].enabled) {
                if (g_checkboxes[cb].value == nullptr) {
                    // Mode selection on Welcome page (existing install detected)
                    // cb indices 0=Update, 1=Uninstall, 2=Reinstall
                    if (cb == 0) g.installerMode = 1;      // Update
                    else if (cb == 1) g.installerMode = 2;  // Uninstall
                    else g.installerMode = 0;               // Reinstall/Fresh
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                // Don't allow unchecking the required language runtime
                if (g_checkboxes[cb].value == &g.installLanguage) return 0;
                *g_checkboxes[cb].value = !*g_checkboxes[cb].value;
                InvalidateRect(hwnd, nullptr, FALSE);
            }

            return 0;
        }

        case WM_ERASEBKGND:
            return 1; // Prevent flicker

        case WM_GETMINMAXINFO: {
            MINMAXINFO* mmi = (MINMAXINFO*)lParam;
            mmi->ptMinTrackSize.x = 820;
            mmi->ptMinTrackSize.y = 600;
            return 0;
        }

        case WM_CLOSE: {
            if (g.isInstalling) {
                MessageBoxW(hwnd, L"Installation is in progress. Please wait until it completes.",
                    L"Versscript Installer", MB_OK | MB_ICONWARNING);
                return 0;
            }
            if (g.currentPage < 3) {
                if (MessageBoxW(hwnd, L"Are you sure you want to cancel the installation?",
                    L"Versscript Installer", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    DestroyWindow(hwnd);
                }
            } else {
                DestroyWindow(hwnd);
            }
            return 0;
        }

        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ========================= Entry Point =========================

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
    g.hInst = hInstance;

    // Initialize COM for shell dialogs
    CoInitialize(nullptr);

    // Init common controls
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES | ICC_LINK_CLASS };
    InitCommonControlsEx(&icc);

    // Detect environment
    DetectSourceDir();
    DetectVSCode();
    DetectExistingInstall();

    // If existing install detected, default to Update mode
    if (g.existingInstallFound) {
        g.installerMode = 1; // Update
    }

    // If VS Code not detected, disable the option
    if (!g.vscodeDetected) {
        g.installVSCode = false;
    }

    // Create fonts
    g.fontTitle = CreateFontW(30, 0, 0, 0, FW_LIGHT, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g.fontSubtitle = CreateFontW(18, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g.fontBody = CreateFontW(15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g.fontSmall = CreateFontW(13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g.fontBold = CreateFontW(15, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI Semibold");
    g.fontIcon = CreateFontW(20, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
        0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI Symbol");

    // Register window class
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)); // IDC_ARROW
    wc.lpszClassName = L"VersscriptInstaller";
    wc.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512)); // IDI_APPLICATION
    RegisterClassExW(&wc);

    // Calculate centered window position
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int winW = 860, winH = 720;
    int winX = (screenW - winW) / 2;
    int winY = (screenH - winH) / 2;

    g.hWnd = CreateWindowExW(
        0,
        L"VersscriptInstaller",
        L"Versscript Setup",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
        winX, winY, winW, winH,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(g.hWnd, nCmdShow);
    UpdateWindow(g.hWnd);

    // Message loop
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    // Cleanup
    DeleteObject(g.fontTitle);
    DeleteObject(g.fontSubtitle);
    DeleteObject(g.fontBody);
    DeleteObject(g.fontSmall);
    DeleteObject(g.fontBold);
    DeleteObject(g.fontIcon);

    CoUninitialize();
    return (int)msg.wParam;
}

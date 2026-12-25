// qtstub.cpp - the single-file wrapper for the Qt look.
// The Qt setup needs its DLLs next to it, so the shipped exe is this small
// program with everything packed onto its end (payload.h): it unpacks
//   qt/       the Qt setup and its runtime
//   payload/  the files to install
// into a temporary folder, runs the Qt setup with --source, waits, and
// deletes the folder again. It asks for administrator rights itself (manifest),
// so the Qt setup never has to restart elevated.
// Build: cl /std:c++20 /EHsc /O2 /MT qtstub.cpp /link /SUBSYSTEM:WINDOWS /MANIFESTUAC:"level='requireAdministrator'"
#include "payload.h"
#include "product.h"

#include <shellapi.h>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "shell32.lib")

namespace fs = std::filesystem;

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    wchar_t self[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    wchar_t tmp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, tmp);
    fs::path work = fs::path(tmp) / (std::wstring(P_NAME) + L"Setup-" + std::to_wstring(GetCurrentProcessId()));
    std::error_code ec;
    fs::remove_all(work, ec);

    if (!pak::Extract(self, "qt/", work / L"qt") || !pak::Extract(self, "payload/", work / L"payload")) {
        MessageBoxW(nullptr, L"This setup file is damaged or incomplete. Download it again.", P_NAME L" Setup", MB_ICONERROR);
        fs::remove_all(work, ec);
        return 1;
    }

    // Pass our own arguments on (for example --uninstall), plus where the files are.
    std::wstring args = L"\"" + (work / L"qt" / P_SETUP_EXE).wstring() + L"\" --source \"" + (work / L"payload").wstring() + L"\"";
    int argc = 0;
    if (LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc)) {
        for (int i = 1; i < argc; ++i) args += L" \"" + std::wstring(argv[i]) + L"\"";
        LocalFree(argv);
    }
    STARTUPINFOW si{sizeof si};
    PROCESS_INFORMATION pi{};
    DWORD code = 1;
    if (CreateProcessW(nullptr, args.data(), nullptr, nullptr, FALSE, 0, nullptr, (work / L"qt").wstring().c_str(), &si, &pi)) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    } else {
        MessageBoxW(nullptr, L"Could not start the setup program.", P_NAME L" Setup", MB_ICONERROR);
    }
    fs::remove_all(work, ec);
    return (int)code;
}

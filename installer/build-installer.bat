@echo off
:: Builds VersscriptSetup.exe (GUI installer). Shared source: installer.cpp (same file in the
:: Verslang and Versscript repos; /DPRODUCT_VERSLANG selects Verslang).
:: Pass --no-pause to skip the final pause (scripts / CI).
title Build Versscript Installer
cd /d "%~dp0"
set "VCVARS="
for %%E in (Community Professional Enterprise BuildTools) do (
    if exist "C:\Program Files\Microsoft Visual Studio\2022\%%E\VC\Auxiliary\Build\vcvarsall.bat" set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\%%E\VC\Auxiliary\Build\vcvarsall.bat"
)
if not defined VCVARS (
    echo [!] Visual Studio 2022 not found.
    if not "%~1"=="--no-pause" pause
    exit /b 1
)
call "%VCVARS%" x64 >nul
echo [*] Compiling installer.cpp -^> VersscriptSetup.exe
cl /nologo /std:c++20 /EHsc /O2 /DUNICODE /D_UNICODE /DNOMINMAX  installer.cpp /Fe:VersscriptSetup.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib comctl32.lib dwmapi.lib shlwapi.lib uuid.lib
set "RC=%errorlevel%"
if exist installer.obj del installer.obj
if not "%RC%"=="0" (
    echo [!] Build failed
    if not "%~1"=="--no-pause" pause
    exit /b 1
)
echo [+] Built VersscriptSetup.exe
if not "%~1"=="--no-pause" pause

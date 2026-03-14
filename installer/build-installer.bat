@echo off
title Build Versscript Installer
echo ============================================
echo   Building Versscript Installer
echo ============================================
echo.

:: Find Visual Studio
set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat"
if not exist "%VCVARS%" set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat"
if not exist "%VCVARS%" set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvarsall.bat"

if not exist "%VCVARS%" (
    echo [!] Visual Studio 2022 not found.
    pause
    exit /b 1
)

call "%VCVARS%" x64

echo.
echo [*] Compiling installer.cpp...
cl /std:c++20 /EHsc /O2 /DUNICODE /D_UNICODE /DNOMINMAX installer.cpp /Fe:VersscriptSetup.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib comctl32.lib dwmapi.lib shlwapi.lib uuid.lib

if %errorlevel% neq 0 (
    echo.
    echo [!] Build failed!
    pause
    exit /b 1
)

:: Clean up obj file
if exist installer.obj del installer.obj

echo.
echo ============================================
echo   Build Successful!
echo   Output: VersscriptSetup.exe
echo ============================================
echo.
pause

@echo off
:: Builds the Versscript setup program. Two looks, same install engine (install_core.h):
::
::   build-installer.bat                  Qt look if Qt 6 is found, otherwise classic
::   build-installer.bat --style qt       Qt 6 Widgets  -> installer\dist-qt\VersscriptSetup.exe (+ Qt DLLs)
::   build-installer.bat --style classic  hand-drawn Win32 window -> installer\VersscriptSetup.exe (one file)
::   add --no-pause for scripts / CI
::
:: Qt is looked up in %QT_DIR%, then C:\Qt\<version>\msvc2022_64 (newest first).
:: The sources are shared with the Verslang repository; only PRODUCT differs.
setlocal EnableDelayedExpansion
set "PRODUCT=versscript"
set "SETUP=VersscriptSetup"
set "PRODUCT_DEF="
title Build %SETUP%
cd /d "%~dp0"

set "STYLE=auto"
set "PAUSE=1"
:args
if "%~1"=="" goto args_done
if /i "%~1"=="--style" ( set "STYLE=%~2" & shift & shift & goto args )
if /i "%~1"=="--no-pause" ( set "PAUSE=" & shift & goto args )
echo [!] Unknown option %~1  (use --style qt^|classic, --no-pause)
goto fail
:args_done

:: ---- Visual Studio ----
set "VCVARS="
for %%E in (Community Professional Enterprise BuildTools) do (
    if exist "C:\Program Files\Microsoft Visual Studio\2022\%%E\VC\Auxiliary\Build\vcvarsall.bat" set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\%%E\VC\Auxiliary\Build\vcvarsall.bat"
)
if not defined VCVARS ( echo [!] Visual Studio 2022 not found. & goto fail )
call "%VCVARS%" x64 >nul

:: ---- Qt (only needed for the Qt look) ----
set "QTDIR="
if defined QT_DIR if exist "%QT_DIR%\bin\windeployqt.exe" set "QTDIR=%QT_DIR%"
if not defined QTDIR (
    for /f "delims=" %%V in ('dir /b /ad /o-n "C:\Qt" 2^>nul') do (
        if not defined QTDIR if exist "C:\Qt\%%V\msvc2022_64\bin\windeployqt.exe" set "QTDIR=C:\Qt\%%V\msvc2022_64"
    )
)
if /i "%STYLE%"=="auto" ( if defined QTDIR ( set "STYLE=qt" ) else ( set "STYLE=classic" ) )
if /i "%STYLE%"=="classic" goto classic
if /i "%STYLE%"=="qt" goto qt
echo [!] --style must be qt or classic
goto fail

:classic
echo [*] Style: classic  (installer.cpp -^> %SETUP%.exe)
cl /nologo /std:c++20 /EHsc /O2 /DUNICODE /D_UNICODE /DNOMINMAX %PRODUCT_DEF% installer.cpp /Fe:%SETUP%.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib comctl32.lib dwmapi.lib shlwapi.lib uuid.lib
set "RC=%errorlevel%"
if exist installer.obj del installer.obj
if not "%RC%"=="0" ( echo [!] Build failed & goto fail )
echo [+] Built installer\%SETUP%.exe
goto done

:qt
if not defined QTDIR ( echo [!] Qt 6 for MSVC 2022 not found. Set QT_DIR or use --style classic. & goto fail )
set "CMAKE=cmake"
where cmake >nul 2>nul || set "CMAKE=%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
echo [*] Style: qt  (Qt in %QTDIR%)
"%CMAKE%" -S qt -B build-qt -G "Visual Studio 17 2022" -A x64 -DPRODUCT=%PRODUCT% -DCMAKE_PREFIX_PATH="%QTDIR%" >build-qt.log 2>&1 || ( type build-qt.log & echo [!] CMake configure failed & goto fail )
"%CMAKE%" --build build-qt --config Release >>build-qt.log 2>&1 || ( type build-qt.log & echo [!] Build failed & goto fail )
if exist dist-qt rmdir /s /q dist-qt
mkdir dist-qt
copy /y "build-qt\Release\%SETUP%.exe" dist-qt\ >nul
"%QTDIR%\bin\windeployqt.exe" --release --no-translations --no-system-d3d-compiler --no-opengl-sw dist-qt\%SETUP%.exe >>build-qt.log 2>&1 || ( type build-qt.log & echo [!] windeployqt failed & goto fail )
echo [+] Built installer\dist-qt\%SETUP%.exe  (ship the whole dist-qt folder)
goto done

:done
if defined PAUSE pause
exit /b 0
:fail
if defined PAUSE pause
exit /b 1

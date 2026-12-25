@echo off
:: Builds the Versscript setup program as ONE standalone file in installer\dist\.
:: Two looks, same install engine (install_core.h), same files inside:
::
::   build-installer.bat                  Qt look if Qt 6 is found, otherwise classic
::   build-installer.bat --style qt       dist\VersscriptSetup.exe          (Qt 6 Widgets)
::   build-installer.bat --style classic  dist\VersscriptSetup-classic.exe  (hand-drawn Win32)
::   build-installer.bat --style both     both of the above
::   add --no-pause for scripts / CI
::
:: Build Versscript first (build.bat): the setup packs build\verss.exe and the
:: other files listed in PAYLOAD below. Only files git tracks are packed from
:: examples, docs, tests and modules, so local scratch files stay out.
:: Qt is looked up in %QT_DIR%, then C:\Qt\<version>\msvc2022_64 (newest first).
:: The vtile docs site is packed from a versatile-project checkout next to this repo.
:: The sources are shared with the Verslang repository; only this header differs.
setlocal EnableDelayedExpansion
set "PRODUCT=versscript"
set "SETUP=VersscriptSetup"
set "PRODUCT_DEF="
set PAYLOAD="payload/build/verss.exe=..\build\verss.exe" ^
 "payload/docs=..\docs:tracked" ^
 "payload/modules/@docs/verss=..\modules\@docs\verss:tracked" ^
 "payload/modules/@docs/vtile=?..\..\versatile-project\modules\@docs\vtile:tracked" ^
 "payload/modules/@docs/vtile/pages=?..\..\versatile-project\docs:tracked" ^
 "payload/examples=?..\examples:tracked" ^
 "payload/tests/smoke=..\tests\smoke:tracked" ^
 "payload/vscode-extension=?..\vscode-extension"
title Build %SETUP%
cd /d "%~dp0"

set "STYLE=auto"
set "PAUSE=1"
:args
if "%~1"=="" goto args_done
if /i "%~1"=="--style" ( set "STYLE=%~2" & shift & shift & goto args )
if /i "%~1"=="--no-pause" ( set "PAUSE=" & shift & goto args )
echo [!] Unknown option %~1  (use --style qt^|classic^|both, --no-pause)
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
set "DO_CLASSIC=" & set "DO_QT="
if /i "%STYLE%"=="classic" set "DO_CLASSIC=1"
if /i "%STYLE%"=="qt" set "DO_QT=1"
if /i "%STYLE%"=="both" ( set "DO_CLASSIC=1" & set "DO_QT=1" )
if not defined DO_CLASSIC if not defined DO_QT ( echo [!] --style must be qt, classic or both & goto fail )
if not exist "..\build\%PRODUCT%.exe" if not exist "..\build\verss.exe" ( echo [!] Build %PRODUCT% first: ..\build is empty. & goto fail )

:: ---- the packer (appends the files to the setup exe) ----
if not exist obj mkdir obj
cl /nologo /std:c++20 /EHsc /O2 /MT pack.cpp /Fo:obj\ /Fe:obj\pack.exe >obj\pack.log || ( type obj\pack.log & echo [!] pack.cpp failed & goto fail )
if not exist dist mkdir dist

if defined DO_CLASSIC (
    echo [*] Classic look
    cl /nologo /std:c++20 /EHsc /O2 /MT /DUNICODE /D_UNICODE /DNOMINMAX %PRODUCT_DEF% installer.cpp /Fo:obj\ /Fe:obj\%SETUP%.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib comctl32.lib dwmapi.lib shlwapi.lib uuid.lib >obj\classic.log || ( type obj\classic.log & echo [!] installer.cpp failed & goto fail )
    obj\pack.exe --stub obj\%SETUP%.exe --out dist\%SETUP%-classic.exe %PAYLOAD% || ( echo [!] packing failed & goto fail )
    echo [+] Built installer\dist\%SETUP%-classic.exe
)

if defined DO_QT (
    if not defined QTDIR ( echo [!] Qt 6 for MSVC 2022 not found. Set QT_DIR or use --style classic. & goto fail )
    set "CMAKE=cmake"
    where cmake >nul 2>nul || set "CMAKE=%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
    echo [*] Qt look  ^(Qt in !QTDIR!^)
    "!CMAKE!" -S qt -B build-qt -G "Visual Studio 17 2022" -A x64 -DPRODUCT=%PRODUCT% -DCMAKE_PREFIX_PATH="!QTDIR!" >build-qt.log 2>&1 || ( type build-qt.log & echo [!] CMake configure failed & goto fail )
    "!CMAKE!" --build build-qt --config Release >>build-qt.log 2>&1 || ( type build-qt.log & echo [!] Qt build failed & goto fail )
    if exist dist-qt rmdir /s /q dist-qt
    mkdir dist-qt
    copy /y "build-qt\Release\%SETUP%.exe" dist-qt\ >nul
    "!QTDIR!\bin\windeployqt.exe" --release --no-translations --no-system-d3d-compiler --no-system-dxc-compiler --no-opengl-sw --no-compiler-runtime --skip-plugin-types tls,networkinformation,generic,iconengines,imageformats dist-qt\%SETUP%.exe >>build-qt.log 2>&1 || ( type build-qt.log & echo [!] windeployqt failed & goto fail )
    rem the Visual C++ runtime as plain DLLs (app-local), instead of the 25 MB redistributable
    for %%D in (vcruntime140.dll vcruntime140_1.dll msvcp140.dll) do copy /y "%VCToolsRedistDir%x64\Microsoft.VC143.CRT\%%D" dist-qt\ >nul
    cl /nologo /std:c++20 /EHsc /O2 /MT /DUNICODE /D_UNICODE /DNOMINMAX %PRODUCT_DEF% qtstub.cpp /Fo:obj\ /Fe:obj\qtstub.exe /link /SUBSYSTEM:WINDOWS /MANIFESTUAC:"level='requireAdministrator'" >obj\qtstub.log || ( type obj\qtstub.log & echo [!] qtstub.cpp failed & goto fail )
    obj\pack.exe --stub obj\qtstub.exe --out dist\%SETUP%.exe "qt=dist-qt" %PAYLOAD% || ( echo [!] packing failed & goto fail )
    echo [+] Built installer\dist\%SETUP%.exe
)
goto done

:done
if defined PAUSE pause
exit /b 0
:fail
if defined PAUSE pause
exit /b 1

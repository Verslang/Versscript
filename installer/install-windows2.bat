@echo off
setlocal enabledelayedexpansion
title Versscript Installer for Windows

echo ============================================
echo   Versscript Language Installer - Windows
echo ============================================
echo.

:: Check for admin rights
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo [!] This installer requires administrator privileges.
    echo     Right-click and select "Run as administrator".
    pause
    exit /b 1
)

:: Set installation directory
set "INSTALL_DIR=%ProgramFiles%\Versscript"
set "BIN_DIR=%INSTALL_DIR%\bin"

echo [*] Installing Versscript to: %INSTALL_DIR%
echo.

:: Create directories
if not exist "%INSTALL_DIR%" mkdir "%INSTALL_DIR%"
if not exist "%BIN_DIR%" mkdir "%BIN_DIR%"

:: Copy binary
set "SCRIPT_DIR=%~dp0"
if exist "%SCRIPT_DIR%..\build\verss.exe" (
    copy /y "%SCRIPT_DIR%..\build\verss.exe" "%BIN_DIR%\verss.exe" >nul
    echo [+] Copied verss.exe
) else (
    echo [!] Error: build\verss.exe not found.
    echo     Please build the project first.
    pause
    exit /b 1
)

:: Copy examples
if exist "%SCRIPT_DIR%..\examples" (
    if not exist "%INSTALL_DIR%\examples" mkdir "%INSTALL_DIR%\examples"
    xcopy /y /q "%SCRIPT_DIR%..\examples\*.vs" "%INSTALL_DIR%\examples\" >nul 2>&1
    echo [+] Copied example scripts
)

:: Copy documentation
if exist "%SCRIPT_DIR%..\docs" (
    if not exist "%INSTALL_DIR%\docs" mkdir "%INSTALL_DIR%\docs"
    xcopy /y /q "%SCRIPT_DIR%..\docs\*.md" "%INSTALL_DIR%\docs\" >nul 2>&1
    echo [+] Copied documentation
)

:: Add to PATH
echo.
echo [*] Adding Versscript to system PATH...
for /f "tokens=2*" %%A in ('reg query "HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Environment" /v Path 2^>nul') do set "CURRENT_PATH=%%B"
echo !CURRENT_PATH! | findstr /i /c:"%BIN_DIR%" >nul 2>&1
if %errorLevel% neq 0 (
    setx /m PATH "!CURRENT_PATH!;%BIN_DIR%" >nul 2>&1
    echo [+] Added %BIN_DIR% to system PATH
) else (
    echo [*] Versscript is already in PATH
)

:: Register file associations
echo.
echo [*] Registering file associations...
assoc .vs=VersscriptFile >nul 2>&1
assoc .verss=VersscriptFile >nul 2>&1
ftype VersscriptFile="%BIN_DIR%\verss.exe" run "%%1" >nul 2>&1
echo [+] Associated .vs and .verss files

echo.
echo ============================================
echo   Installation Complete!
echo ============================================
echo.
echo   Install location: %INSTALL_DIR%
echo   Binary: %BIN_DIR%\verss.exe
echo.
echo   Usage:
echo     verss run script.vs
echo     verss repl
echo     verss compile script.vs -o output.exe
echo     verss --help
echo.
echo   Please restart your terminal to use 'verss' command.
echo.
pause

@echo off
setlocal enabledelayedexpansion
title Versscript Uninstaller

echo ============================================
echo   Versscript Uninstaller - Windows
echo ============================================
echo.

:: Check for admin rights
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo [!] This uninstaller requires administrator privileges.
    pause
    exit /b 1
)

set "INSTALL_DIR=%ProgramFiles%\Versscript"
set "BIN_DIR=%INSTALL_DIR%\bin"

if not exist "%INSTALL_DIR%" (
    echo [*] Versscript is not installed.
    pause
    exit /b 0
)

echo [*] Removing Versscript from: %INSTALL_DIR%
echo.

:: Remove from PATH
for /f "tokens=2*" %%A in ('reg query "HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Environment" /v Path 2^>nul') do set "CURRENT_PATH=%%B"
set "NEW_PATH=!CURRENT_PATH:;%BIN_DIR%=!"
if not "!NEW_PATH!"=="!CURRENT_PATH!" (
    setx /m PATH "!NEW_PATH!" >nul 2>&1
    echo [+] Removed from system PATH
)

:: Remove file associations
assoc .vs= >nul 2>&1
assoc .verss= >nul 2>&1
ftype VersscriptFile= >nul 2>&1
echo [+] Removed file associations

:: Remove installation directory
rmdir /s /q "%INSTALL_DIR%" >nul 2>&1
echo [+] Removed installation directory

echo.
echo [*] Versscript has been uninstalled.
echo.
pause

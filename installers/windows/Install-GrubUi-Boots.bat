@echo off
setlocal
cd /d "%~dp0"

net session >nul 2>&1
if %errorlevel% neq 0 (
    powershell -NoProfile -WindowStyle Hidden -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

start "" powershell -NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -STA -File "%~dp0scripts\Install-GrubUi-Boots-GUI.ps1"
exit /b 0

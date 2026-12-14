@echo off
setlocal
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0flash.ps1"
set "flashResult=%errorlevel%"
echo.
pause
exit /b %flashResult%

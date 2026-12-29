@echo off
setlocal
cd /d "%~dp0" || exit /b 1
echo F36.7-H4 to F36.7-H5 - 6WB HUD Native build
echo Park first. Precheck only. No installation.
".\carplay-advanced.exe" install --hud --cluster chs --dry-run
set "ret=%errorlevel%"
pause
exit /b %ret%

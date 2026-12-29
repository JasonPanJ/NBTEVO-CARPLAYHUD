@echo off
setlocal
cd /d "%~dp0" || exit /b 1
echo F36.7-H4 to F36.7-H5 - 6WB HUD Native build
echo Park first and keep power stable. Verify your FSC and coding backups.
echo Press Ctrl+C to cancel. Continue only after a successful precheck.
pause
".\carplay-advanced.exe" install --hud --cluster chs
set "ret=%errorlevel%"
pause
exit /b %ret%

@echo off
setlocal
cd /d "%~dp0" || exit /b 1
echo NBTEVO-CARPLAYHUD H5 - upgrade from upstream 2.0.0-rc.1 HUD mode
echo Park first and keep power stable. Verify your FSC and coding backups.
echo Press Ctrl+C to cancel. Continue only after a successful precheck.
pause
".\carplay-advanced.exe" install --hud --cluster chs
set "ret=%errorlevel%"
pause
exit /b %ret%

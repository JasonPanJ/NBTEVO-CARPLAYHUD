@echo off
setlocal
cd /d "%~dp0" || exit /b 1
echo NBTEVO-CARPLAYHUD H5 - upgrade from upstream 2.0.0-rc.1 HUD mode
echo Park first. Precheck only. No installation.
".\carplay-advanced.exe" install --hud --cluster chs --dry-run
set "ret=%errorlevel%"
pause
exit /b %ret%

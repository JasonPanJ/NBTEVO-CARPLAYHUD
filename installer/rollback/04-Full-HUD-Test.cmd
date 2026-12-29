@echo off
setlocal
cd /d "%~dp0" || exit /b 1
echo Full HUD picture for about 20 seconds. No install or restart.
echo Park safely, stop both navigation routes and keep the car stationary.
choice /C NY /N /M "Parked and ready to display the picture? [N/Y] "
if not "%errorlevel%"=="2" exit /b 1
".\carplay-advanced.exe" full-hud-test --parked
if errorlevel 1 echo Test unavailable or incomplete. See messages above.
pause

@echo off
setlocal
cd /d "%~dp0" || exit /b 1
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $a = & '.\carplay-advanced.exe' status; if ($LASTEXITCODE -ne 0) { Write-Host 'Status failed. Check ENET and the HU.'; exit 1 }; $b = @($a | Where-Object { $_ -match 'HUD-MAP:' }); if (!$b.Count) { Write-Host 'No HUD summary returned.'; exit 1 }; $f = 'HUD-Map-Status-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fffffff') + '.txt'; $b | Out-File -LiteralPath $f -Encoding utf8 -NoClobber; $b; Write-Host ('Saved ' + $f)"
set "ret=%errorlevel%"
pause
exit /b %ret%

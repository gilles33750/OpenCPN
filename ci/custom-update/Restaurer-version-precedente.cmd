@echo off
chcp 65001 >nul
powershell.exe -NoProfile -ExecutionPolicy Bypass -STA -File "%~dp0Update-OpenCPN.ps1" -Rollback
set "RESULT=%ERRORLEVEL%"
echo.
pause
exit /b %RESULT%

@echo off
setlocal
cd /d "%~dp0"
if not exist build\ETS2DarkModeApp.exe goto missing
if not exist build\ETS2DarkModeLauncher.exe goto missing
if not exist build\ETS2DarkMode.dll goto missing
start "" "%~dp0build\ETS2DarkModeApp.exe"
exit /b 0
:missing
echo Build the source package first using build.cmd.
pause
exit /b 1

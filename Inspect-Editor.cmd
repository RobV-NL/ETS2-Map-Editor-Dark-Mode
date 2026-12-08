@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -File "%~dp0Inspect-Editor.ps1"
if errorlevel 1 echo If PowerShell blocked the script, review the README before proceeding.
pause

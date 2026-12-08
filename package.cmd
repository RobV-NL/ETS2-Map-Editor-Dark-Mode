@echo off
setlocal
cd /d "%~dp0" || goto failed
set "ISCC="
if not "%~1"=="" (
    set "ISCC=%~1"
    goto validate
)
for %%V in (7 6) do (
    if not defined ISCC if exist "%ProgramW6432%\Inno Setup %%V\ISCC.exe" set "ISCC=%ProgramW6432%\Inno Setup %%V\ISCC.exe"
    if not defined ISCC if exist "%ProgramFiles%\Inno Setup %%V\ISCC.exe" set "ISCC=%ProgramFiles%\Inno Setup %%V\ISCC.exe"
    if not defined ISCC if exist "%ProgramFiles(x86)%\Inno Setup %%V\ISCC.exe" set "ISCC=%ProgramFiles(x86)%\Inno Setup %%V\ISCC.exe"
    if not defined ISCC if exist "%LOCALAPPDATA%\Programs\Inno Setup %%V\ISCC.exe" set "ISCC=%LOCALAPPDATA%\Programs\Inno Setup %%V\ISCC.exe"
)
if not defined ISCC for /f "delims=" %%I in ('where.exe ISCC.exe 2^>nul') do if not defined ISCC set "ISCC=%%I"
if not defined ISCC goto missing
:validate
if not exist "%ISCC%" goto missing
for %%I in ("%ISCC%") do if /i not "%%~nxI"=="ISCC.exe" goto missing
echo Using Inno Setup compiler: "%ISCC%"
call build.cmd --quiet
if errorlevel 1 goto failed
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Package-Release.ps1" -Compiler "%ISCC%"
if errorlevel 1 goto failed
echo Beta packages and SHA256SUMS.txt are in dist.
echo Test on clean Windows 11 x64 before distributing.
pause
exit /b 0
:missing
echo Inno Setup 6 or 7 compiler not found in standard folders or PATH.
echo If installed in a custom folder, run this script with its full ISCC.exe path:
echo   package.cmd "C:\Your Inno Setup folder\ISCC.exe"
echo Inno Setup is needed on the developer PC only.
pause
exit /b 1
:failed
echo Packaging failed. See the first error above. Do not distribute existing dist files as a new build.
pause
exit /b 1

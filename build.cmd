@echo off
setlocal
cd /d "%~dp0" || goto failed
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
set "VSROOT="
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT goto missing
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 goto failed
cd /d "%~dp0" || goto failed
if not exist "src\theme.cpp" goto failed
if not exist build mkdir build
if not exist build goto failed
pushd build || goto failed
cl /nologo /std:c++17 /EHsc /W4 /O2 /MT /utf-8 /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_WIN32_WINNT=0x0A00 /LD ..\src\theme.cpp /Fe:ETS2DarkMode.dll /link user32.lib gdi32.lib comctl32.lib dwmapi.lib uxtheme.lib
if errorlevel 1 (popd & goto failed)
cl /nologo /std:c++17 /EHsc /W4 /O2 /MT /utf-8 /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_WIN32_WINNT=0x0A00 ..\src\launcher.cpp /Fe:ETS2DarkModeLauncher.exe /link user32.lib
if errorlevel 1 (popd & goto failed)
pushd ..\src || (popd & goto failed)
rc /nologo /fo ..\build\app.res app.rc
if errorlevel 1 (popd & popd & goto failed)
popd
cl /nologo /std:c++17 /EHsc /W4 /O2 /MT /utf-8 /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_WIN32_WINNT=0x0A00 ..\src\gui.cpp app.res /Fe:ETS2DarkModeApp.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib dwmapi.lib shell32.lib ole32.lib uuid.lib advapi32.lib
if errorlevel 1 (popd & goto failed)
if not exist config.ini copy /y ..\config.ini config.ini >nul
popd
echo Build successful. Run Start-Dark-Mode.cmd.
if /i not "%~1"=="--quiet" pause
exit /b 0
:missing
echo Install Visual Studio Build Tools with Desktop development with C++ and Windows SDK.
echo https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio
if /i not "%~1"=="--quiet" pause
exit /b 1
:failed
echo Build failed. Please share the first compiler error.
if /i not "%~1"=="--quiet" pause
exit /b 1

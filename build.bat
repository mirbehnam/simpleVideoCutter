@echo off
setlocal enabledelayedexpansion

echo ============================================================
echo   Building Simple Video Cutter (C++ Native Win32 / MSVC)
echo ============================================================

set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
    set "VCVARS=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
)

if not exist "%VCVARS%" (
    echo [ERROR] Visual Studio vcvars64.bat not found!
    exit /b 1
)

call "%VCVARS%" >nul
if errorlevel 1 (
    echo [ERROR] Failed to initialize MSVC environment.
    exit /b 1
)

set "ROOT=%~dp0"
set "DIST=%ROOT%dist"

if not exist "%ROOT%build" mkdir "%ROOT%build"
if not exist "%DIST%" mkdir "%DIST%"
if not exist "%DIST%\bin" mkdir "%DIST%\bin"
if not exist "%DIST%\ui" mkdir "%DIST%\ui"

echo [1/5] Copying UI assets to dist/ui...
xcopy /E /Y /I "%ROOT%ui\*" "%DIST%\ui\" >nul

echo [2/5] Copying FFmpeg binaries to dist/bin...
xcopy /Y "%ROOT%bin\*" "%DIST%\bin\" >nul

echo [3/5] Copying WebView2Loader.dll to dist...
copy /Y "%ROOT%vendor\webview2\build\native\x64\WebView2Loader.dll" "%DIST%\" >nul

echo [4/5] Compiling Windows resource icon...
rc.exe /nologo /fo "%ROOT%build\resource.res" "%ROOT%src\resource.rc"
if errorlevel 1 (
    echo [ERROR] Resource compilation failed!
    exit /b 1
)

echo [5/5] Compiling C++ executable...
cl.exe /nologo /std:c++20 /EHsc /O2 /W3 /DUNICODE /D_UNICODE ^
    /I "%ROOT%src" ^
    /I "%ROOT%vendor\webview2\build\native\include" ^
    "%ROOT%src\main.cpp" ^
    "%ROOT%src\CutterBackend.cpp" ^
    "%ROOT%build\resource.res" ^
    /Fe:"%DIST%\SimpleVideoCutter.exe" ^
    /Fo:"%ROOT%build\\" ^
    /link ^
    /LIBPATH:"%ROOT%vendor\webview2\build\native\x64" ^
    WebView2Loader.dll.lib ^
    user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib advapi32.lib dwmapi.lib ^
    /SUBSYSTEM:WINDOWS

if errorlevel 1 (
    echo [ERROR] Compilation failed!
    exit /b 1
)

echo.
echo ============================================================
echo   BUILD SUCCESSFUL!
echo   Output: %DIST%\SimpleVideoCutter.exe
echo ============================================================

endlocal

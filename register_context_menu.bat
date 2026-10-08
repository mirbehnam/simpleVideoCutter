@echo off
set "EXE=%~dp0dist\SimpleVideoCutter.exe"

if not exist "%EXE%" (
    echo [ERROR] SimpleVideoCutter.exe not found in dist folder!
    pause
    exit /b 1
)

echo Registering context menu for Video files...

reg add "HKCU\Software\Classes\SystemFileAssociations\video\shell\SimpleVideoCutter" /ve /d "Open with Simple Video Cutter" /f >nul
reg add "HKCU\Software\Classes\SystemFileAssociations\video\shell\SimpleVideoCutter" /v "Icon" /d "\"%EXE%\",0" /f >nul
reg add "HKCU\Software\Classes\SystemFileAssociations\video\shell\SimpleVideoCutter\command" /ve /d "\"%EXE%\" \"%%1\"" /f >nul

reg add "HKCU\Software\Classes\*\shell\SimpleVideoCutter" /ve /d "Open with Simple Video Cutter" /f >nul
reg add "HKCU\Software\Classes\*\shell\SimpleVideoCutter" /v "Icon" /d "\"%EXE%\",0" /f >nul
reg add "HKCU\Software\Classes\*\shell\SimpleVideoCutter\command" /ve /d "\"%EXE%\" \"%%1\"" /f >nul

echo [SUCCESS] "Open with Simple Video Cutter" has been added to Windows right-click menu!

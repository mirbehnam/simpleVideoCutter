@echo off
echo Removing context menu entries...

reg delete "HKCU\Software\Classes\SystemFileAssociations\video\shell\SimpleVideoCutter" /f >nul 2>&1
reg delete "HKCU\Software\Classes\*\shell\SimpleVideoCutter" /f >nul 2>&1

echo [SUCCESS] Context menu entries removed.

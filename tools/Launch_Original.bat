@echo off
rem Crysis WITHOUT the mod: hides the mod pak (ZPatch99.pak -> ZPatch99.pak.off)
rem and starts the game without -mod, so MyMod.dll is not loaded either.
set "CRYSIS=%~dp0"
cd /d "%CRYSIS%"
tasklist /FI "IMAGENAME eq CryMP-Client64.exe" | "%SystemRoot%\System32\find.exe" /I "CryMP-Client64.exe" >nul && (echo Crysis is already running. Close it first. & pause & exit /b 1)
if exist "Game\ZPatch99.pak" move /Y "Game\ZPatch99.pak" "Game\ZPatch99.pak.off" >nul
if exist "Game\ZPatch99.pak" (echo Could not switch the mod off: Game\ZPatch99.pak is busy. & pause & exit /b 1)
start "" "%CRYSIS%CryMP-Client64.exe"

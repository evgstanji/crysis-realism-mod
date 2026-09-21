@echo off
rem Crysis WITH the mod: brings the mod pak back (ZPatch99.pak.off -> ZPatch99.pak)
rem and starts the game with -mod MyMod (loads MyMod.dll).
set "CRYSIS=%~dp0"
cd /d "%CRYSIS%"
tasklist /FI "IMAGENAME eq CryMP-Client64.exe" | "%SystemRoot%\System32\find.exe" /I "CryMP-Client64.exe" >nul && (echo Crysis is already running. Close it first. & pause & exit /b 1)
if not exist "Game\ZPatch99.pak" if exist "Game\ZPatch99.pak.off" move /Y "Game\ZPatch99.pak.off" "Game\ZPatch99.pak" >nul
if not exist "Game\ZPatch99.pak" (echo Mod pak not found. Build it with Game\Mod\BuiltMod.bat & pause & exit /b 1)
start "" "%CRYSIS%CryMP-Client64.exe" -mod MyMod

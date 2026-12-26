@echo off
setlocal
title Starting the game
cd /d "%~dp0"
if exist "data\res\xml\config.xml" goto play

set "APK="
for %%F in (*.xapk *.apk) do if not defined APK set "APK=%%F"
if not defined APK goto no_apk
echo Unpacking game data from "%APK%"...
assetx.exe --raw "%APK%" data
if errorlevel 1 goto failed

:play
start "" inotia4.exe --data data --save save
goto done

:no_apk
echo Copy your inotia4.apk into this folder, next to play.bat, then run play.bat again.
echo.
pause
goto done

:failed
echo.
echo Unpacking failed. Copy the text above when you report it.
echo.
pause

:done
endlocal

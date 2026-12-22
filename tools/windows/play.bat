@echo off
setlocal
title Inotia 4 PC port (preview)
cd /d "%~dp0"
if exist "data\game.dat" goto play

set "APK="
for %%F in (*.xapk *.apk) do if not defined APK set "APK=%%F"
if not defined APK goto no_apk
echo First start: unpacking game data from "%APK%"...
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
echo Unpacking failed. Send Claude the text above.
echo.
pause

:done
endlocal

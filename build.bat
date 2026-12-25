@echo off
setlocal
title Build Inotia 4 Offline
rem Builds the APK, the PC zip and the update. The work is in tools\build_release.py; this gets
rem Python for it and starts it. The first run downloads about 1.4 GB of compilers.
set "WORK=%LOCALAPPDATA%\inotia-build"
set "PY=%WORK%\python\tools\python.exe"
set "PY_URL=https://api.nuget.org/v3-flatcontainer/python/3.12.8/python.3.12.8.nupkg"
set "PY_SHA=406856be971d957e0bee7a5cefe20a5ec78d70a495e9e33cd0e53d31faec049d"
if exist "%PY%" goto run

echo Getting Python (only the first time)...
if not exist "%WORK%\python.tmp" mkdir "%WORK%\python.tmp"
curl.exe -L --fail -o "%WORK%\python.zip" "%PY_URL%"
if errorlevel 1 goto no_python
certutil -hashfile "%WORK%\python.zip" SHA256 | findstr /i "%PY_SHA%" >nul
if errorlevel 1 goto no_python
tar.exe -xf "%WORK%\python.zip" -C "%WORK%\python.tmp"
if errorlevel 1 goto no_python
move "%WORK%\python.tmp" "%WORK%\python" >nul
if errorlevel 1 goto no_python
del "%WORK%\python.zip"

:run
"%PY%" "%~dp0tools\build_release.py" %*
if errorlevel 1 goto end
if exist "%~dp0releases" start "" "%~dp0releases"
goto end

:no_python
echo.
echo Python could not be downloaded or unpacked. Check the internet connection and try again.
echo If it stays like this, send Claude the text above.

:end
echo.
pause
endlocal

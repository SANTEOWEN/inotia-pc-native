@echo off
setlocal
title Set up the Inotia 4 PC port folder
set "REPO_URL=https://github.com/SANTEOWEN/inotia-pc-native.git"
set "REPO_DIR=%USERPROFILE%\Documents\inotia-pc-native"
set "OLD_DIR=%USERPROFILE%\inotia-pc-native"
set "BUNDLE="

echo Inotia 4 PC port: set up the working folder
echo.

where git >nul 2>nul
if errorlevel 1 goto no_git

rem Newest inotia-pc-native*.bundle next to this script (browsers may add " (1)").
for /f "delims=" %%F in ('dir /b /a-d /o-d "%~dp0inotia-pc-native*.bundle" 2^>nul') do if not defined BUNDLE set "BUNDLE=%~dp0%%F"
if not defined BUNDLE goto no_bundle
echo Bundle: "%BUNDLE%"
echo Folder: "%REPO_DIR%"
echo.

rem Earlier versions of this script used OLD_DIR. Move that copy, never delete it.
if exist "%REPO_DIR%" goto placed
if not exist "%OLD_DIR%\.git" goto placed
echo Moving your existing copy from "%OLD_DIR%"...
move "%OLD_DIR%" "%REPO_DIR%"
if errorlevel 1 goto move_failed
:placed
if exist "%REPO_DIR%\.git" goto ready
if exist "%REPO_DIR%" goto folder_taken

echo Creating the repository folder...
git clone --branch main "%BUNDLE%" "%REPO_DIR%"
if errorlevel 1 goto failed
git -C "%REPO_DIR%" remote set-url origin "%REPO_URL%"
if errorlevel 1 goto failed
goto ready

:ready
echo.
echo DONE. The working folder is "%REPO_DIR%"
echo Nothing was sent to GitHub.
start "" "%REPO_DIR%"
goto end

:no_git
echo Git is not installed, or Windows cannot find it.
echo Install it from https://git-scm.com/download/win and run this again.
goto end

:no_bundle
echo No inotia-pc-native.bundle was found next to this script.
echo Download both files into the same folder, then run this again.
goto end

:folder_taken
echo "%REPO_DIR%" already exists but is not a git repository.
echo Nothing was changed. Rename that folder and run this again.
goto end

:move_failed
echo.
echo Your existing copy could not be moved. It may be open in another program.
echo Close anything using "%OLD_DIR%" and run this again.
goto end

:failed
echo.
echo Something went wrong. Send Claude the text above.

:end
echo.
pause
endlocal

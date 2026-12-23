@echo off
setlocal
title Push Inotia 4 PC port to GitHub
set "REPO_URL=https://github.com/SANTEOWEN/inotia-pc-native.git"
set "REPO_DIR=%USERPROFILE%\Documents\inotia-pc-native"
set "OLD_DIR=%USERPROFILE%\inotia-pc-native"
set "BUNDLE="

echo Inotia 4 PC port: push to GitHub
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
if exist "%REPO_DIR%\.git" goto update
if exist "%REPO_DIR%" goto folder_taken

echo Creating the repository folder...
git clone --branch main "%BUNDLE%" "%REPO_DIR%"
if errorlevel 1 goto failed
git -C "%REPO_DIR%" remote set-url origin "%REPO_URL%"
if errorlevel 1 goto failed
goto push

:update
echo Adding the new commits...
git -C "%REPO_DIR%" checkout main
if errorlevel 1 goto failed
git -C "%REPO_DIR%" fetch "%BUNDLE%" main
if errorlevel 1 goto failed
git -C "%REPO_DIR%" merge --ff-only FETCH_HEAD
if errorlevel 1 goto diverged

:push
echo.
echo Pushing to %REPO_URL%
echo If a GitHub sign-in window opens, sign in there.
echo.
git -C "%REPO_DIR%" push -u origin main
if errorlevel 1 goto push_failed
echo.
echo DONE. The code is on GitHub: https://github.com/SANTEOWEN/inotia-pc-native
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

:diverged
echo.
echo Your copy has commits that the bundle does not have, so nothing was merged or pushed.
echo Send Claude the text above.
goto end

:push_failed
echo.
echo The push did not go through. Nothing on GitHub was overwritten.
echo If it says "rejected", GitHub already has commits that this copy lacks.
echo Send Claude the text above.
goto end

:failed
echo.
echo Something went wrong. Send Claude the text above.

:end
echo.
pause
endlocal

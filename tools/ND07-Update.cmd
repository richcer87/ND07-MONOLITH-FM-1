@echo off
rem ND-07 // MONOLITH: install on the FM-1 with a double click (Windows).
rem   Double click: downloads the stable release (GitHub Pages; the latest build of main if there is none) and installs it.
rem   Drag a .fwsc onto this file: installs that one.
rem Needs Python 3 (python.org); the first time it installs mido and python-rtmidi. Keep it next to fm1_install.py.
setlocal
cd /d "%~dp0"
title ND-07 // MONOLITH - installer
set "URL=https://richcer87.github.io/ND07-MONOLITH-FM-1/fw/stable/nd07.fwsc"
set "DEV=https://richcer87.github.io/ND07-MONOLITH-FM-1/fw/nd07.fwsc"
set "PKG=%~1"
if not "%PKG%"=="" goto have_pkg
echo Downloading the stable release...
set "PKG=%TEMP%\nd07-stable.fwsc"
powershell -NoProfile -Command "try { Invoke-WebRequest -UseBasicParsing '%URL%' -OutFile '%PKG%' } catch { try { Invoke-WebRequest -UseBasicParsing '%DEV%' -OutFile '%PKG%' } catch { exit 1 } }"
if errorlevel 1 goto no_download
:have_pkg
set "PY="
where py >nul 2>nul && set "PY=py"
if not defined PY where python >nul 2>nul && set "PY=python"
if not defined PY goto no_python
%PY% -c "import mido, rtmidi" >nul 2>nul
if errorlevel 1 (
  echo Installing mido and python-rtmidi ^(first time only^)...
  %PY% -m pip install --user --quiet mido python-rtmidi
)
echo.
echo Connect the FM-1 via USB and close REAPER or other MIDI programs.
echo.
%PY% "%~dp0fm1_install.py" "%PKG%"
echo.
pause
exit /b
:no_download
echo Could not download the firmware (%URL%).
echo Drag a .fwsc file onto this installer, or use the install.html page.
pause
exit /b 1
:no_python
echo Python was not found. Install it from https://www.python.org (check "Add python.exe to PATH") and try again.
echo Or use the installer page in Chrome: https://richcer87.github.io/ND07-MONOLITH-FM-1/install.html
pause
exit /b 1

@echo off
REM Rebuilds PlatformIO's environment with Python 3.13, then builds and flashes the OSHE firmware.
REM Keep VS Code closed while this runs.
cd /d "%~dp0"

echo [1/3] Stopping leftover PlatformIO processes...
taskkill /F /IM pio.exe >nul 2>&1
powershell -NoProfile -Command "Get-Process python*,pio* -ErrorAction SilentlyContinue | Where-Object { $_.Path -like '*\.platformio\penv*' } | Stop-Process -Force"
timeout /t 2 /nobreak >nul

echo [2/3] Removing the broken PlatformIO environment...
if exist "%USERPROFILE%\.platformio\penv" rmdir /S /Q "%USERPROFILE%\.platformio\penv"
if exist "%USERPROFILE%\.platformio\penv" (
  echo.
  echo Could not delete %USERPROFILE%\.platformio\penv - a program still has it open.
  echo Restart your PC, do NOT open VS Code, then double-click this file again.
  pause
  exit /b 1
)

echo [3/3] Building and flashing - the first build takes about 7 minutes...
set PORT=COM6
set /p PORT=Board COM port [COM6]: 
py -3.13 -m platformio run -e oshe -t upload --upload-port %PORT%
echo.
if errorlevel 1 (echo FAILED - copy the text above and send it to Claude.) else (echo DONE - the board is flashed.)
pause

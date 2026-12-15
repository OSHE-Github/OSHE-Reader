@echo off
REM Builds and flashes the frontlight test, then opens the serial monitor to show the result.
REM Afterwards, reflash the reader with flash_prebuilt.bat (or flash_oshe.bat).
cd /d "%~dp0"
set PORT=COM6
set /p PORT=Board COM port [COM6]: 
py -3.13 -m platformio run -t upload --upload-port %PORT%
if errorlevel 1 (echo FAILED - copy the text above and send it to Claude. & pause & exit /b 1)
echo Restarting the board...
py -3.13 -m esptool --chip esp32s3 --port %PORT% --after watchdog-reset chip-id >nul 2>&1
echo.
echo Opening the serial monitor. The test starts in a moment. Press Ctrl+C to close it when done.
:monitor
timeout /t 3 /nobreak >nul
py -3.13 -m platformio device monitor --port %PORT% -b 115200
if errorlevel 1 (echo Port not back yet, retrying... & goto monitor)
pause

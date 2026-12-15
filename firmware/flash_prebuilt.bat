@echo off
REM Flashes the prebuilt OSHE firmware (oshe-firmware.factory.bin, next to this file) without compiling.
REM The image holds bootloader + partition table + app, written at offset 0x0. SD card contents and settings are kept.
cd /d "%~dp0"
if not exist "oshe-firmware.factory.bin" (
  echo oshe-firmware.factory.bin not found. Run flash_oshe.bat once to build it.
  pause
  exit /b 1
)
py -3.13 -m esptool version >nul 2>&1 || (
  echo Installing esptool...
  py -3.13 -m pip install esptool
)
set PORT=COM6
set /p PORT=Board COM port [COM6]: 
py -3.13 -m esptool --chip esp32s3 --port %PORT% --after watchdog-reset write-flash 0x0 oshe-firmware.factory.bin
echo.
if errorlevel 1 (echo FAILED - copy the text above and send it to Claude.) else (echo DONE - the board is flashed.)
pause

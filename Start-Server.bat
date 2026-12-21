@echo off
setlocal
cd /d "%~dp0"
where node >nul 2>nul
if errorlevel 1 (
 echo Install Node.js 24 from https://nodejs.org/ and run this file again.
 pause
 exit /b 1
)
if not exist tadc-world.exe (
 echo Missing tadc-world.exe. Extract the complete server ZIP or run build-server.bat.
 pause
 exit /b 1
)
echo 1. This PC only
echo 2. Trusted LAN
choice /C 12 /M "Choose network"
set "TADC_BIND=127.0.0.1"
if errorlevel 2 set "TADC_BIND=0.0.0.0"
if "%TADC_BIND%"=="0.0.0.0" ipconfig | findstr /I "IPv4"
if not defined TADC_CODE (
 choice /C 12 /M "1 Private with generated code, 2 Public for anyone with the address"
 if errorlevel 2 set "TADC_CODE=public"
)
echo Connect using 127.0.0.1 on this PC or your private IPv4 on LAN.
echo Press Ctrl+C to stop.
node server.cjs
pause

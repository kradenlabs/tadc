@echo off
setlocal
cd /d "%~dp0"
if exist C:\msys64\mingw64\bin\g++.exe set "PATH=C:\msys64\mingw64\bin;%PATH%"
g++ -std=c++17 -O2 -Wall -static -ffunction-sections -Wl,--gc-sections -DTADC_SERVER TADC.cpp -o tadc-world.exe
exit /b %errorlevel%

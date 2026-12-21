@echo off
cd /d "%~dp0"
if exist C:\msys64\mingw64\bin\g++.exe set "PATH=C:\msys64\mingw64\bin;%PATH%"
setlocal
set "ICONOBJ=%TEMP%\TADC-%RANDOM%-%RANDOM%.res.o"
windres -i TADC.rc -O coff -o "%ICONOBJ%"
if errorlevel 1 exit /b 1
g++ -std=c++17 -O3 -Wall -static -mwindows TADC.cpp "%ICONOBJ%" -o "TADC - Sandbox.exe" -lgdi32 -lwinmm -lws2_32 -lwinhttp

@echo off
setlocal
cd /d "%~dp0"
set "output=%~1"
if not defined output set "output=Voyage.exe"
g++ -std=c++20 -O3 -Wall -Wextra -Wno-cast-function-type -static -o "%output%" main.cpp -lopengl32 -lgdi32 -lgdiplus -luser32
exit /b %errorlevel%

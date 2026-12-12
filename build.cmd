@echo off
setlocal
cd /d "%~dp0"
g++ -std=c++20 -O3 -Wall -Wextra -Wno-cast-function-type -static -o Voyage.exe main.cpp -lopengl32 -lgdi32 -lgdiplus -luser32
exit /b %errorlevel%

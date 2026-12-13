@echo off
setlocal
cd /d "%~dp0"
set "output=%~1"
if not defined output set "output=Voyage.exe"
set "flags=-std=c++20 -O3 -Wall -Wextra -Wno-cast-function-type -static"
set "libs=-lopengl32 -lgdi32 -lgdiplus -luser32 -lshlwapi"
if /i "%output%"=="voyage-gui.exe" goto gui
g++ %flags% -o "%output%" main.cpp %libs%
if errorlevel 1 exit /b 1
if not "%~1"=="" exit /b 0
:gui
windres -i voyage.rc -O coff -o voyage-res.o
if errorlevel 1 exit /b 1
g++ %flags% -DVOYAGE_GUI -mwindows -o voyage-gui-next.exe main.cpp voyage-res.o %libs%
if errorlevel 1 exit /b 1
move /y voyage-gui-next.exe voyage-gui.exe >nul 2>&1
if not errorlevel 1 exit /b 0
rem Windows can allow a running image to be renamed but not overwritten.
rem Keep that image intact and restore its name if publication fails.
if exist voyage-gui-previous.exe goto busy
ren voyage-gui.exe voyage-gui-previous.exe
if errorlevel 1 goto busy
ren voyage-gui-next.exe voyage-gui.exe
if not errorlevel 1 exit /b 0
ren voyage-gui-previous.exe voyage-gui.exe
:busy
echo Latest build is voyage-gui-next.exe. Close Voyage and rebuild to update voyage-gui.exe.
exit /b 1

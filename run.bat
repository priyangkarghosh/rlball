@echo off
setlocal enabledelayedexpansion

if not exist build (
    mkdir build
)

set SRC_FILES=
for /R src %%f in (*.cpp) do (
    set SRC_FILES=!SRC_FILES! "%%f"
)

REM --- Compile all files ---
g++ !SRC_FILES! -Iinclude -Llib -o build\game.exe -lraylib -lopengl32 -lgdi32 -lwinmm

if errorlevel 1 (
    echo Compilation failed!
    pause
    exit /b 1
)

REM --- Copy DLL  ---
copy /Y lib\libraylib.dll build\

REM --- Run the game ---
build\game.exe

pause

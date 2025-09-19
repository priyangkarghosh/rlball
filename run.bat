@echo off
REM --- Enable delayed variable expansion ---
setlocal enabledelayedexpansion

REM --- Create build folder if it doesn't exist ---
if not exist build (
    mkdir build
)

REM --- Find all .cpp files in src recursively and store them ---
set SRC_FILES=
for /R src %%f in (*.cpp) do (
    set SRC_FILES=!SRC_FILES! "%%f"
)

REM --- Compile all files ---
g++ !SRC_FILES! -Iinclude -Llib -o build\game.exe -lraylib -lopengl32 -lgdi32 -lwinmm

REM --- Check if compilation succeeded ---
if errorlevel 1 (
    echo Compilation failed!
    pause
    exit /b 1
)

REM --- Run the game ---
build\game.exe

REM --- Delete the executable after it closes ---
del build\game.exe

pause

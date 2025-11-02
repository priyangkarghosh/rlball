@echo off
setlocal enabledelayedexpansion
title ELEC377 Project Dual Build (Game + Headless)

echo ====================================
echo Building both versions...
echo ====================================

set START_TIME=%TIME%

if not exist build (
    echo Creating build directory...
    mkdir build
)

echo Scanning for source files...
set SRC_FILES=
for /R src %%f in (*.cpp) do (
    set SRC_FILES=!SRC_FILES! "%%f"
)
echo.

REM =======================================================
REM === Build 1: Normal Game with Raylib + Box2D ==========
REM =======================================================
echo ------------------------------------
echo [1/2] Building game.exe (Raylib build)
echo ------------------------------------
g++ !SRC_FILES! -std=c++17 -g -Isrc -Iinclude -Iinclude/raylib -Iinclude/box2d -Llib ^
    -o build\game.exe -lraylib -lbox2d -lopengl32 -lgdi32 -lwinmm -lws2_32

if errorlevel 1 (
    echo [ERROR] Game build failed!
    pause
    exit /b 1
)
echo [OK] Built game.exe successfully!
echo.

REM =======================================================
REM === Build 2: Headless PPO server without Raylib ========
REM =======================================================
echo ------------------------------------
echo [2/2] Building train_test.exe (no Raylib/Box2D)
echo ------------------------------------
g++ !SRC_FILES! -std=c++17 -g -Isrc -Iinclude -DHEADLESS_BUILD -Llib ^
    -o build\train_test.exe -lws2_32

if errorlevel 1 (
    echo [ERROR] Headless build failed!
    pause
    exit /b 1
)
echo [OK] Built train_test.exe successfully!
echo.

REM =======================================================
echo ====================================
echo Both builds completed successfully.
echo ====================================
echo.
echo Run tests with:
echo   build\game.exe --train   (Raylib linked)
echo   build\train_test.exe --train  (Headless test)
echo ====================================
pause

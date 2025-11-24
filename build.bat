@echo off
setlocal enabledelayedexpansion
title ELEC377 Project Build

set INFERENCE_SCRIPT_PATH=.\py\eval.py
set MODEL_PATH=.\model\rlsoc.zip
set VECNORM_PATH=.\model\vec_normalize.pkl

echo ====================================
echo Building...
echo ====================================
echo.

if "%1"=="--run-only" (
    if exist build\game.exe (
        echo Running existing game...
        build\game.exe
    ) else (
        echo ERROR: game.exe not found! Build first.
    )
    pause
    exit /b 0
)

REM --- Get start time ---
set START_TIME=%TIME%

REM --- Create build directory ---
if not exist build (
    echo Creating build directory...
    mkdir build
    if errorlevel 1 (
        echo ERROR: Failed to create build directory!
        pause
        exit /b 1
    )
)

REM --- Find all source files ---
echo Scanning for source files...
set SRC_FILES=
set FILE_COUNT=0
for /R src %%f in (*.cpp) do (
    set SRC_FILES=!SRC_FILES! "%%f"
    set /a FILE_COUNT+=1
    echo   Found: %%~nxf
)
if !FILE_COUNT! == 0 (
    echo ERROR: No .cpp files found in src directory!
    pause
    exit /b 1
)
echo Found !FILE_COUNT! source files.
echo.

REM --- Compile all files ---
echo Compiling...
echo Command: g++ !SRC_FILES! -std=c++17 -g -Isrc -Iinclude -Iinclude/raylib -Iinclude/box2d -Iinclude/python -Llib\python -o build\game.exe -lraylib -lbox2d -lpython313 -lopengl32 -lgdi32 -lwinmm -lws2_32
echo.
g++ !SRC_FILES! -std=c++17 -g -Isrc -Iinclude -Iinclude/raylib -Iinclude/box2d -Iinclude/python -Llib\raylib -Llib\box2d -Llib\python -o build\game.exe -lraylib -lbox2d -lpython313 -lopengl32 -lgdi32 -lwinmm -lws2_32
if errorlevel 1 (
    echo.
    echo ====================================
    echo COMPILATION FAILED!
    echo ====================================
    pause
    exit /b 1
)
echo Compilation successful!
echo.

REM --- Copy required DLLs ---
echo Copying required libraries...
if exist lib\raylib\libraylib.dll (
    copy /Y lib\raylib\libraylib.dll build\ >nul
    echo   Copied: libraylib.dll
) else (
    echo WARNING: lib\raylib\libraylib.dll not found!
)
if exist lib\box2d\libbox2d.dll (
    copy /Y lib\box2d\libbox2d.dll build\ >nul
    echo   Copied: libbox2d.dll
) else (
    echo WARNING: lib\box2d\libbox2d.dll not found!
)

REM --- Copy assets folder ---
echo Copying assets...
if exist include\assets (
    xcopy /Y /E /I include\assets build\include\assets >nul
    echo   Copied: assets folder
) else (
    echo WARNING: Assets folder not found at: include\assets
)

REM --- Copy Python embeddable package ---
echo Copying Python runtime...
if exist lib\python (
    xcopy /Y /E lib\python\* build\ >nul
    echo   Copied: Python embeddable package to build root
) else (
    echo WARNING: lib\python directory not found!
)

REM --- Copy inference script from absolute path ---
echo Copying inference script...
if exist "%INFERENCE_SCRIPT_PATH%" (
    copy /Y "%INFERENCE_SCRIPT_PATH%" build\ >nul
    for %%F in ("%INFERENCE_SCRIPT_PATH%") do echo   Copied: %%~nxF
) else (
    echo WARNING: Inference script not found at: %INFERENCE_SCRIPT_PATH%
)

REM --- Copy model file ---
echo Copying RL model file...
if exist "%MODEL_PATH%" (
    copy /Y "%MODEL_PATH%" build\ >nul
    for %%F in ("%MODEL_PATH%") do echo   Copied: %%~nxF
) else (
    echo WARNING: Model not found at: %MODEL_PATH%
)

REM --- Copy vec normalize file ---
if exist "%VECNORM_PATH%" (
    copy /Y "%VECNORM_PATH%" build\ >nul
    for %%F in ("%VECNORM_PATH%") do echo   Copied: %%~nxF
) else (
    echo WARNING: VecNormalize file not found at: %VECNORM_PATH%
)

REM --- Calculate build time ---
set END_TIME=%TIME%
echo.
echo Build completed at %END_TIME%
echo.

REM --- Check if we should run the game ---
if "%1"=="--no-run" (
    echo Build complete. Executable: build\game.exe
    pause
    exit /b 0
)

REM --- Check for --vtrain ---
if "%1"=="--vtrain" (
    if exist build\game.exe (
        echo Running visual training server...
        build\game.exe --vtrain
    ) else (
        echo ERROR: game.exe not found! Build first.
    )
    pause
    exit /b 0
)

REM --- Check for --train ---
if "%1"=="--train" (
    if exist build\game.exe (
        echo Running training server...
        build\game.exe --train
    ) else (
        echo ERROR: game.exe not found! Build first.
    )
    pause
    exit /b 0
)

REM --- Run the game ---
echo ====================================
echo RUNNING GAME
echo ====================================
echo.
build\game.exe
echo.
echo ====================================
echo GAME CLOSED
echo ====================================
pause
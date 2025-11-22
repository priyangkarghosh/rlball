@echo off
setlocal enabledelayedexpansion
title ELEC377 Project Build
echo ====================================
echo Building...
echo ====================================
echo.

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

REM --- Create obj directory for object files ---
if not exist build\obj (
    mkdir build\obj
)

REM --- Find all source files and compile only changed ones ---
echo Scanning for source files...
set OBJ_FILES=
set FILE_COUNT=0
set COMPILED_COUNT=0

for /R src %%f in (*.cpp) do (
    set /a FILE_COUNT+=1
    set SRC_FILE=%%f
    set OBJ_FILE=build\obj\%%~nf.o
    
    REM Check if object file exists and is newer than source
    set NEEDS_COMPILE=1
    if exist "!OBJ_FILE!" (
        for %%a in ("!SRC_FILE!") do set SRC_TIME=%%~ta
        for %%b in ("!OBJ_FILE!") do set OBJ_TIME=%%~tb
        
        REM Simple comparison - if object exists and timestamps match closely, skip
        if "!OBJ_TIME!" GEQ "!SRC_TIME!" (
            set NEEDS_COMPILE=0
        )
    )
    
    if !NEEDS_COMPILE! EQU 1 (
        echo   Compiling: %%~nxf
        g++ -c "%%f" -std=c++17 -g -Isrc -Iinclude -Iinclude/raylib -Iinclude/box2d -Iinclude/python -o "!OBJ_FILE!"
        if errorlevel 1 (
            echo.
            echo ====================================
            echo COMPILATION FAILED: %%~nxf
            echo ====================================
            pause
            exit /b 1
        )
        set /a COMPILED_COUNT+=1
    ) else (
        echo   Up-to-date: %%~nxf
    )
    
    set OBJ_FILES=!OBJ_FILES! "!OBJ_FILE!"
)

if !FILE_COUNT! == 0 (
    echo ERROR: No .cpp files found in src directory!
    pause
    exit /b 1
)

echo.
echo Found !FILE_COUNT! source files, compiled !COMPILED_COUNT! files.
echo.

REM --- Link if any files were compiled or exe doesn't exist ---
if !COMPILED_COUNT! GTR 0 (
    set NEEDS_LINK=1
) else if not exist build\game.exe (
    set NEEDS_LINK=1
) else (
    set NEEDS_LINK=0
)

if !NEEDS_LINK! EQU 1 (
    echo Linking...
    g++ !OBJ_FILES! -std=c++17 -g -Llib\raylib -Llib\box2d -Llib\python -o build\game.exe -lraylib -lbox2d -lpython313 -lopengl32 -lgdi32 -lwinmm -lws2_32
    
    if errorlevel 1 (
        echo.
        echo ====================================
        echo LINKING FAILED!
        echo ====================================
        pause
        exit /b 1
    )
    echo Linking successful!
) else (
    echo Executable up-to-date, skipping linking.
)
echo.

REM --- Copy required DLLs only if they changed ---
echo Checking libraries...
set COPIED_COUNT=0

if exist lib\raylib\libraylib.dll (
    set NEEDS_COPY=0
    if not exist build\libraylib.dll (
        set NEEDS_COPY=1
    ) else (
        for %%a in (lib\raylib\libraylib.dll) do set SRC_TIME=%%~ta
        for %%b in (build\libraylib.dll) do set DEST_TIME=%%~tb
        if "!SRC_TIME!" GTR "!DEST_TIME!" set NEEDS_COPY=1
    )
    if !NEEDS_COPY! EQU 1 (
        copy /Y lib\raylib\libraylib.dll build\ >nul
        echo   Updated: libraylib.dll
        set /a COPIED_COUNT+=1
    )
) else (
    echo WARNING: lib\raylib\libraylib.dll not found!
)

if exist lib\box2d\libbox2d.dll (
    set NEEDS_COPY=0
    if not exist build\libbox2d.dll (
        set NEEDS_COPY=1
    ) else (
        for %%a in (lib\box2d\libbox2d.dll) do set SRC_TIME=%%~ta
        for %%b in (build\libbox2d.dll) do set DEST_TIME=%%~tb
        if "!SRC_TIME!" GTR "!DEST_TIME!" set NEEDS_COPY=1
    )
    if !NEEDS_COPY! EQU 1 (
        copy /Y lib\box2d\libbox2d.dll build\ >nul
        echo   Updated: libbox2d.dll
        set /a COPIED_COUNT+=1
    )
) else (
    echo WARNING: lib\box2d\libbox2d.dll not found!
)

if !COPIED_COUNT! EQU 0 (
    echo   All libraries up-to-date.
)

REM --- Fast Python runtime check using timestamp comparison ---
echo Checking Python runtime...
if exist lib\python (
    set NEEDS_PYTHON_COPY=0
    
    REM Create a timestamp file to track last sync
    if not exist build\.python_sync_timestamp (
        echo First Python sync needed...
        set NEEDS_PYTHON_COPY=1
    ) else (
        REM Get the timestamp of our sync marker
        for %%a in (build\.python_sync_timestamp) do set SYNC_TIME=%%~ta
        
        REM Check if any file in lib\python is newer than our sync marker
        for /R lib\python %%f in (*) do (
            for %%t in ("%%f") do set FILE_TIME=%%~tt
            if "!FILE_TIME!" GTR "!SYNC_TIME!" (
                set NEEDS_PYTHON_COPY=1
                goto :python_copy_needed
            )
        )
    )
    
    :python_copy_needed
    if !NEEDS_PYTHON_COPY! EQU 1 (
        echo   Updating Python runtime...
        xcopy /Y /E /Q /I lib\python\* build\ >nul 2>&1
        REM Create/update timestamp marker
        echo. > build\.python_sync_timestamp
        echo   Updated: Python embeddable package
    ) else (
        echo   Python runtime up-to-date.
    )
) else (
    echo WARNING: lib\python directory not found!
)

REM --- Calculate build time ---
set END_TIME=%TIME%
echo.
echo Build completed at %END_TIME%
echo.

REM --- Check for --clean ---
if "%1"=="--clean" (
    echo Cleaning build directory...
    if exist build\obj rmdir /S /Q build\obj
    if exist build\game.exe del /Q build\game.exe
    if exist build\.python_sync_timestamp del /Q build\.python_sync_timestamp
    echo Clean complete.
    pause
    exit /b 0
)

REM --- Check for --force-python ---
if "%1"=="--force-python" (
    echo Forcing Python runtime update...
    if exist lib\python (
        xcopy /Y /E /Q /I lib\python\* build\ >nul 2>&1
        echo. > build\.python_sync_timestamp
        echo Python runtime updated.
    )
    pause
    exit /b 0
)

REM --- Check if we should run the game ---
if "%1"=="--no-run" (
    echo Build complete. Executable: build\game.exe
    pause
    exit /b 0
)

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
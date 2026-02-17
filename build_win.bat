@echo off
chcp 65001 >nul 2>&1
setlocal

:: ================================================================
::  Build script for AshtpGraphPlot (dynamic linking, D:\Qt)
::  Produces graphplot.exe + all needed DLLs in dist\ folder
:: ================================================================

:: --- Find Qt installation ---
set "QT_ROOT="
set "MINGW_ROOT="

:: Search common Qt locations
for %%D in (D:\Qt C:\Qt) do (
    if exist "%%D" (
        for /d %%V in ("%%D\6.*") do (
            if exist "%%V\mingw_64\bin\qt-cmake.bat" (
                set "QT_ROOT=%%V\mingw_64"
            )
        )
    )
)

:: Find MinGW in Qt Tools
for %%D in (D:\Qt C:\Qt) do (
    if exist "%%D\Tools" (
        for /d %%M in ("%%D\Tools\mingw*_64") do (
            if exist "%%M\bin\g++.exe" (
                set "MINGW_ROOT=%%M"
            )
        )
    )
)

if "%QT_ROOT%"=="" (
    echo [ERROR] Qt installation not found.
    echo Expected: D:\Qt\6.x.x\mingw_64 or C:\Qt\6.x.x\mingw_64
    pause
    exit /b 1
)

if "%MINGW_ROOT%"=="" (
    echo [ERROR] MinGW not found in Qt Tools.
    pause
    exit /b 1
)

echo Found Qt:    %QT_ROOT%
echo Found MinGW: %MINGW_ROOT%

:: --- Setup PATH ---
set "PATH=%MINGW_ROOT%\bin;%QT_ROOT%\bin;%PATH%"

:: --- Directories ---
set "SCRIPT_DIR=%~dp0"
set "SRC_DIR=%SCRIPT_DIR%src"
set "BUILD_DIR=%SCRIPT_DIR%build"
set "DIST_DIR=%SCRIPT_DIR%dist"

:: --- Clean and create build directory ---
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
mkdir "%BUILD_DIR%"
cd /d "%BUILD_DIR%"

:: --- Configure ---
echo.
echo [1/4] Configuring...
call "%QT_ROOT%\bin\qt-cmake.bat" "%SRC_DIR%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    echo [ERROR] CMake configuration failed.
    pause
    exit /b 1
)

:: --- Build ---
echo.
echo [2/4] Building...
cmake --build . -j %NUMBER_OF_PROCESSORS%
if errorlevel 1 (
    echo [ERROR] Build failed.
    pause
    exit /b 1
)

:: --- Create distribution folder ---
echo.
echo [3/4] Collecting files...
if exist "%DIST_DIR%" rmdir /s /q "%DIST_DIR%"
mkdir "%DIST_DIR%"
copy /y "%BUILD_DIR%\graphplot.exe" "%DIST_DIR%\" >nul

:: --- Deploy Qt DLLs ---
echo.
echo [4/4] Deploying Qt libraries...
"%QT_ROOT%\bin\windeployqt.exe" --release --no-translations --no-opengl-sw --no-system-d3d-compiler "%DIST_DIR%\graphplot.exe"
if errorlevel 1 (
    echo [WARNING] windeployqt reported issues, but the build may still work.
)

:: --- Done ---
echo.
echo ================================================================
echo   BUILD SUCCESSFUL
echo.
echo   Ready to use: %DIST_DIR%\
echo   Run:          %DIST_DIR%\graphplot.exe
echo.
echo   Copy the entire "dist" folder to any Windows PC.
echo ================================================================
echo.
pause

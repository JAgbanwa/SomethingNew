@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "APP=build-win32\Release\sum3_scanner_ui.exe"
if not exist "%APP%" (
    echo Application not built. Run BUILD_WINDOWS.cmd first.
    pause
    exit /b 1
)
echo Opening SumOf3Cubes Scan and Explore...
"%APP%"
if errorlevel 1 (
    echo.
    echo Application exited with an error.
    pause
    exit /b 1
)
endlocal

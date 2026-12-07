@echo off
setlocal EnableExtensions
cd /d "%~dp0"
if not exist "%~dp0sum3_scanner_ui.exe" (
    echo SumOf3Cubes Studio launcher is missing sum3_scanner_ui.exe.
    echo Extract the entire Windows runtime ZIP, not just this script.
    pause
    exit /b 1
)
if not exist "%~dp0data\examine.db" (
    echo Note: the bundled example data is missing. Custom databases can still be loaded.
)
"%~dp0sum3_scanner_ui.exe"
if errorlevel 1 (
    echo SumOf3Cubes Studio stopped with an error.
    pause
    exit /b 1
)
exit /b 0

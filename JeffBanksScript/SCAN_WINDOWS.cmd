@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "SCANNER=build-win32\Release\sum3_scanner_ui.exe"
if not exist "%SCANNER%" (
    echo Scanner not built. Run BUILD_WINDOWS.cmd first.
    pause
    exit /b 1
)
"%SCANNER%"
if errorlevel 1 (
    echo Scanner exited with error.
    pause
    exit /b 1
)
endlocal

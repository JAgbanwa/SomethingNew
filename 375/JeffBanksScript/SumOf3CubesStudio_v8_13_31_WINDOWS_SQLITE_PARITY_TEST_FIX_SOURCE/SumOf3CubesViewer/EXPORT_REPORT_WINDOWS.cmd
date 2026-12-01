@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "REPORT_EXE=%~dp0build-win32\Release\sum3_report.exe"
if not exist "%REPORT_EXE%" (
    echo Report utility missing. Run BUILD_WINDOWS.cmd first.
    exit /b 1
)
set "SOURCE=%~1"
if "%SOURCE%"=="" set "SOURCE=%~dp0data\examine.db"
set "DEST=%~2"
if "%DEST%"=="" set "DEST=%~dp0sum3_field_report.html"
set "STRIDE=%~3"
if "%STRIDE%"=="" set "STRIDE=8"
echo Writing offline research report with display sampling stride %STRIDE%...
echo Note: stride 1 is the complete loaded view and can require high RAM.
"%REPORT_EXE%" --db "%SOURCE%" --output "%DEST%" --sample-stride "%STRIDE%"
if errorlevel 1 (
    echo Report failed. Check the error above and output path.
    exit /b 1
)
echo.
echo Finished. Open "%DEST%" in any browser.
exit /b 0

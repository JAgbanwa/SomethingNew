@echo off
setlocal EnableExtensions
cd /d "%~dp0"
if not exist "build-win32\Release\sum3_slice_stats.exe" (
    echo Missing native C++ programs. Run BUILD_WINDOWS.cmd first.
    exit /b 1
)
if not exist "%CD%\.deps\temp" mkdir "%CD%\.deps\temp"
if errorlevel 1 exit /b 1
set "TEMP=%CD%\.deps\temp"
set "TMP=%TEMP%"
set "OUT=%CD%\.deps\acceptance\Sum3Acceptance-%RANDOM%-%RANDOM%"
if not exist "%CD%\.deps\acceptance" mkdir "%CD%\.deps\acceptance"
if errorlevel 1 exit /b 1
mkdir "%OUT%" || exit /b 1
echo Running native Windows scientific acceptance checks...
echo Reports will be kept in: "%OUT%"
ctest --test-dir build-win32 -C Release --output-on-failure > "%OUT%\ctest.log" 2>&1
if errorlevel 1 goto :failed
"build-win32\Release\sum3_audit.exe" --db "data\examine.db" --report "%OUT%\audit.txt" --json "%OUT%\audit.json" > "%OUT%\audit.log" 2>&1
if errorlevel 1 goto :failed
"build-win32\Release\sum3_slice_stats.exe" --db "data\examine.db" --output "%OUT%\census.csv" > "%OUT%\census.log" 2>&1
if errorlevel 1 goto :failed
"build-win32\Release\sum3_report.exe" --db "data\examine.db" --output "%OUT%\report.html" --sample-stride 8 > "%OUT%\report.log" 2>&1
if errorlevel 1 goto :failed
"build-win32\Release\sumof3cubes.exe" --db "data\examine.db" --sample-stride 14 --analyze > "%OUT%\preview.json" 2> "%OUT%\preview.log"
if errorlevel 1 goto :failed
powershell -NoProfile -Command "$p=Get-Content -Raw '%OUT%\preview.json' | ConvertFrom-Json; if($p.previewLowKAnchorsAdded -lt 1 -or $p.previewBasePoints -lt 1 -or $p.referenceRows -ne 205160) { exit 1 }"
if errorlevel 1 goto :failed
if not exist "%OUT%\census.csv" goto :failed
if not exist "%OUT%\audit.json" goto :failed
if not exist "%OUT%\report.html" goto :failed
echo.
echo HEADLESS ACCEPTANCE PASSED. Results: "%OUT%"
echo Note: This does NOT validate 3D OpenGL, interactive UI or performance.
exit /b 0
:failed
echo.
echo HEADLESS ACCEPTANCE FAILED. Logs and available outputs: "%OUT%"
for %%F in (ctest audit census report preview) do (
    if exist "%OUT%\%%F.log" echo   %%F.log
)
exit /b 1

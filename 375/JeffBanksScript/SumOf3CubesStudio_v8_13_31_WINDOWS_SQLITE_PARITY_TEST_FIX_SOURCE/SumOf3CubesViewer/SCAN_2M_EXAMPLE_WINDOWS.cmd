@echo off
setlocal EnableExtensions
cd /d "%~dp0"
if not exist "build-win32\Release\sum3_scan_batch.exe" (
  echo Build first with BUILD_WINDOWS.cmd
  pause
  exit /b 1
)
if not exist "data\scans" mkdir "data\scans"
set "DEST=data\scans\example_X3334456000_Y3313345000.db"
if exist "%DEST%" (
  echo That database already exists: %DEST%
  echo Scanner will not overwrite old research. Choose a new output name via SCAN_WINDOWS.cmd.
  pause
  exit /b 1
)
"build-win32\Release\sum3_scan_batch.exe" --x 3334456000 --y 3313345000 --x-steps 1000 --y-steps 1000 --output "%DEST%"
if errorlevel 1 goto :failed
echo.
echo Completed: %DEST%
echo Open it in SCAN_WINDOWS.cmd or with the viewer.
pause
exit /b 0
:failed
echo.
echo Scan failed.
pause
exit /b 1

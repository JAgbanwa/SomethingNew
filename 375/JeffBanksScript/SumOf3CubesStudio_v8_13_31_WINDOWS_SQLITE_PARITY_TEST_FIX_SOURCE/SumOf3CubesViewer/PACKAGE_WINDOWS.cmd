@echo off
setlocal EnableExtensions
cd /d "%~dp0"
echo Checking native Windows binaries before packaging...
if not exist "build-win32\Release\sum3_scanner_ui.exe" (
    echo Release application not built. Run BUILD_WINDOWS.cmd first.
    exit /b 1
)
if not exist "build-win32\Release\sumof3cubes.exe" (
    echo Viewer binary is missing. Run BUILD_WINDOWS.cmd first.
    exit /b 1
)
call VERIFY_WINDOWS.cmd
if errorlevel 1 (
    echo Packaging stopped: headless acceptance failed.
    exit /b 1
)
if not exist dist mkdir dist
cpack --config build-win32\CPackConfig.cmake -G ZIP -C Release -B dist
if errorlevel 1 (
    echo Packaging failed.
    exit /b 1
)
echo.
echo Windows release ZIP(s) created under dist\.
echo SHA-256 hashes:
for %%F in (dist\SumOf3CubesStudio-*-Windows-x64.zip) do (
    if exist "%%~fF" certutil -hashfile "%%~fF" SHA256
)
echo.
echo This is a RELEASE CANDIDATE until the graphical Windows acceptance checklist passes.
exit /b 0

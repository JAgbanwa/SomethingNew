@echo off
setlocal EnableExtensions
cd /d "%~dp0"
rem Opt-in cleanup of the exact vcpkg location created by previous releases.
rem Do not touch the shared vcpkg cache or other AppData content.
set "OLD_DIR=%LOCALAPPDATA%\SumOf3CubesStudio\vcpkg"
if not exist "%OLD_DIR%" (
    echo No previous Studio vcpkg installation found.
    exit /b 0
)
echo Previous releases could install vcpkg at:
echo   "%OLD_DIR%"
echo This old vcpkg may also be used by other builds.
echo The new build does NOT use this folder.
echo Only delete it if no other project depends on this installation.
choice /C YN /N /M "Delete the OLD Studio vcpkg folder? [Y/N] "
if errorlevel 2 exit /b 0
rmdir /S /Q "%OLD_DIR%"
if exist "%OLD_DIR%" (
    echo Unable to delete the old folder. Close any programs using it.
    exit /b 1
)
echo Old Studio-specific vcpkg folder removed.
echo No other AppData folders or shared caches were touched.
exit /b 0

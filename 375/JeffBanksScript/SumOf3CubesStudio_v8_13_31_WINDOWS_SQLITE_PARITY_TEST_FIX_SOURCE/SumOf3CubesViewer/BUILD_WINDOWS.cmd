@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
if errorlevel 1 exit /b 1

echo Building native Win32 + OpenGL with mandatory GMP/GMPXX.
echo Using original Visual Studio / CMake / CTest build flow.
echo Existing GMP/GMPXX is reused. Missing GMP is built locally with Visual Studio.

rem GMP must already be installed for MSVC x64, with both gmp.h and gmpxx.h.
rem Prefer an explicit GMP installation, then existing system and project paths.
set "GMP_INCLUDE_PATH="
set "GMP_LIB_PATH="
set "GMPXX_LIB_PATH="
set "GMP_FOUND_AT="
if defined GMP_INCLUDE_DIR if defined GMP_LIBRARY if defined GMPXX_LIBRARY call :probeExplicit
if not defined GMP_INCLUDE_PATH if defined GMP_ROOT call :probePrefix "%GMP_ROOT%"
if not defined GMP_INCLUDE_PATH if defined GMP_ROOT call :probePrefix "%GMP_ROOT%\x64-windows-static"
if not defined GMP_INCLUDE_PATH if defined GMP_ROOT call :probePrefix "%GMP_ROOT%\installed\x64-windows-static"
if not defined GMP_INCLUDE_PATH if defined VCPKG_ROOT call :probePrefix "%VCPKG_ROOT%\installed\x64-windows-static"
if not defined GMP_INCLUDE_PATH call :probePrefix "%~dp0third_party\gmp"
if not defined GMP_INCLUDE_PATH call :probePrefix "%~dp0.deps\installed\x64-windows-static"
if not defined GMP_INCLUDE_PATH call :probePrefix "%~dp0.deps\vcpkg\installed\x64-windows-static"
for /f "delims=" %%V in ('where vcpkg.exe 2^>nul') do if not defined GMP_INCLUDE_PATH call :probePrefix "%%~dpVinstalled\x64-windows-static"
for %%V in ("C:\vcpkg" "C:\src\vcpkg" "C:\tools\vcpkg" "C:\gmp" "C:\tools\gmp") do if not defined GMP_INCLUDE_PATH (
    call :probePrefix "%%~V"
    if not defined GMP_INCLUDE_PATH call :probePrefix "%%~V\installed\x64-windows-static"
)

if defined GMP_INCLUDE_PATH goto :configureWithGmp

echo No existing GMP/GMPXX installation was found.
echo Building missing GMP/GMPXX from source using Visual Studio; no vcpkg or drive mapping.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0SETUP_GMP_WINDOWS.ps1"
if errorlevel 1 goto :missingGmp
call :probePrefix "%~dp0third_party\gmp"
if not defined GMP_INCLUDE_PATH goto :missingGmp
goto :configureWithGmp

:configureWithGmp
echo Reusing GMP/GMPXX already present at "%GMP_FOUND_AT%".
cmake -S . -B build-win32 -A x64 "-DGMP_INCLUDE_DIR:PATH=%GMP_INCLUDE_PATH%" "-DGMP_LIBRARY:FILEPATH=%GMP_LIB_PATH%" "-DGMPXX_LIBRARY:FILEPATH=%GMPXX_LIB_PATH%"
if errorlevel 1 goto :failed

:build
cmake --build build-win32 --config Release --parallel
if errorlevel 1 goto :failed
ctest --test-dir build-win32 -C Release --output-on-failure
if errorlevel 1 goto :failed
echo.
echo BUILD SUCCESSFUL. Launch RUN_WINDOWS.cmd.
exit /b 0

:probeExplicit
if not exist "%GMP_INCLUDE_DIR%\gmp.h" exit /b 0
if not exist "%GMP_INCLUDE_DIR%\gmpxx.h" exit /b 0
if not exist "%GMP_LIBRARY%" exit /b 0
if not exist "%GMPXX_LIBRARY%" exit /b 0
set "GMP_INCLUDE_PATH=%GMP_INCLUDE_DIR%"
set "GMP_LIB_PATH=%GMP_LIBRARY%"
set "GMPXX_LIB_PATH=%GMPXX_LIBRARY%"
set "GMP_FOUND_AT=explicit GMP_INCLUDE_DIR/GMP_LIBRARY/GMPXX_LIBRARY"
exit /b 0

:probePrefix
if defined GMP_INCLUDE_PATH exit /b 0
if not exist "%~1\include\gmp.h" exit /b 0
if not exist "%~1\include\gmpxx.h" exit /b 0
set "CANDIDATE_GMP_LIB="
set "CANDIDATE_GMPXX_LIB="
for %%L in (gmp.lib libgmp.lib) do if not defined CANDIDATE_GMP_LIB if exist "%~1\lib\%%L" set "CANDIDATE_GMP_LIB=%~1\lib\%%L"
for %%L in (gmpxx.lib libgmpxx.lib) do if not defined CANDIDATE_GMPXX_LIB if exist "%~1\lib\%%L" set "CANDIDATE_GMPXX_LIB=%~1\lib\%%L"
if not defined CANDIDATE_GMP_LIB exit /b 0
if not defined CANDIDATE_GMPXX_LIB exit /b 0
set "GMP_INCLUDE_PATH=%~1\include"
set "GMP_LIB_PATH=%CANDIDATE_GMP_LIB%"
set "GMPXX_LIB_PATH=%CANDIDATE_GMPXX_LIB%"
set "GMP_FOUND_AT=%~1"
exit /b 0

:missingGmp
 echo.
 echo GMP/GMPXX setup did not complete; the application has not been built.
 echo Inspect the setup or MSBuild error above. All downloaded files are project-local.
 echo If GMP already exists, set GMP_ROOT to a directory containing include and lib.
 echo CLEAN_WINDOWS.cmd removes generated dependencies and build products.
 goto :failed

:failed
echo.
echo BUILD FAILED. See the first actual CMake or MSVC error above.
echo Requires Visual Studio Desktop development with C++, CMake, and GMP/GMPXX.
exit /b 1

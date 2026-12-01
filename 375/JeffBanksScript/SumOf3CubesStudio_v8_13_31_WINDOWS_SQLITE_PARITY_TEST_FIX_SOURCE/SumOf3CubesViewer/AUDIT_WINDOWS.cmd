@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "AUDITOR=build-win32\Release\sum3_audit.exe"
if not exist "%AUDITOR%" (
    echo Auditor not built. Run BUILD_WINDOWS.cmd first.
    exit /b 1
)
if "%~1"=="" (
    echo Usage: AUDIT_WINDOWS.cmd "path\to\file.db" ["path\to\report.txt"]
    echo Or choose File / Data - Verify dataset in the startup interface.
    exit /b 1
)
if "%~2"=="" (
    "%AUDITOR%" --db "%~1"
) else (
    "%AUDITOR%" --db "%~1" --report "%~2"
)
exit /b %errorlevel%

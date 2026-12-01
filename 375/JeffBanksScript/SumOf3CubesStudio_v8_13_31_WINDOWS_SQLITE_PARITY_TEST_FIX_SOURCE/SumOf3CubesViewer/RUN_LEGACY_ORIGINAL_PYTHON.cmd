@echo off
setlocal EnableExtensions
rem Faithfully run the user's unmodified Python reference with its relative examine.db.
rem This does not replace the GMP scanner or install any Python packages.
cd /d "%~dp0data"
if errorlevel 1 exit /b 1
where py.exe >nul 2>nul
if not errorlevel 1 (
    py -3 "%~dp0legacy\3dlatticeplot_3.py"
) else (
    where python.exe >nul 2>nul
    if errorlevel 1 (
        echo Python 3 was not found. To use the optional legacy viewer install Python 3,
        echo NumPy, PyQt5 and pyqtgraph, or use the native Windows viewer.
        exit /b 1
    )
    python "%~dp0legacy\3dlatticeplot_3.py"
)
exit /b %errorlevel%

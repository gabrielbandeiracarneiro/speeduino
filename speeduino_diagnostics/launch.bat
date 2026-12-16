@echo off
REM Speeduino Diagnostics & High-Speed Logger Launcher
REM This batch file sets up the environment and launches the application

cd /d "%~dp0"

echo.
echo ============================================
echo  Speeduino Diagnostics & High-Speed Logger
echo ============================================
echo.

REM Check if Python is available
python --version >nul 2>&1
if errorlevel 1 (
    echo ERROR: Python not found in PATH
    echo Please install Python 3.8+ from https://python.org
    pause
    exit /b 1
)

REM Check if dependencies are installed
python -c "import serial, pyqtgraph, PyQt6, numpy, crcmod" >nul 2>&1
if errorlevel 1 (
    echo Installing dependencies...
    pip install -r requirements.txt
    if errorlevel 1 (
        echo ERROR: Failed to install dependencies
        pause
        exit /b 1
    )
)

echo Launching application...
echo.

python run.py

echo.
echo Application closed.
pause
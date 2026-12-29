@echo off
rem Vino Aldrin E, 192511481
cd /d "%~dp0"
if not "%~1"=="go" (start "" /max cmd /c ""%~f0" go %*" & exit /b)
title CSA0402 Assignment 2 - Vino Aldrin E - 192511481
shift
wsl -- bash ./run_laptop.sh %1 %2 %3 %4 %5 %6
timeout /t 5

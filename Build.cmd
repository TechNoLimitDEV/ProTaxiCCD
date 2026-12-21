@echo off
setlocal
where py >nul 2>nul
if errorlevel 1 goto usepython
py -3 -B "%~dp0build.py"
goto result
:usepython
python -B "%~dp0build.py"
:result
if errorlevel 1 (
  echo Install Python 3.10 or later with Tk support from python.org and try again.
  pause
  exit /b 1
)

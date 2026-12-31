@echo off
setlocal
cd /d "%~dp0"
set "PY="
for %%P in (python.exe py.exe python3.exe) do if not defined PY (
  %%P -c "import sys, tkinter; sys.exit(sys.version_info < (3, 9))" >nul 2>nul && set "PY=%%P"
)
if not defined PY (
  echo Ebbur Studio needs Python 3.9 or newer.
  echo Get it free from https://www.python.org/downloads/ and tick "Add python.exe to PATH".
  pause
  exit /b 1
)
%PY% -c "import PIL" >nul 2>nul || (
  echo Ebbur Studio needs Pillow, a free picture library for Python.
  choice /m "Download and install it now"
  if errorlevel 2 exit /b 1
  %PY% -m pip install --user pillow
  %PY% -c "import PIL" >nul 2>nul || (echo Pillow could not be installed. & pause & exit /b 1)
)
for /f "delims=" %%E in ('%PY% -c "import sys, os; print(os.path.join(os.path.dirname(sys.executable), 'pythonw.exe'))"') do set "PYW=%%E"
if exist "%PYW%" (start "" "%PYW%" app\main.py) else (start "Ebbur Studio" /min %PY% app\main.py)

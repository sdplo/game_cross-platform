@echo off
setlocal
chcp 65001 > nul
pushd "%~dp0" || goto failed

set "venv_python=.venv\Scripts\python.exe"
if exist "%venv_python%" goto venv

py -3 -c "import sys" >nul 2>&1
if not errorlevel 1 goto launcher
python -c "import sys" >nul 2>&1
if errorlevel 1 goto missing
set "python_cmd=python"
goto system_check

:launcher
set "python_cmd=py -3"

:system_check
%python_cmd% -c "import sly" >nul 2>&1
if errorlevel 1 goto create_venv
%python_cmd% -X utf8 mini1c.py task12.1c
goto save_status

:create_venv
%python_cmd% -m venv .venv
if errorlevel 1 goto save_status

:venv
"%venv_python%" -c "import sly" >nul 2>&1
if not errorlevel 1 goto run_venv
"%venv_python%" -m pip install sly==0.5
if errorlevel 1 goto save_status

:run_venv
"%venv_python%" -X utf8 mini1c.py task12.1c

:save_status
set "status=%errorlevel%"
popd
pause
exit /b %status%

:missing
echo Python 3.10+ was not found. Install Python and try again.
popd
:failed
pause
exit /b 1

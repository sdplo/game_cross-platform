@echo off
setlocal
chcp 65001 > nul
pushd "%~dp0" || exit /b 1
py -3 -c "import sys" >nul 2>nul
if errorlevel 1 (
    python -X utf8 lisp.py
) else (
    py -3 -X utf8 lisp.py
)
set "task_status=%errorlevel%"
popd
exit /b %task_status%

@echo off
setlocal
chcp 65001 > nul
pushd "%~dp0" || exit /b 1
py -3 -c "import sys" >nul 2>nul
if errorlevel 1 (
    python -X utf8 lisp.py "task8.lisp"
) else (
    py -3 -X utf8 lisp.py "task8.lisp"
)
set "task_status=%errorlevel%"
popd
pause
exit /b %task_status%

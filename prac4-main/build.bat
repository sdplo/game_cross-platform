@echo off
setlocal
cd /d "%~dp0"
if not defined CC set "CC=x86_64-w64-mingw32-gcc"
if not defined CLANG set "CLANG=clang"
if not exist bin\windows mkdir bin\windows

if not "%~1"=="" (
    for %%N in (1 2 3 4 5 6 7 8 9) do if "%~1"=="%%N" (
        call :native %%N
        exit /b
    )
    echo Usage: build.bat [1-9] 1>&2
    exit /b 2
)
for %%N in (1 2 3 4 5 6 7 8 9) do (
    call :native %%N
    if errorlevel 1 exit /b 1
)
where "%CLANG%" >nul 2>nul
if errorlevel 1 (
    where emcc >nul 2>nul
    if errorlevel 1 (
        echo Install clang and lld, or emcc, to rebuild Wasm. 1>&2
        exit /b 1
    )
    set "CLANG=emcc"
    set "TARGET="
) else (
    set "TARGET=--target=wasm32"
)
for %%N in (10 11) do (
    call "%CLANG%" %TARGET% -std=c11 -Wall -Wextra -Werror -O2 -nostdlib -Wl,--no-entry -Wl,--export-all wasm\task%%N.c -o wasm\task%%N.wasm
    if errorlevel 1 exit /b 1
)
exit /b 0

:native
"%CC%" -std=c11 -Wall -Wextra -Werror -O2 -g -static -static-libgcc -finput-charset=UTF-8 -fexec-charset=UTF-8 "src\task%1.c" src\common\io.c src\common\assembler.c src\common\stack.c src\common\register.c -o "bin\windows\task%1.exe"
exit /b %errorlevel%

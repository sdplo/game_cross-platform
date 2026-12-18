@echo off
rem Switch to the folder containing this batch file.
cd /d "%~dp0" || exit /b 1

rem Stop if any compilation fails.
gcc -std=c99 -Wall -Wextra -Wpedantic task1.c -o task1.exe || exit /b 1
gcc -std=c99 -Wall -Wextra -Wpedantic task2.c -o task2.exe || exit /b 1
gcc -std=c99 -Wall -Wextra -Wpedantic task3.c -o task3.exe || exit /b 1

echo Build completed.
exit /b 0
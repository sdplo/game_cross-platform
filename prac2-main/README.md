# Лабораторная работа по кроссплатформенной разработке

Один проект CMake собирает 12 задач на C, Lua, SDL2, Python и C#. Ниже приведены команды для 64-разрядных Windows и Ubuntu. Выбери один способ сборки и запускай команды из папки `pr2`, если в инструкции явно не указан переход в другую папку.

## 1. Подготовка проекта

1. Скопируй папку `pr2` целиком. В Windows в примерах она лежит в `D:\kisport\pr2`, в Ubuntu — в домашней папке `~/pr2`.
2. Убедись, что рядом с `CMakeLists.txt` есть `lua-5.4.9/src/lua.h`. Если исходники Lua ещё не распакованы, положи [архив Lua 5.4.9](https://www.lua.org/ftp/lua-5.4.9.tar.gz) рядом с `CMakeLists.txt` и выполни:

   ```sh
   tar -xzf lua-5.4.9.tar.gz
   ```

3. Lua компилируется из этих исходников как статическая библиотека. Для запуска Lua-скриптов в проекте есть собственный интерпретатор `lua_lab_cli`. Для Python достаточно стандартной библиотеки с `ctypes`. Проект C# использует .NET 8 и штатный `DllImport`. Файл `global.json` выбирает установленный SDK ветки 8.0 при запуске команд из папки проекта.

## 2. Ubuntu с GCC

### Установка и сборка

Открой терминал. В Ubuntu 24.04 LTS выполни команды ниже. Для других выпусков проверь наличие .NET 8 в [таблице пакетов для Ubuntu](https://learn.microsoft.com/en-us/dotnet/core/install/linux-ubuntu-install).

```bash
sudo apt update
sudo apt install build-essential cmake libsdl2-dev python3 dotnet-sdk-8.0
gcc --version
cmake --version
python3 --version
dotnet --list-sdks

cd ~/pr2
cmake -S . -B build-linux -DBUILD_SDL_TASKS=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
cmake --build build-linux
```

В WSL перейди в `/mnt/d/kisport/pr2`, если проект лежит на Windows-диске D. Для задач 8–9 нужен рабочий графический сеанс, например WSLg.

### Запуск задач 1–9

```bash
./build-linux/task1
echo "1 -5 6" | ./build-linux/task2
./build-linux/task3

cd build-linux
./lua_lab_cli ../check_hex.lua
./lua_lab_cli ../check_sum.lua
./lua_lab_cli ../check_utils.lua
cd ..

./build-linux/task7
./build-linux/sdl_lua black_square.lua
./build-linux/sdl_lua coin_game.lua
```

### Запуск задач 10–12

```bash
python3 bench_rsqrt.py build-linux
python3 bench_smooth.py build-linux

cd build-linux
./lua_lab_cli ../demo_labmath.lua
cd ..
python3 demo_labmath.py build-linux
dotnet build csharp/LabDemo.csproj -c Release -o build-linux
dotnet ./build-linux/LabDemo.dll
```

## 3. Windows с MinGW

### Установка

1. Установи [MSYS2](https://www.msys2.org/) и из меню «Пуск» открой **MSYS2 UCRT64**.
2. Выполни `pacman -Syu`. Если MSYS2 попросит закрыть окно, открой **MSYS2 UCRT64** снова и повтори команду. Затем установи компилятор, CMake, Ninja и SDL2. [Пакет SDL2 для UCRT64](https://packages.msys2.org/package/mingw-w64-ucrt-x86_64-SDL2)

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-SDL2
   ```

3. Установи [Python 3 для Windows](https://www.python.org/downloads/windows/) и [.NET 8 SDK x64](https://dotnet.microsoft.com/download/dotnet/8.0). Если установщик Python предлагает добавить Python в PATH, включи эту опцию. Открой новое окно `cmd.exe` и проверь команды `py -3 --version` и `dotnet --list-sdks`. Если в твоей установке Python вызывается командой `python`, используй её вместо `py -3` в примерах ниже.

### Сборка и запуск задач 1–9

В **MSYS2 UCRT64** выполни:

```bash
cd /d/kisport/pr2
cmake -S . -B build-mingw -G Ninja -DBUILD_SDL_TASKS=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
cmake --build build-mingw

./build-mingw/task1.exe
echo "1 -5 6" | ./build-mingw/task2.exe
./build-mingw/task3.exe

cd build-mingw
./lua_lab_cli.exe ../check_hex.lua
./lua_lab_cli.exe ../check_sum.lua
./lua_lab_cli.exe ../check_utils.lua
cd ..

./build-mingw/task7.exe
./build-mingw/sdl_lua.exe black_square.lua
./build-mingw/sdl_lua.exe coin_game.lua
```

### Запуск задач 10–12

Открой обычное окно **Командной строки** (`cmd.exe`). Путь к `ucrt64\bin` ниже соответствует стандартной установке MSYS2. Если установил MSYS2 в другую папку, замени путь.

```bat
cd /d D:\kisport\pr2
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
py -3 bench_rsqrt.py build-mingw
py -3 bench_smooth.py build-mingw

cd build-mingw
lua_lab_cli.exe ..\demo_labmath.lua
cd ..
py -3 demo_labmath.py build-mingw
dotnet build csharp\LabDemo.csproj -c Release -o build-mingw
dotnet build-mingw\LabDemo.dll
```

## 4. Windows с Visual Studio

### Установка

1. В [Visual Studio Installer](https://learn.microsoft.com/cpp/build/vscpp-step-0-installation) выбери **«Разработка классических приложений на C++»**. Проверь, что выбраны MSVC, Windows SDK и **C++ CMake tools for Windows**.
2. Установи [Python 3 x64](https://www.python.org/downloads/windows/), [.NET 8 SDK x64](https://dotnet.microsoft.com/download/dotnet/8.0) и [Git для Windows](https://git-scm.com/install/windows), если их ещё нет.
3. В меню «Пуск» открой **x64 Native Tools Command Prompt for VS**. Если vcpkg ещё не установлен, сначала выполни первые две строки. Затем установи SDL2. [Инструкция Microsoft по vcpkg](https://learn.microsoft.com/en-us/vcpkg/consume/classic-mode)

   ```bat
   git clone https://github.com/microsoft/vcpkg D:\kisport\vcpkg
   D:\kisport\vcpkg\bootstrap-vcpkg.bat
   D:\kisport\vcpkg\vcpkg.exe install sdl2:x64-windows
   ```

### Сборка и запуск задач 1–9

В том же окне выполни:

```bat
cd /d D:\kisport\pr2
chcp 65001
cmake -S . -B build-msvc -G "NMake Makefiles" -DBUILD_SDL_TASKS=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=D:/kisport/vcpkg/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build-msvc
set "PATH=D:\kisport\vcpkg\installed\x64-windows\bin;%PATH%"

build-msvc\task1.exe
echo 1 -5 6 | build-msvc\task2.exe
build-msvc\task3.exe

cd build-msvc
lua_lab_cli.exe ..\check_hex.lua
lua_lab_cli.exe ..\check_sum.lua
lua_lab_cli.exe ..\check_utils.lua
cd ..

build-msvc\task7.exe
build-msvc\sdl_lua.exe black_square.lua
build-msvc\sdl_lua.exe coin_game.lua
```

### Запуск задач 10–12

```bat
py -3 bench_rsqrt.py build-msvc
py -3 bench_smooth.py build-msvc

cd build-msvc
lua_lab_cli.exe ..\demo_labmath.lua
cd ..
py -3 demo_labmath.py build-msvc
dotnet build csharp\LabDemo.csproj -c Release -o build-msvc
dotnet build-msvc\LabDemo.dll
```

## 5. Что должно получиться

| Задача | Ожидаемый результат |
|---|---|
| 1 | `Привет, мир!` |
| 2 | Для коэффициентов `1 -5 6` выводится `D = 1`. При ручном вводе дробных коэффициентов используй точку. |
| 3 | Пять чисел. Первые два — `270369` и `67634689`. |
| 4–6 | Соответственно `hex OK`, `sum OK` и `utils OK`. |
| 7 | Имена файлов в `pr2` и строка `files OK`. Порядок имён может различаться. |
| 8 | Чёрный квадрат на белом фоне. Закрой окно или нажми Esc. |
| 9 | Стрелки двигают синий квадрат. Собери пять монет. После последней монеты фон станет зелёным. Для выхода нажми Esc. |
| 10 | Для `x = 4` приближение около `0.49915358`, точное значение `0.5`, затем время двух циклов. |
| 11 | Первые пять сглаженных значений и время двух реализаций. Скрипт проверяет совпадение результатов. |
| 12 | Каждый из трёх примеров выводит `rnd = 270369`, `sum = 70`, `rsqrt(4) ≈ 0.499154` и сглаженный ряд `10, 15, 12.5, 21.25`. |

### Как устроены задачи 10–12

- **Общая библиотека.** CMake собирает `labmath.dll` в Windows и `liblabmath.so` в Linux из `labmath.c`. Модуль `labmath_lua` переводит аргументы со стека Lua в типы C и вызывает ту же библиотеку, которую загружают Python и C#.
- **Обратный квадратный корень.** `rsqrt` использует 32-битный `float` IEEE 754. `memcpy` переносит биты во временное целое. Константа `0x5f3759df` даёт начальное приближение, после чего выполняется один шаг Ньютона. Замер C включает отдельный вызов через `ctypes` для каждого числа. Скорость самого алгоритма внутри C этот эксперимент отдельно не измеряет.
- **Сглаживание.** Первый элемент сохраняется. Каждый следующий вычисляется как `alpha * x[i] + (1 - alpha) * y[i - 1]`, где `alpha` берётся от 0 до 1. Python преобразует список в массив `ctypes.c_double`, передаёт его в C вместе с длиной и читает обновлённые элементы. В замер сглаживания входит вызов C, а буферы готовятся заранее.
- **Вызов из трёх языков.** Lua возвращает сглаженную копию таблицы. В Python и C# функция изменяет переданный массив. Пустой массив можно передавать с длиной 0.

### Если программа не запускается

- Если CMake не находит SDL2, проверь установленный пакет и терминал сборки. Для MSYS2 используй именно **UCRT64**, для Visual Studio проверь путь к `vcpkg.cmake`. Если меняешь компилятор или файл toolchain, укажи новую папку через `-B`.
- Если Lua пишет `module not found`, перейди в папку сборки перед запуском `lua_lab_cli`. Скрипты задач 1, 3 и 7 и команды SDL из инструкции запускаются из `pr2`.
- Если Python не находит C-библиотеку, проверь последний аргумент команды. Он должен указывать на папку, в которой лежит `labmath.dll` или `liblabmath.so`.
- Если C# сообщает `DllNotFoundException`, проверь, что `LabDemo.dll` и C-библиотека находятся в одной папке. Разрядность .NET, Python и нативной библиотеки должна совпадать.

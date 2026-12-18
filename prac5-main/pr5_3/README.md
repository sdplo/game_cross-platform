# Задача 3. Аккумуляторная учебная виртуальная машина

Нужен Python 3.8 или новее. Используется стандартная библиотека.

## Этап 1. Язык ассемблера

Исходник — CSV в UTF-8. Первая строка содержит заголовок `op,b`.
Дальше в каждой строке идут мнемоника и один десятичный операнд через
запятую. Пустые строки пропускаются. Команды пишутся строчными буквами.

```csv
op,b
load,-42
write,120
sgn,120
write,140
```

Этот пример сохраняет −42 в ячейке 120, вычисляет его знак и сохраняет −1
в ячейке 140.

| Команда | Смысл поля B | Действие |
|---|---|---|
| `load` | Константа от −1073741824 до 1073741823 | `acc = B` |
| `read` | Смещение от 0 до 2047 | `acc = mem[acc + B]` |
| `write` | Адрес от 0 до 2147483647 | `mem[B] = acc` |
| `sgn` | Адрес от 0 до 2147483647 | `acc = sgn(mem[B])` |

## Этап 2. Упаковка и проверка байтов

| Команда | Длина | A, биты 0–7 | Биты поля B |
|---|---:|---:|---|
| `load` | 5 байт | 143 | 8–38 |
| `read` | 3 байта | 227 | 8–18 |
| `write` | 5 байт | 251 | 8–38 |
| `sgn` | 5 байт | 48 | 8–38 |

Ассемблер сдвигает поле B на 8 бит и объединяет его с кодом команды
операцией `|`. В little-endian первым записывается младший байт.
Перед сдвигом маска `(1 << 31) - 1` оставляет у отрицательной
константы `load` 31-битный дополнительный код. Например, для −1
поле B равно `0x7FFFFFFF`, а вся команда — `8F FF FF FF 7F`.

Флаг `--test` печатает поля, байты и размер записанного бинарника.
Для `test_spec.csv` ожидаются:

```text
0x8F, 0x7B, 0x02, 0x00, 0x00
0xE3, 0x05, 0x02
0xFB, 0x20, 0x00, 0x00, 0x00
0x30, 0xE3, 0x02, 0x00, 0x00
Размер файла: 18 байт
```

## Этап 3. Память и интерпретатор

Каждый байт бинарника загружается в отдельную ячейку, начиная с адреса 0.
Команды и целочисленные данные используют один словарь. Если запись
затронет байты будущей команды, интерпретатор прочитает их новые
значения. Изначально `acc` равен 0, а незаписанные ячейки читаются
как 0. Отрицательный итоговый адрес `acc + B` считается ошибкой.

`pc` указывает на первый байт команды. Сначала интерпретатор читает
код операции, затем по нему определяет длину команды и собирает поле
B из двух или четырёх следующих байтов. После выполнения команда
увеличивает `pc` на 3 или 5. Выполнение заканчивается на границе
исходного бинарника. Для восстановления знака `load` интерпретатор
проверяет бит 30 поля B и при единице вычитает `2**31`.

Аргументы интерпретатора идут в порядке `бинарник дамп начало конец`.
В JSON обе границы включены. Адреса — строковые ключи JSON-объекта,
содержимое ячеек — целые числа. В примере дампа ячейка 140 содержит
знак отрицательного числа:

```json
{
  "140": -1
}
```

## Этап 4. Проверка копирования и знака

- `test_spec.csv` проверяет упаковку и запускается целиком. После
  `load,635` команда `read,517` читает ячейку 1152, где находится 0.
  `write,32` записывает 0 в ячейку 32. Последняя `sgn,739`
  также получает 0 и оставляет его в аккумуляторе.
- `copy_array.csv` кладёт `-12, 0, 37, 255` по адресам 120–123 и
  копирует их в 140–143. Перед чтением каждого элемента программа
  снова загружает базу 120, потому что сама операция чтения
  заменяет содержимое аккумулятора.
- `test_sgn.csv` читает знаки чисел `-42, 0, 17` из ячеек 120–122
  и сохраняет `-1, 0, 1` в ячейках 140–142.

## Этап 5. Знак вектора из пяти элементов

Все три программы сначала заполняют ячейки 128–132 исходными данными.
Затем для каждого адреса выполняют `sgn,адрес` и `write,адрес`.
Первая команда помещает знак в аккумулятор, вторая заменяет им
элемент в его исходной ячейке.

| Файл | Исходный вектор | Результат в ячейках 128–132 |
|---|---|---|
| `vector_sgn.csv` | `-12, 0, 37, -5, 9` | `-1, 0, 1, -1, 1` |
| `vector_sgn_2.csv` | `7, -1, 0, 0, -200` | `1, -1, 0, 0, -1` |
| `vector_sgn_3.csv` | `1073741823, -1073741824, 0, 1, -1` | `1, -1, 0, 1, -1` |

## Запуск с нуля

На Fedora при необходимости установи Python командой
`sudo dnf install python3`. На Windows установи Python с
[python.org](https://www.python.org/downloads/windows/) и открой PowerShell.
На обеих системах бинарники и дампы сохраняются в подпапку `out`.

### Fedora, Bash

Перейди в каталог, содержащий `pr5_3`, и выполни:

```bash
cd pr5_3
python3 --version
mkdir -p out
python3 assembler.py test_spec.csv out/test_spec.bin --test
python3 interpreter.py out/test_spec.bin out/test_spec.json 0 32
python3 assembler.py copy_array.csv out/copy_array.bin
python3 interpreter.py out/copy_array.bin out/copy_array.json 120 143
python3 assembler.py test_sgn.csv out/test_sgn.bin
python3 interpreter.py out/test_sgn.bin out/test_sgn.json 140 142
for name in vector_sgn vector_sgn_2 vector_sgn_3; do
  python3 assembler.py "$name.csv" "out/$name.bin"
  python3 interpreter.py "out/$name.bin" "out/$name.json" 128 132
done
cat out/test_spec.json out/copy_array.json out/test_sgn.json out/vector_sgn*.json
```

### Windows, PowerShell

```powershell
Set-Location D:\kisport\pr5_3
py -3 --version
New-Item -ItemType Directory -Path out -Force | Out-Null
py -3 assembler.py test_spec.csv out/test_spec.bin --test
py -3 interpreter.py out/test_spec.bin out/test_spec.json 0 32
py -3 assembler.py copy_array.csv out/copy_array.bin
py -3 interpreter.py out/copy_array.bin out/copy_array.json 120 143
py -3 assembler.py test_sgn.csv out/test_sgn.bin
py -3 interpreter.py out/test_sgn.bin out/test_sgn.json 140 142
foreach ($name in 'vector_sgn', 'vector_sgn_2', 'vector_sgn_3') {
    py -3 assembler.py "$name.csv" "out/$name.bin"
    py -3 interpreter.py "out/$name.bin" "out/$name.json" 128 132
}
Get-Content out/test_spec.json, out/copy_array.json, out/test_sgn.json, out/vector_sgn*.json
```

Если Python доступен под именем `python`, можно использовать его
вместо `py -3`. При успешном запуске без `--test` скрипты сохраняют
файлы без вывода в консоль. Последняя команда показывает дампы.

## Пять Git-коммитов

Выполняй из `pr5_3`. Для новой локальной истории сначала введи
`git init -b main`. При необходимости задай свои `user.name` и
`user.email` через `git config`. Для каждого этапа добавляй только
указанные исходники.

```sh
git add -- README.md
git commit -m "Этап 1. Описать CSV-язык аккумуляторной УВМ"

git add -- assembler.py test_spec.csv
git commit -m "Этап 2. Реализовать ассемблер и проверку байтов"

git add -- interpreter.py
git commit -m "Этап 3. Реализовать интерпретатор и JSON-дамп"

git add -- copy_array.csv test_sgn.csv
git commit -m "Этап 4. Добавить тесты копирования и знака"

git add -- vector_sgn.csv vector_sgn_2.csv vector_sgn_3.csv
git commit -m "Этап 5. Добавить три примера вычисления знака вектора"
```

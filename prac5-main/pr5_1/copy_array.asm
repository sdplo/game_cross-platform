; Исходный массив в ячейках 64–67.
load 0, 64
load 1, -12
write 0, 0, 1
load 1, 0
write 1, 0, 1
load 1, 37
write 2, 0, 1
load 1, -5
write 3, 0, 1

; Читаем через регистр 2 и сохраняем результат через регистр 3.
; Регистр 4 содержит базовый адрес массива-приёмника.
load 4, 80
load 2, 64
read 3, 2
write 0, 4, 3
load 2, 65
read 3, 2
write 1, 4, 3
load 2, 66
read 3, 2
write 2, 4, 3
load 2, 67
read 3, 2
write 3, 4, 3

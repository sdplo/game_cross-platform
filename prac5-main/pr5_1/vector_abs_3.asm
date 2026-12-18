; Заполняем исходный вектор в ячейках 64–71.
load 0, 64
load 1, -67108864
write 0, 0, 1
load 1, 67108863
write 1, 0, 1
load 1, 0
write 2, 0, 1
load 1, 1
write 3, 0, 1
load 1, -1
write 4, 0, 1
load 1, 2048
write 5, 0, 1
load 1, -4096
write 6, 0, 1
load 1, 42
write 7, 0, 1

; Считываем каждый элемент через регистр 2 в регистр 3.
; Регистр 4 указывает на очередную ячейку результата (80–87).
load 2, 64
read 3, 2
load 4, 80
abs 4, 3

load 2, 65
read 3, 2
load 4, 81
abs 4, 3

load 2, 66
read 3, 2
load 4, 82
abs 4, 3

load 2, 67
read 3, 2
load 4, 83
abs 4, 3

load 2, 68
read 3, 2
load 4, 84
abs 4, 3

load 2, 69
read 3, 2
load 4, 85
abs 4, 3

load 2, 70
read 3, 2
load 4, 86
abs 4, 3

load 2, 71
read 3, 2
load 4, 87
abs 4, 3

CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Wpedantic

# В Windows исполняемые файлы получают расширение .exe.
ifeq ($(OS),Windows_NT)
EXE = .exe
else
EXE =
endif

.PHONY: all packed

# Обычный вызов make собирает три отдельные программы.
all: task1$(EXE) task2$(EXE) task3$(EXE)

# $< — первый файл после двоеточия, $@ — имя цели.
task1$(EXE): task1.c Makefile
	$(CC) $(CFLAGS) $< -o $@

task2$(EXE): task2.c Makefile
	$(CC) $(CFLAGS) $< -o $@

task3$(EXE): task3.c Makefile
	$(CC) $(CFLAGS) $< -o $@

# Отдельная команда make packed собирает задачу 3 с упаковкой полей.
packed: task3_packed$(EXE)

task3_packed$(EXE): task3.c Makefile
	$(CC) $(CFLAGS) -fpack-struct=1 $< -o $@
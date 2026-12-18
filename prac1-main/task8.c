#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <stdio.h>

int main(int argc, char *argv[])
{
    /* Без аргументов смотрим текущую папку. Точка обозначает её путь. */
    const char *path = ".";
    if (argc == 2) {
        path = argv[1];
    } else if (argc > 2) {
        fprintf(stderr, "Использование: %s [папка]\n", argv[0]);
        return 1;
    }

    /* dir нужен, чтобы читать записи из открытой папки. */
    DIR *dir = opendir(path);
    if (dir == NULL) {
        perror(path);
        return 1;
    }

    /* status равен 0 при успехе и 1, если произошла ошибка. */
    int status = 0;

    while (1) {
        /* Обнуляем код ошибки, чтобы отличить конец списка от ошибки. */
        errno = 0;
        struct dirent *entry = readdir(dir);

        if (entry == NULL) {
            if (errno != 0) {
                perror("readdir");
                status = 1;
            }
            break;
        }

        /* Имена с точкой в начале пропускаем, включая "." и "..". */
        if (entry->d_name[0] != '.') {
            puts(entry->d_name);
        }
    }

    /* Закрываем папку даже в случае ошибки чтения. */
    if (closedir(dir) != 0) {
        perror("closedir");
        status = 1;
    }

    return status;
}
#include "io.h"
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

const int32_t demo_sum[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 0};
const int32_t demo_coefficients[3] = {1, -3, 2};

void console_setup(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

bool options_read(Options *options, int argc, char **argv, bool allow_interactive)
{
    *options = (Options){0};
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--no-pause") == 0) {
            options->no_pause = true;
        } else if (allow_interactive && strcmp(argv[i], "--interactive") == 0) {
            options->interactive = true;
        } else if (!options->path && strncmp(argv[i], "--", 2) != 0) {
            options->path = argv[i];
        } else {
            fprintf(stderr, "Неожиданный аргумент: %s\n", argv[i]);
            return false;
        }
    }
    return true;
}

int finish(const Options *options, bool ok)
{
    fflush(stdout);
#ifdef _WIN32
    if (!options->no_pause) {
        int ch;
        fputs("Нажмите Enter для выхода...", stdout);
        fflush(stdout);
        do {
            ch = getchar();
        } while (ch != '\n' && ch != EOF);
        putchar('\n');
    }
#else
    (void)options;
#endif
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

bool parse_int32(const char *token, int32_t *value)
{
    char *end;
    errno = 0;
    intmax_t number = strtoimax(token, &end, 10);
    if (end == token || *end != '\0' || errno == ERANGE ||
        number < INT32_MIN || number > INT32_MAX) {
        return false;
    }
    *value = (int32_t)number;
    return true;
}

bool input_open(Input *input, const char *path, bool interactive,
                const int32_t *demo, size_t count)
{
    *input = (Input){.demo = demo, .count = count};
    if (path) {
        input->stream = fopen(path, "rb");
        if (!input->stream) {
            fprintf(stderr, "Не удалось открыть файл чисел: %s\n", path);
            return false;
        }
        input->close_stream = true;
        printf("Ввод из файла: %s\n", path);
    } else if (interactive) {
        input->stream = stdin;
        puts("Ввод с клавиатуры. Подтверждайте число клавишей Enter.");
    } else {
        puts("Источник ввода — контрольный набор.");
    }
    return true;
}

void input_close(Input *input)
{
    if (input->close_stream) {
        fclose(input->stream);
    }
}

bool input_read(Input *input, int32_t *value)
{
    fputs("<- ", stdout);
    fflush(stdout);
    if (!input->stream) {
        if (input->next < input->count) {
            *value = input->demo[input->next++];
            printf("%" PRId32 "\n", *value);
            return true;
        }
    } else {
        /* В интерактивном режиме отдельная строка оставляет паузу
           Windows ждать следующего Enter даже после последнего числа. */
        char token[64];
        if (input->stream == stdin) {
            if (fgets(token, sizeof token, stdin)) {
                if (!strchr(token, '\n') && !feof(stdin)) {
                    int ch;
                    do {
                        ch = getchar();
                    } while (ch != '\n' && ch != EOF);
                } else {
                    size_t end = strlen(token);
                    while (end && isspace((unsigned char)token[end - 1])) {
                        token[--end] = '\0';
                    }
                    if (parse_int32(token, value)) {
                        return true;
                    }
                }
            }
        } else {
            int ch;
            do {
                ch = fgetc(input->stream);
            } while (ch != EOF && isspace((unsigned char)ch));
            size_t length = 0;
            while (ch != EOF && !isspace((unsigned char)ch)) {
                if (length + 1 == sizeof token || ch == 0) {
                    break;
                }
                token[length++] = (char)ch;
                ch = fgetc(input->stream);
            }
            token[length] = '\0';
            if ((ch == EOF || isspace((unsigned char)ch)) && parse_int32(token, value)) {
                printf("%" PRId32 "\n", *value);
                return true;
            }
        }
    }
    fputs("\nОшибка ввода: ожидалось целое число в диапазоне int32.\n", stderr);
    return false;
}

bool fit_result(int64_t value, int32_t *result)
{
    if (value < INT32_MIN || value > INT32_MAX) {
        fputs("Арифметическое переполнение int32.\n", stderr);
        return false;
    }
    *result = (int32_t)value;
    return true;
}

const char *demo_binary_path(const char *executable)
{
    static char path[4096];
    FILE *probe = fopen("examples/sum.asm", "rb");
    if (probe) {
        fclose(probe);
        return "examples/program.bin";
    }

    /* Если запуск сделан из другого каталога, используем путь
       от bin/windows или bin/linux к каталогу examples. */
    const char *slash = strrchr(executable, '/');
#ifdef _WIN32
    const char *backslash = strrchr(executable, '\\');
    if (backslash && (!slash || backslash > slash)) {
        slash = backslash;
    }
#endif
    if (slash && (size_t)(slash - executable) + sizeof "/../../examples/program.bin" <= sizeof path) {
        size_t prefix = (size_t)(slash - executable);
        memcpy(path, executable, prefix);
        strcpy(path + prefix, "/../../examples/program.bin");
        return path;
    }
    return "../../examples/program.bin";
}

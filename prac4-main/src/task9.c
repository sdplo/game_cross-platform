#include "common/stack.h"

int main(int argc, char **argv)
{
    Options options;
    console_setup();
    puts("Задание 9. Байт-код стековой ВМ");
    bool ok = options_read(&options, argc, argv, true);
    const char *path = options.path;
    if (ok && !path) {
        path = demo_binary_path(argv[0]);
        printf("Кодирование и запись %zu команд в %s\n", stack_sum_count, path);
        ok = bytecode_save(path, stack_sum, stack_sum_count);
    }

    StackInstruction code[STACK_CODE_LIMIT];
    size_t count = 0;
    if (ok) {
        printf("Загрузка и проверка: %s\n", path);
        ok = bytecode_load(path, code, &count);
    }
    if (ok) {
        stack_disassemble(code, count);
        Input input;
        ok = input_open(&input, NULL, options.interactive, demo_sum,
                        sizeof demo_sum / sizeof demo_sum[0]) &&
             stack_run(code, count, &input);
        input_close(&input);
    }
    return finish(&options, ok);
}

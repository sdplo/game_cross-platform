#include "common/register.h"

int main(int argc, char **argv)
{
    Options options;
    console_setup();
    puts("Задание 8. Регистровая ВМ суммирует числа до нуля");

    static const RegInstruction code[] = {
        {R_IMM, 0, 0}, /* 0. r0 хранит сумму. */
        {R_GET, 1, 0}, /* 1. r1 хранит последнее число. */
        {R_JZ, 1, 5},  /* 2. При r1 = 0 переходим к выводу. */
        {R_ADD, 0, 1}, /* 3. Прибавляем число к сумме. */
        {R_JMP, 0, 1}, /* 4. Возвращаемся к чтению. */
        {R_OUT, 0, 0}, /* 5. Печатаем сумму. */
        {R_HALT, 0, 0}
    };
    Input input = {0};
    bool ok = options_read(&options, argc, argv, true) &&
              input_open(&input, options.path, options.interactive, demo_sum, sizeof demo_sum / sizeof demo_sum[0]) &&
              register_run(code, sizeof code / sizeof code[0], &input);
    input_close(&input);
    return finish(&options, ok);
}

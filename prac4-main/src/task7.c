#include "common/register.h"

int main(int argc, char **argv)
{
    Options options;
    console_setup();
    puts("Задание 7. Регистровая ВМ вычисляет дискриминант");
    puts("D = b^2 - 4ac. Порядок ввода: a, b, c.");

    static const RegInstruction code[] = {
        {R_GET, 0, 0}, {R_GET, 1, 0}, {R_GET, 2, 0}, /* r0 = a, r1 = b, r2 = c */
        {R_MOVE, 3, 1}, {R_MUL, 3, 1},               /* r3 = b² */
        {R_IMM, 4, 4}, {R_MUL, 4, 0}, {R_MUL, 4, 2}, /* r4 = 4ac */
        {R_SUB, 3, 4}, {R_OUT, 3, 0}, {R_HALT, 0, 0}
    };
    Input input = {0};
    bool ok = options_read(&options, argc, argv, true) &&
              input_open(&input, options.path, options.interactive, demo_coefficients, sizeof demo_coefficients / sizeof demo_coefficients[0]) &&
              register_run(code, sizeof code / sizeof code[0], &input);
    input_close(&input);
    return finish(&options, ok);
}

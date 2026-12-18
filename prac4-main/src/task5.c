#include "common/stack.h"

int main(int argc, char **argv)
{
    Options options;
    console_setup();
    puts("Задание 5. Стековая ВМ вычисляет дискриминант");
    puts("D = b^2 - 4ac. Порядок ввода: a, b, c.");

    static const StackInstruction code[] = {
        {S_GET, 0}, {S_PUSH, 4}, {S_MUL, 0}, /* [4a] */
        {S_GET, 0}, {S_DUP, 0},  {S_MUL, 0}, /* [4a, b²] */
        {S_SWAP, 0}, {S_GET, 0}, {S_MUL, 0}, /* [b², 4ac] */
        {S_SUB, 0}, {S_OUT, 0},  {S_HALT, 0}
    };
    Input input = {0};
    bool ok = options_read(&options, argc, argv, true) &&
              input_open(&input, options.path, options.interactive, demo_coefficients, sizeof demo_coefficients / sizeof demo_coefficients[0]) &&
              stack_run(code, sizeof code / sizeof code[0], &input);
    input_close(&input);
    return finish(&options, ok);
}

#include "common/stack.h"

int main(int argc, char **argv)
{
    Options options;
    console_setup();
    puts("Задание 6. Стековая ВМ суммирует числа до нуля");

    Input input = {0};
    bool ok = options_read(&options, argc, argv, true) &&
              input_open(&input, options.path, options.interactive, demo_sum, sizeof demo_sum / sizeof demo_sum[0]) &&
              stack_run(stack_sum, stack_sum_count, &input);
    input_close(&input);
    return finish(&options, ok);
}

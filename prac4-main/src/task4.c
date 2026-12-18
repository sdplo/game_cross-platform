#include "common/assembler.h"

int main(int argc, char **argv)
{
    Options options;
    console_setup();
    puts("Задание 4. Одноадресная виртуальная машина");
    AsmProgram program;
    bool ok = options_read(&options, argc, argv, true) &&
              asm_read(&program, options.path) && asm_resolve(&program);
    if (ok) {
        int32_t memory[MEMORY_SIZE];
        asm_encode(&program, memory);
        asm_print_code(&program, memory);
        Input input;
        ok = input_open(&input, NULL, options.interactive, demo_sum,
                        sizeof demo_sum / sizeof demo_sum[0]);
        if (ok) {
            ok = asm_execute(memory, program.count, &input);
        }
        input_close(&input);
    }
    return finish(&options, ok);
}

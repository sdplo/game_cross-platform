#include "common/assembler.h"

int main(int argc, char **argv)
{
    Options options;
    console_setup();
    puts("Задание 3. Кодирование команд");
    AsmProgram program;
    bool ok = options_read(&options, argc, argv, false) &&
              asm_read(&program, options.path) && asm_resolve(&program);
    if (ok) {
        int32_t memory[MEMORY_SIZE];
        asm_encode(&program, memory);
        asm_print_code(&program, memory);
    }
    return finish(&options, ok);
}

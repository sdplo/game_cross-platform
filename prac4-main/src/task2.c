#include "common/assembler.h"

int main(int argc, char **argv)
{
    Options options;
    console_setup();
    puts("Задание 2. Второй проход ассемблера");
    AsmProgram program;
    bool ok = options_read(&options, argc, argv, false) &&
              asm_read(&program, options.path) && asm_resolve(&program);
    if (ok) {
        asm_print(&program, true);
    }
    return finish(&options, ok);
}

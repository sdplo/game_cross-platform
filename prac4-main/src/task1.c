#include "common/assembler.h"

int main(int argc, char **argv)
{
    Options options;
    console_setup();
    puts("Задание 1. Первый проход ассемблера");
    AsmProgram program;
    bool ok = options_read(&options, argc, argv, false) &&
              asm_read(&program, options.path);
    if (ok) {
        asm_print(&program, false);
    }
    return finish(&options, ok);
}

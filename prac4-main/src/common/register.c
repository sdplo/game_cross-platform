#include "register.h"
#include <inttypes.h>

bool register_run(const RegInstruction *code, size_t count, Input *input)
{
    int32_t regs[16] = {0};
    size_t pc = 0;

    /* Программы заданий 7 и 8 заданы статическими массивами.
       Для двухместных команд reg задаёт приёмник и левый операнд,
       argument задаёт регистр-источник или непосредственное число. */
    while (pc < count) {
        RegInstruction instruction = code[pc++];
        int32_t *target = &regs[instruction.reg];
        int32_t arg = instruction.argument;
        switch (instruction.op) {
        case R_MOVE:
            *target = regs[arg];
            break;
        case R_IMM:
            *target = arg;
            break;
        case R_ADD:
            if (!fit_result((int64_t)*target + regs[arg], target)) return false;
            break;
        case R_SUB:
            if (!fit_result((int64_t)*target - regs[arg], target)) return false;
            break;
        case R_MUL:
            if (!fit_result((int64_t)*target * regs[arg], target)) return false;
            break;
        case R_OUT:
            printf("-> %" PRId32 "\n", *target);
            break;
        case R_GET:
            if (!input_read(input, target)) return false;
            break;
        case R_JZ:
            if (*target == 0) pc = (size_t)arg;
            break;
        case R_JMP:
            pc = (size_t)arg;
            break;
        case R_HALT:
            return true;
        }
    }
    fputs("Счётчик команд вышел за пределы программы без halt.\n", stderr);
    return false;
}

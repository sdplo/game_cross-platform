#include "stack.h"
#include <inttypes.h>

static const char *const names[] = {
    "halt", "push", "pop", "add", "sub", "mul", "out", "get", "dup", "jz", "jmp", "swap"
};

const StackInstruction stack_sum[] = {
    {S_PUSH, 0},       /* 0. На дне стека лежит накопленная сумма. */
    {S_GET, 0},        /* 1. Читаем следующее число. */
    {S_DUP, 0},        /* 2. Оставляем копию для сложения. */
    {S_JZ, 6},         /* 3. Снимаем копию. При нуле переходим к выходу. */
    {S_ADD, 0},        /* 4. Снимаем сумму и число, кладём новую сумму. */
    {S_JMP, 1},        /* 5. Повторяем цикл. */
    {S_POP, 0},        /* 6. Убираем оставшийся ноль. */
    {S_OUT, 0},        /* 7. Печатаем накопленную сумму. */
    {S_HALT, 0}        /* 8. Останавливаем ВМ. */
};
const size_t stack_sum_count = sizeof stack_sum / sizeof stack_sum[0];

static bool has_operand(StackOp op)
{
    return op == S_PUSH || op == S_JZ || op == S_JMP;
}

static bool check_code(const StackInstruction *code, size_t count)
{
    if (count == 0 || count > STACK_CODE_LIMIT) {
        fputs("Недопустимый размер стековой программы.\n", stderr);
        return false;
    }
    for (size_t i = 0; i < count; ++i) {
        StackInstruction instruction = code[i];
        if ((unsigned)instruction.op >= S_OP_COUNT ||
            ((instruction.op == S_JZ || instruction.op == S_JMP) &&
             (instruction.operand < 0 || (size_t)instruction.operand >= count))) {
            fprintf(stderr, "Недопустимая команда по адресу %zu.\n", i);
            return false;
        }
    }
    return true;
}

static unsigned needed(StackOp op)
{
    switch (op) {
    case S_ADD: case S_SUB: case S_MUL: case S_SWAP:
        return 2;
    case S_POP: case S_OUT: case S_DUP: case S_JZ:
        return 1;
    default:
        return 0;
    }
}

bool stack_run(const StackInstruction *code, size_t count, Input *input)
{
    if (!check_code(code, count)) {
        return false;
    }

    int32_t stack[STACK_LIMIT];
    size_t pc = 0, depth = 0;
    for (unsigned steps = 0; steps < 1000000 && pc < count; ++steps) {
        StackInstruction instruction = code[pc++];
        StackOp op = instruction.op;
        if (depth < needed(op) ||
            (depth == STACK_LIMIT && (op == S_PUSH || op == S_GET || op == S_DUP))) {
            fprintf(stderr, "Недопустимая глубина стека по адресу %zu.\n", pc - 1);
            return false;
        }
        switch (op) {
        case S_HALT:
            return true;
        case S_PUSH:
            stack[depth++] = instruction.operand;
            break;
        case S_POP:
            --depth;
            break;
        case S_ADD: case S_SUB: case S_MUL: {
            /* Вершина — правый операнд. Следующий элемент — левый. */
            int32_t right = stack[--depth];
            int64_t left = stack[depth - 1];
            int64_t result = op == S_ADD ? left + right :
                             op == S_SUB ? left - right : left * right;
            if (!fit_result(result, &stack[depth - 1])) return false;
            break;
        }
        case S_OUT:
            printf("-> %" PRId32 "\n", stack[--depth]);
            break;
        case S_GET:
            if (!input_read(input, &stack[depth])) return false;
            ++depth;
            break;
        case S_DUP:
            stack[depth] = stack[depth - 1];
            ++depth;
            break;
        case S_JZ:
            if (stack[--depth] == 0) pc = (size_t)instruction.operand;
            break;
        case S_JMP:
            pc = (size_t)instruction.operand;
            break;
        case S_SWAP: {
            int32_t top = stack[depth - 1];
            stack[depth - 1] = stack[depth - 2];
            stack[depth - 2] = top;
            break;
        }
        case S_OP_COUNT:
            return false;
        }
    }
    fputs("ВМ не встретила halt до конца программы или предела в 1 000 000 команд.\n", stderr);
    return false;
}

void stack_disassemble(const StackInstruction *code, size_t count)
{
    puts("Дизассемблирование (адреса в номерах команд):");
    for (size_t i = 0; i < count; ++i) {
        StackInstruction instruction = code[i];
        printf("%zu: %s", i, names[instruction.op]);
        if (has_operand(instruction.op)) {
            printf(" %" PRId32, instruction.operand);
        }
        putchar('\n');
    }
}

/* Заголовок P4VM и версия 1. За опкодом push, jz или jmp
   идут четыре байта int32 от младшего к старшему. У остальных
   команд операндов нет, поэтому команда занимает один байт. */
static const unsigned char header[] = {'P', '4', 'V', 'M', 1};

bool bytecode_save(const char *path, const StackInstruction *code, size_t count)
{
    if (!check_code(code, count)) {
        return false;
    }
    FILE *file = fopen(path, "wb");
    if (!file) {
        fprintf(stderr, "Не удалось создать файл: %s\n", path);
        return false;
    }
    bool ok = fwrite(header, 1, sizeof header, file) == sizeof header;
    for (size_t i = 0; ok && i < count; ++i) {
        StackInstruction instruction = code[i];
        ok = fputc(instruction.op, file) != EOF;
        if (ok && has_operand(instruction.op)) {
            uint32_t bits = (uint32_t)instruction.operand;
            unsigned char bytes[4];
            for (unsigned j = 0; j < 4; ++j) {
                bytes[j] = (unsigned char)(bits >> (j * 8));
            }
            ok = fwrite(bytes, 1, sizeof bytes, file) == sizeof bytes;
        }
    }
    if (fclose(file) != 0) {
        ok = false;
    }
    if (!ok) {
        fprintf(stderr, "Ошибка записи байт-кода: %s\n", path);
    }
    return ok;
}

bool bytecode_load(const char *path, StackInstruction *code, size_t *count)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "Не удалось открыть байт-код: %s\n", path);
        return false;
    }

    bool ok = true;
    *count = 0;
    for (size_t i = 0; i < sizeof header; ++i) {
        if (fgetc(file) != header[i]) {
            ok = false;
            break;
        }
    }

    int byte;
    while (ok && (byte = fgetc(file)) != EOF) {
        if (*count == STACK_CODE_LIMIT || byte >= S_OP_COUNT) {
            ok = false;
            break;
        }
        StackInstruction instruction = {.op = (StackOp)byte};
        if (has_operand(instruction.op)) {
            uint32_t bits = 0;
            for (unsigned j = 0; j < 4; ++j) {
                byte = fgetc(file);
                if (byte == EOF) {
                    ok = false;
                    break;
                }
                bits |= (uint32_t)byte << (j * 8);
            }
            /* Преобразуем знаковый операнд без платформозависимого
               приведения большого uint32 к int32. */
            int64_t number = bits;
            if (bits > INT32_MAX) number -= INT64_C(4294967296);
            instruction.operand = (int32_t)number;
        }
        if (ok) {
            code[(*count)++] = instruction;
        }
    }
    ok = ok && !ferror(file);
    fclose(file);
    if (!ok) {
        fprintf(stderr, "Повреждённый или неподдерживаемый байт-код: %s\n", path);
        return false;
    }
    return check_code(code, *count);
}

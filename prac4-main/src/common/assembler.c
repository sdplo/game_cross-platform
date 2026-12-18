#include "assembler.h"
#include <ctype.h>
#include <inttypes.h>
#include <string.h>

static const char *const names[] = {
    "const", "get", "put", "ld", "st", "add", "sub", "jpos", "jz", "j", "halt"
};

/* Встроенная копия примера нужна для запуска из произвольного каталога. */
static const char example[] =
    "ld zero\nst sum\nloop: get\njz done\nadd sum\nst sum\nj loop\n"
    "done: ld sum\nput\nhalt\nzero: const\nsum: const\n";

static int find_opcode(const char *word)
{
    for (int i = A_CONST; i <= A_HALT; ++i) {
        if (strcmp(names[i], word) == 0) {
            return i;
        }
    }
    return -1;
}

static bool valid_name(const char *word)
{
    if (!(isalpha((unsigned char)*word) || *word == '_') || strlen(word) >= NAME_SIZE) {
        return false;
    }
    for (++word; *word; ++word) {
        if (!(isalnum((unsigned char)*word) || *word == '_')) {
            return false;
        }
    }
    return true;
}

static const Symbol *find_symbol(const AsmProgram *program, const char *name)
{
    for (size_t i = 0; i < program->symbol_count; ++i) {
        if (strcmp(program->symbols[i].name, name) == 0) {
            return &program->symbols[i];
        }
    }
    return NULL;
}

static bool line_error(size_t line, const char *message, const char *word)
{
    fprintf(stderr, "Строка %zu: %s%s\n", line, message, word);
    return false;
}

static bool parse_line(AsmProgram *program, char *line, size_t number)
{
    char *comment = strchr(line, '#');
    if (comment) {
        *comment = '\0';
    }

    char *word = strtok(line, " \t\r\n");
    if (!word) {
        return true;
    }
    char *colon = strchr(word, ':');
    char *operation = word;
    if (colon || find_opcode(word) < 0) {
        if (colon) {
            *colon = '\0';
            operation = colon[1] ? colon + 1 : strtok(NULL, " \t\r\n");
        } else {
            operation = strtok(NULL, " \t\r\n");
            if (!operation || find_opcode(operation) < 0) {
                return line_error(number, "неизвестная команда: ", word);
            }
        }
        if (!valid_name(word) || find_symbol(program, word) ||
            program->symbol_count == MEMORY_SIZE || program->count == MEMORY_SIZE) {
            return line_error(number, "недопустимая или повторная метка: ", word);
        }
        Symbol *symbol = &program->symbols[program->symbol_count++];
        strcpy(symbol->name, word);
        symbol->address = program->count;
        if (!operation) {
            return true;
        }
    }

    int opcode = find_opcode(operation);
    if (opcode < 0) {
        return line_error(number, "неизвестная команда: ", operation);
    }
    if (program->count == MEMORY_SIZE) {
        return line_error(number, "превышен размер памяти", "");
    }

    AsmInstruction instruction = {.op = (AsmOp)opcode, .line = number};
    char *operand = strtok(NULL, " \t\r\n");
    if (operand && !parse_int32(operand, &instruction.operand)) {
        if (!valid_name(operand)) {
            return line_error(number, "недопустимый операнд: ", operand);
        }
        strcpy(instruction.label, operand);
    }
    char *extra = strtok(NULL, " \t\r\n");
    if (extra) {
        return line_error(number, "лишний операнд: ", extra);
    }
    program->instructions[program->count++] = instruction;
    return true;
}

bool asm_read(AsmProgram *program, const char *path)
{
    *program = (AsmProgram){0};
    FILE *file = fopen(path ? path : "examples/sum.asm", "rb");
    if (!file && path) {
        fprintf(stderr, "Не удалось открыть ассемблерный файл: %s\n", path);
        return false;
    }

    printf("Программа: %s\n", file ? (path ? path : "examples/sum.asm") : "встроенный пример суммы");
    const char *cursor = example;
    size_t line = 0;
    bool ok = true;

    /* Собираем строки одинаково для LF и CRLF. Длинные строки
       и нулевой байт отклоняем, чтобы случайно не разобрать обрывок. */
    while (ok) {
        char buffer[1024];
        size_t length = 0;
        int ch;
        while ((ch = file ? fgetc(file) : (*cursor ? (unsigned char)*cursor++ : EOF))
               != EOF && ch != '\n') {
            if (length + 1 == sizeof buffer || ch == 0) {
                ok = line_error(line + 1, "слишком длинная строка или нулевой байт", "");
                break;
            }
            buffer[length++] = (char)ch;
        }
        if (!ok || (ch == EOF && length == 0)) {
            break;
        }
        buffer[length] = '\0';
        ok = parse_line(program, buffer, ++line);
        if (ch == EOF) {
            break;
        }
    }
    if (file) {
        if (ferror(file)) {
            fputs("Ошибка чтения ассемблерного файла.\n", stderr);
            ok = false;
        }
        fclose(file);
    }
    if (ok && program->count == 0) {
        fputs("В программе нет команд или данных.\n", stderr);
        return false;
    }
    return ok;
}

bool asm_resolve(AsmProgram *program)
{
    for (size_t i = 0; i < program->count; ++i) {
        AsmInstruction *instruction = &program->instructions[i];
        if (instruction->label[0]) {
            const Symbol *symbol = find_symbol(program, instruction->label);
            if (!symbol) {
                return line_error(instruction->line, "метка не определена: ", instruction->label);
            }
            instruction->operand = (int32_t)symbol->address;
        }
        if (instruction->op != A_CONST &&
            (instruction->operand < 0 || instruction->operand >= MEMORY_SIZE)) {
            return line_error(instruction->line, "операнд команды должен быть от 0 до 999", "");
        }
    }
    return true;
}

void asm_print(const AsmProgram *program, bool resolved)
{
    if (!resolved) {
        fputs("Таблица символов: {", stdout);
        for (size_t i = 0; i < program->symbol_count; ++i) {
            printf("%s'%s': %zu", i ? ", " : "", program->symbols[i].name,
                   program->symbols[i].address);
        }
        puts("}\nСимволическое представление:");
    } else {
        puts("Представление после подстановки адресов:");
    }
    for (size_t i = 0; i < program->count; ++i) {
        const AsmInstruction *instruction = &program->instructions[i];
        printf("%zu: ('%s', ", i, names[instruction->op]);
        if (!resolved && instruction->label[0]) {
            printf("'%s')\n", instruction->label);
        } else {
            printf("%" PRId32 ")\n", instruction->operand);
        }
    }
}

void asm_encode(const AsmProgram *program, int32_t memory[MEMORY_SIZE])
{
    /* Код команды хранится в старших десятичных разрядах,
       адрес — в трёх младших. const с кодом 0 хранит само число. */
    memset(memory, 0, MEMORY_SIZE * sizeof *memory);
    for (size_t i = 0; i < program->count; ++i) {
        const AsmInstruction *instruction = &program->instructions[i];
        memory[i] = (int32_t)instruction->op * MEMORY_SIZE + instruction->operand;
    }
}

void asm_print_code(const AsmProgram *program, const int32_t memory[MEMORY_SIZE])
{
    fputs("Машинный код: [", stdout);
    for (size_t i = 0; i < program->count; ++i) {
        printf("%s%" PRId32, i ? ", " : "", memory[i]);
    }
    puts("]");
}

bool asm_execute(int32_t memory[MEMORY_SIZE], size_t size, Input *input)
{
    size_t pc = 0;
    int32_t accumulator = 0;
    while (pc < size) {
        size_t address = pc++;
        int32_t word = memory[address];
        int32_t operand = word % MEMORY_SIZE;
        if (word < 0) {
            fprintf(stderr, "По адресу %zu нет команды (слово %" PRId32 ").\n", address, word);
            return false;
        }
        switch (word / MEMORY_SIZE) {
        case A_GET:
            if (!input_read(input, &accumulator)) return false;
            break;
        case A_PUT:
            printf("-> %" PRId32 "\n", accumulator);
            break;
        case A_LD:
            accumulator = memory[operand];
            break;
        case A_ST:
            memory[operand] = accumulator;
            break;
        case A_ADD:
            if (!fit_result((int64_t)accumulator + memory[operand], &accumulator)) return false;
            break;
        case A_SUB:
            if (!fit_result((int64_t)accumulator - memory[operand], &accumulator)) return false;
            break;
        case A_JPOS:
            if (accumulator > 0) pc = (size_t)operand;
            break;
        case A_JZ:
            if (accumulator == 0) pc = (size_t)operand;
            break;
        case A_J:
            pc = (size_t)operand;
            break;
        case A_HALT:
            return true;
        default:
            fprintf(stderr, "По адресу %zu нет команды (слово %" PRId32 ").\n", address, word);
            return false;
        }
    }
    fprintf(stderr, "Счётчик команд вышел за пределы программы: %zu.\n", pc);
    return false;
}

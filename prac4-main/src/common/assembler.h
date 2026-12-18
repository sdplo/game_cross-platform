#ifndef PRACT4_ASSEMBLER_H
#define PRACT4_ASSEMBLER_H

#include "io.h"

enum { MEMORY_SIZE = 1000, NAME_SIZE = 64 };

typedef enum {
    A_CONST, A_GET, A_PUT, A_LD, A_ST, A_ADD, A_SUB, A_JPOS, A_JZ, A_J, A_HALT
} AsmOp;

typedef struct {
    char name[NAME_SIZE];
    size_t address;
} Symbol;

typedef struct {
    AsmOp op;
    int32_t operand;
    char label[NAME_SIZE];
    size_t line;
} AsmInstruction;

typedef struct {
    Symbol symbols[MEMORY_SIZE];
    AsmInstruction instructions[MEMORY_SIZE];
    size_t symbol_count;
    size_t count;
} AsmProgram;

bool asm_read(AsmProgram *program, const char *path);
bool asm_resolve(AsmProgram *program);
void asm_print(const AsmProgram *program, bool resolved);
void asm_encode(const AsmProgram *program, int32_t memory[MEMORY_SIZE]);
void asm_print_code(const AsmProgram *program, const int32_t memory[MEMORY_SIZE]);
bool asm_execute(int32_t memory[MEMORY_SIZE], size_t size, Input *input);

#endif

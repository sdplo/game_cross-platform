#ifndef PRACT4_STACK_H
#define PRACT4_STACK_H

#include "io.h"

enum { STACK_LIMIT = 256, STACK_CODE_LIMIT = 256 };

typedef enum {
    S_HALT, S_PUSH, S_POP, S_ADD, S_SUB, S_MUL, S_OUT,
    S_GET, S_DUP, S_JZ, S_JMP, S_SWAP, S_OP_COUNT
} StackOp;

typedef struct {
    StackOp op;
    int32_t operand;
} StackInstruction;

extern const StackInstruction stack_sum[];
extern const size_t stack_sum_count;

bool stack_run(const StackInstruction *code, size_t count, Input *input);
void stack_disassemble(const StackInstruction *code, size_t count);
bool bytecode_save(const char *path, const StackInstruction *code, size_t count);
bool bytecode_load(const char *path, StackInstruction *code, size_t *count);

#endif

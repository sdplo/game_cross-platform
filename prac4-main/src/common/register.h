#ifndef PRACT4_REGISTER_H
#define PRACT4_REGISTER_H

#include "io.h"

typedef enum {
    R_MOVE, R_IMM, R_ADD, R_SUB, R_MUL, R_OUT, R_GET, R_JZ, R_JMP, R_HALT
} RegOp;

typedef struct {
    RegOp op;
    unsigned reg;
    int32_t argument;
} RegInstruction;

bool register_run(const RegInstruction *code, size_t count, Input *input);

#endif

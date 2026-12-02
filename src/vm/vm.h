#ifndef RETRO_VM_H
#define RETRO_VM_H

#include <stddef.h>
#include <stdint.h>
#include "platform/hal.h"

enum {
    VM_HEADER_BYTES = 16,
    VM_IMAGE_MAX = 16 * 1024,
    VM_CODE_MAX = 12 * 1024,
    VM_RAM_MAX = 8 * 1024,
    VM_VALUE_STACK_MAX = 128,
    VM_RETURN_STACK_MAX = 64
};

typedef enum {
    VM_OK = 0,
    VM_ERR_IMAGE,
    VM_ERR_IO,
    VM_ERR_OPCODE,
    VM_ERR_TARGET,
    VM_ERR_STATE,
    VM_ERR_STACK,
    VM_ERR_MEMORY,
    VM_ERR_DIV_ZERO,
    VM_ERR_SYSCALL,
    VM_ERR_BUDGET
} VmStatus;

typedef struct {
    uint8_t bytes[VM_IMAGE_MAX];
} VmFileStorage;

/* Allocate these objects in static storage on DOS. */
typedef struct {
    const uint8_t *code;
    const uint8_t *rodata;
    uint16_t code_len, ro_len, ram_len;
    uint16_t init_pc, tick_pc, pc;
    uint16_t value_count, return_count;
    bool loaded, started, faulted;
    uint16_t values[VM_VALUE_STACK_MAX];
    uint16_t returns[VM_RETURN_STACK_MAX];
    uint8_t instruction_starts[(VM_CODE_MAX + 7) / 8];
    uint8_t ram[VM_RAM_MAX];
} Vm;

/* A load replaces the previous program, even on failure. The selected image
 * or file storage must remain alive and unchanged while the VM uses it.
 */
VmStatus vm_load_bytes(Vm *vm, const uint8_t *image, size_t size);
VmStatus vm_load_file(Vm *vm, VmFileStorage *storage, const char *path);

/* Run init once after loading, then run one tick per call. The budget counts
 * all instructions, including END_TICK. Reload after an execution fault.
 * Only HAL callbacks used by the program need to be supplied.
 */
VmStatus vm_run_init(Vm *vm, const Hal *hal, uint32_t budget);
VmStatus vm_run_tick(Vm *vm, const Hal *hal, uint32_t budget);

#endif

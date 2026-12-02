#include "vm.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

_Static_assert(CHAR_BIT == 8, "Bytecode requires eight-bit bytes");
_Static_assert(UINT16_MAX == 0xFFFFu, "VM words must have 16 bits");
_Static_assert(UINT32_MAX == 0xFFFFFFFFUL, "VM arithmetic requires 32 bits");

typedef enum {
#define VM_OP(name, id, kind) OP_##name = id,
#include "opcodes.def"
#undef VM_OP
} Opcode;

typedef enum {
#define VM_SYSCALL(name, id) SYS_##name = id,
#include "syscalls.def"
#undef VM_SYSCALL
} Service;

typedef enum {
    ARG_INVALID = 0, ARG_NONE, ARG_WORD, ARG_TARGET, ARG_SERVICE
} Operand;

static Operand operand_kind(uint8_t opcode)
{
    switch (opcode) {
#define VM_OP(name, id, kind) case OP_##name: return ARG_##kind;
#include "opcodes.def"
#undef VM_OP
    default: return ARG_INVALID;
    }
}

static uint16_t operand_width(Operand kind)
{
    switch (kind) {
    case ARG_WORD:
    case ARG_TARGET: return 2;
    case ARG_SERVICE: return 1;
    default: return 0;
    }
}

static uint16_t read_le16(const uint8_t *bytes)
{
    return (uint16_t)((uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8));
}

static bool is_instruction(const Vm *vm, uint16_t pc)
{
    return pc < vm->code_len &&
           (vm->instruction_starts[pc / 8u] & (1u << (pc % 8u))) != 0;
}

static bool valid_service(uint16_t service)
{
    switch (service) {
#define VM_SYSCALL(name, id) case SYS_##name: return true;
#include "syscalls.def"
#undef VM_SYSCALL
    default: return false;
    }
}

static VmStatus validate_code(Vm *vm)
{
    for (uint16_t pc = 0; pc < vm->code_len;) {
        Operand kind = operand_kind(vm->code[pc]);
        uint16_t width = operand_width(kind);
        if (kind == ARG_INVALID) {
            return VM_ERR_OPCODE;
        }
        if (width >= vm->code_len - pc) {
            return VM_ERR_IMAGE;
        }
        vm->instruction_starts[pc / 8u] |= (uint8_t)(1u << (pc % 8u));
        if (kind == ARG_SERVICE && !valid_service(vm->code[pc + 1u])) {
            return VM_ERR_SYSCALL;
        }
        pc = (uint16_t)(pc + 1u + width);
    }

    if (!is_instruction(vm, vm->init_pc) || !is_instruction(vm, vm->tick_pc)) {
        return VM_ERR_TARGET;
    }
    for (uint16_t pc = 0; pc < vm->code_len;) {
        Operand kind = operand_kind(vm->code[pc]);
        if (kind == ARG_TARGET && !is_instruction(vm, read_le16(vm->code + pc + 1u))) {
            return VM_ERR_TARGET;
        }
        pc = (uint16_t)(pc + 1u + operand_width(kind));
    }
    return VM_OK;
}

VmStatus vm_load_bytes(Vm *vm, const uint8_t *image, size_t size)
{
    memset(vm, 0, sizeof *vm);
    if (!image || size < VM_HEADER_BYTES || size > VM_IMAGE_MAX ||
        memcmp(image, "RVM1", 4) != 0 || image[4] != 1 || image[5] != 0) {
        return VM_ERR_IMAGE;
    }

    vm->code_len = read_le16(image + 6);
    vm->ro_len = read_le16(image + 8);
    vm->ram_len = read_le16(image + 10);
    vm->init_pc = read_le16(image + 12);
    vm->tick_pc = read_le16(image + 14);
    uint32_t expected = (uint32_t)VM_HEADER_BYTES + vm->code_len + vm->ro_len;
    if (expected != size || vm->code_len == 0 ||
        vm->code_len > VM_CODE_MAX || vm->ram_len > VM_RAM_MAX) {
        return VM_ERR_IMAGE;
    }

    vm->code = image + VM_HEADER_BYTES;
    vm->rodata = vm->code + vm->code_len;
    VmStatus status = validate_code(vm);
    vm->loaded = status == VM_OK;
    return status;
}

VmStatus vm_load_file(Vm *vm, VmFileStorage *storage, const char *path)
{
    vm->loaded = false;
    FILE *file = fopen(path, "rb");
    if (!file) {
        return VM_ERR_IO;
    }

    size_t size = fread(storage->bytes, 1, sizeof storage->bytes, file);
    int trailing = fgetc(file);
    bool read_error = ferror(file) != 0;
    if (fclose(file) != 0 || read_error) {
        return VM_ERR_IO;
    }
    if (trailing != EOF) {
        return VM_ERR_IMAGE;
    }
    return vm_load_bytes(vm, storage->bytes, size);
}

static VmStatus push(Vm *vm, uint16_t value)
{
    if (vm->value_count == VM_VALUE_STACK_MAX) {
        return VM_ERR_STACK;
    }
    vm->values[vm->value_count++] = value;
    return VM_OK;
}

static int16_t signed_word(uint16_t word)
{
    if (word <= INT16_MAX) {
        return (int16_t)word;
    }
    return (int16_t)((int32_t)word - INT32_C(65536));
}

static VmStatus binary_op(Vm *vm, Opcode op)
{
    if (vm->value_count < 2) {
        return VM_ERR_STACK;
    }

    uint32_t left = vm->values[vm->value_count - 2u];
    uint32_t right = vm->values[vm->value_count - 1u];
    uint32_t result;
    switch (op) {
    case OP_ADD: result = left + right; break;
    case OP_SUB: result = left - right; break;
    case OP_MUL: result = left * right; break;
    case OP_DIV:
        if (right == 0) {
            return VM_ERR_DIV_ZERO;
        }
        result = left / right;
        break;
    case OP_MOD:
        if (right == 0) {
            return VM_ERR_DIV_ZERO;
        }
        result = left % right;
        break;
    case OP_EQ: result = left == right; break;
    case OP_LTU: result = left < right; break;
    case OP_LTS: result = signed_word((uint16_t)left) < signed_word((uint16_t)right); break;
    case OP_AND: result = left & right; break;
    case OP_OR:  result = left | right; break;
    case OP_XOR: result = left ^ right; break;
    default: return VM_ERR_OPCODE;
    }

    vm->value_count--;
    vm->values[vm->value_count - 1u] = (uint16_t)result;
    return VM_OK;
}

static bool memory_fits(uint16_t addr, uint16_t width, uint16_t len)
{
    return addr < len && width <= len - addr;
}

static VmStatus load_word(Vm *vm, const uint8_t *memory, uint16_t len, uint16_t width)
{
    if (vm->value_count == 0) {
        return VM_ERR_STACK;
    }
    uint16_t addr = vm->values[vm->value_count - 1u];
    if (!memory_fits(addr, width, len)) {
        return VM_ERR_MEMORY;
    }
    vm->values[vm->value_count - 1u] =
        width == 1 ? memory[addr] : read_le16(memory + addr);
    return VM_OK;
}

static VmStatus store_word(Vm *vm, uint16_t width)
{
    if (vm->value_count < 2) {
        return VM_ERR_STACK;
    }
    uint16_t addr = vm->values[vm->value_count - 2u];
    uint16_t value = vm->values[vm->value_count - 1u];
    if (!memory_fits(addr, width, vm->ram_len)) {
        return VM_ERR_MEMORY;
    }
    vm->ram[addr] = (uint8_t)value;
    if (width == 2) {
        vm->ram[addr + 1u] = (uint8_t)((uint32_t)value >> 8);
    }
    vm->value_count -= 2u;
    return VM_OK;
}

static bool valid_colors(uint16_t fg, uint16_t bg)
{
    return fg <= 15 && bg <= 7;
}

static VmStatus syscall(Vm *vm, const Hal *hal, uint16_t service)
{
    if (!hal) {
        return VM_ERR_SYSCALL;
    }
    switch (service) {
    case SYS_KEY:
        if (!hal->poll_key) {
            return VM_ERR_SYSCALL;
        }
        if (vm->value_count == VM_VALUE_STACK_MAX) {
            return VM_ERR_STACK;
        }
        return push(vm, hal->poll_key(hal->context));
    case SYS_TIME_MS:
        if (!hal->now_ms) {
            return VM_ERR_SYSCALL;
        }
        if (vm->value_count == VM_VALUE_STACK_MAX) {
            return VM_ERR_STACK;
        }
        return push(vm, (uint16_t)hal->now_ms(hal->context));
    case SYS_CLEAR: {
        if (vm->value_count < 2) {
            return VM_ERR_STACK;
        }
        const uint16_t *args = vm->values + vm->value_count - 2u;
        if (!hal->clear || !valid_colors(args[0], args[1])) {
            return VM_ERR_SYSCALL;
        }
        hal->clear(hal->context, (uint8_t)args[0], (uint8_t)args[1]);
        vm->value_count -= 2u;
        return VM_OK;
    }
    case SYS_PUT_CELL: {
        if (vm->value_count < 5) {
            return VM_ERR_STACK;
        }
        const uint16_t *args = vm->values + vm->value_count - 5u;
        if (!hal->put_cell || args[0] >= HAL_COLS || args[1] >= HAL_ROWS ||
            args[2] < 32 || args[2] > 126 || !valid_colors(args[3], args[4])) {
            return VM_ERR_SYSCALL;
        }
        hal->put_cell(hal->context, (uint8_t)args[0], (uint8_t)args[1],
                      (uint8_t)args[2], (uint8_t)args[3], (uint8_t)args[4]);
        vm->value_count -= 5u;
        return VM_OK;
    }
    default: return VM_ERR_SYSCALL;
    }
}

static VmStatus execute(Vm *vm, const Hal *hal, uint32_t budget)
{
    while (budget > 0) {
        budget--;
        if (!is_instruction(vm, vm->pc)) {
            return VM_ERR_TARGET;
        }
        Opcode op = (Opcode)vm->code[vm->pc++];
        uint16_t width = operand_width(operand_kind((uint8_t)op));
        uint16_t arg = 0;
        if (width == 2) {
            arg = read_le16(vm->code + vm->pc);
        } else if (width == 1) {
            arg = vm->code[vm->pc];
        }
        vm->pc = (uint16_t)(vm->pc + width);

        VmStatus status = VM_OK;
        switch (op) {
        case OP_END_TICK:
            return vm->value_count == 0 && vm->return_count == 0 ? VM_OK : VM_ERR_STACK;
        case OP_PUSH:
            status = push(vm, arg);
            break;
        case OP_DUP:
            if (vm->value_count == 0) {
                return VM_ERR_STACK;
            }
            status = push(vm, vm->values[vm->value_count - 1u]);
            break;
        case OP_DROP:
            if (vm->value_count == 0) {
                return VM_ERR_STACK;
            }
            vm->value_count--;
            break;
        case OP_SWAP: {
            if (vm->value_count < 2) {
                return VM_ERR_STACK;
            }
            uint16_t *pair = vm->values + vm->value_count - 2u;
            uint16_t first = pair[0];
            pair[0] = pair[1];
            pair[1] = first;
            break;
        }
        case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV: case OP_MOD:
        case OP_EQ: case OP_LTU: case OP_LTS: case OP_AND: case OP_OR: case OP_XOR:
            status = binary_op(vm, op);
            break;
        case OP_LD8: case OP_LD16:
            status = load_word(vm, vm->ram, vm->ram_len, op == OP_LD8 ? 1 : 2);
            break;
        case OP_LDC8: case OP_LDC16:
            status = load_word(vm, vm->rodata, vm->ro_len, op == OP_LDC8 ? 1 : 2);
            break;
        case OP_ST8: case OP_ST16:
            status = store_word(vm, op == OP_ST8 ? 1 : 2);
            break;
        case OP_JMP:
            vm->pc = arg;
            break;
        case OP_JZ:
            if (vm->value_count == 0) {
                return VM_ERR_STACK;
            }
            if (vm->values[--vm->value_count] == 0) {
                vm->pc = arg;
            }
            break;
        case OP_CALL:
            if (vm->return_count == VM_RETURN_STACK_MAX) {
                return VM_ERR_STACK;
            }
            vm->returns[vm->return_count++] = vm->pc;
            vm->pc = arg;
            break;
        case OP_RET:
            if (vm->return_count == 0) {
                return VM_ERR_STACK;
            }
            vm->pc = vm->returns[--vm->return_count];
            break;
        case OP_SYS:
            status = syscall(vm, hal, arg);
            break;
        default:
            return VM_ERR_OPCODE;
        }
        if (status != VM_OK) {
            return status;
        }
    }
    return VM_ERR_BUDGET;
}

static VmStatus run(Vm *vm, const Hal *hal, uint32_t budget, bool tick)
{
    if (!vm->loaded || vm->faulted || vm->started != tick) {
        return VM_ERR_STATE;
    }
    vm->pc = tick ? vm->tick_pc : vm->init_pc;
    VmStatus status = execute(vm, hal, budget);
    if (status == VM_OK) {
        vm->started = true;
    } else {
        vm->faulted = true;
    }
    return status;
}

VmStatus vm_run_init(Vm *vm, const Hal *hal, uint32_t budget)
{
    return run(vm, hal, budget, false);
}

VmStatus vm_run_tick(Vm *vm, const Hal *hal, uint32_t budget)
{
    return run(vm, hal, budget, true);
}

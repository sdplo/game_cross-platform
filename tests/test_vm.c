#include "vm/vm.h"
#include "game_bytecode.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
#define VM_OP(name, id, kind) name = id,
#include "vm/opcodes.def"
#undef VM_OP
};

enum {
#define VM_SYSCALL(name, id) name = id,
#include "vm/syscalls.def"
#undef VM_SYSCALL
};

#define LE16(value) (uint8_t)((value) & 255u), (uint8_t)((value) >> 8u)
#define WORD(value) PUSH, LE16(value)
#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            fprintf(stderr, "%s:%d: %s\n", __func__, __LINE__, #condition);       \
            exit(EXIT_FAILURE);                                                 \
        }                                                                       \
    } while (0)

static Vm vm;
static VmFileStorage file_storage;
static uint8_t test_image[VM_IMAGE_MAX];

typedef struct {
    unsigned clears, puts, keys;
    uint8_t clear_fg, clear_bg;
    uint8_t x, y, glyph, fg, bg;
    uint8_t key;
} MockHal;

static void clear(void *context, uint8_t fg, uint8_t bg)
{
    MockHal *mock = context;
    mock->clears++;
    mock->clear_fg = fg;
    mock->clear_bg = bg;
}

static void put_cell(void *context, uint8_t x, uint8_t y, uint8_t glyph,
                     uint8_t fg, uint8_t bg)
{
    MockHal *mock = context;
    mock->puts++;
    mock->x = x;
    mock->y = y;
    mock->glyph = glyph;
    mock->fg = fg;
    mock->bg = bg;
}

static uint8_t poll_key(void *context)
{
    MockHal *mock = context;
    mock->keys++;
    uint8_t key = mock->key;
    mock->key = HAL_KEY_NONE;
    return key;
}

static Hal mock_hal(MockHal *mock)
{
    return (Hal){ .context = mock, .clear = clear, .put_cell = put_cell, .poll_key = poll_key };
}

static void set_word(size_t offset, uint16_t value)
{
    test_image[offset] = (uint8_t)value;
    test_image[offset + 1u] = (uint8_t)((uint32_t)value >> 8u);
}

static size_t make_image(const uint8_t *code, uint16_t code_size,
                         uint16_t ram_size, uint16_t tick_entry)
{
    memcpy(test_image, "RVM1\1\0", 6);
    set_word(6, code_size);
    set_word(8, 0);
    set_word(10, ram_size);
    set_word(12, 0);
    set_word(14, tick_entry);
    memcpy(test_image + VM_HEADER_BYTES, code, code_size);
    return VM_HEADER_BYTES + code_size;
}

static void test_game_image(const char *path)
{
    CHECK(vm_load_file(&vm, &file_storage, path) == VM_OK);
    CHECK((uint32_t)vm.code_len + vm.ro_len + VM_HEADER_BYTES == GAME_BYTECODE_SIZE);
    CHECK(memcmp(file_storage.bytes, game_bytecode, GAME_BYTECODE_SIZE) == 0);
    CHECK(vm_load_bytes(&vm, game_bytecode, GAME_BYTECODE_SIZE) == VM_OK);
    CHECK(vm_run_tick(&vm, NULL, 100) == VM_ERR_STATE);
}

static uint32_t test_clock(void *context)
{
    return *(const uint32_t *)context;
}

static void test_time_service(void)
{
    static const uint8_t code[] = { WORD(0), SYS, TIME_MS, ST16, END_TICK };
    size_t size = make_image(code, sizeof code, 2, 0);
    uint32_t milliseconds = UINT32_C(0x1234ABCD);
    Hal hal = { .context = &milliseconds, .now_ms = test_clock };
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_OK);
    CHECK(vm_run_init(&vm, &hal, 4) == VM_OK);
    CHECK(vm.ram[0] == 0xCD && vm.ram[1] == 0xAB);
    CHECK(vm_run_init(&vm, &hal, 4) == VM_ERR_STATE);
    CHECK(vm_run_tick(&vm, NULL, 4) == VM_ERR_SYSCALL);
}

static void test_arithmetic_and_memory(void)
{
    static const uint8_t code[] = {
        WORD(0), WORD(0xFFFF), WORD(2), ADD, ST16,
        WORD(2), WORD(0), WORD(1), SUB, ST16,
        WORD(4), WORD(0x8001), WORD(2), MUL, ST16,
        WORD(6), WORD(2), WORD(19), SWAP, DIV, ST8,
        WORD(7), WORD(19), WORD(2), MOD, ST8,
        WORD(8), WORD(0x8000), WORD(1), LTS, ST8,
        WORD(9), WORD(0x8000), WORD(1), LTU, ST8,
        WORD(10), WORD(2), LD16, WORD(0xFFFF), EQ, ST8,
        WORD(11), WORD(0), LDC16, DUP, XOR, ST8,
        WORD(12), WORD(0), LDC16, WORD(0x1100), AND, WORD(0x0040), OR, ST16,
        WORD(14), WORD(12), LD8, ST8, END_TICK
    };
    static const uint8_t expected[] = {
        1, 0, 0xFF, 0xFF, 2, 0, 9, 1, 1, 0, 1, 0, 0x40, 0x10, 0x40
    };
    size_t size = make_image(code, sizeof code, sizeof expected, 0);
    set_word(8, 2);
    set_word(size, 0x1234);
    CHECK(vm_load_bytes(&vm, test_image, size + 2u) == VM_OK);
    CHECK(vm_run_init(&vm, NULL, 100) == VM_OK);
    CHECK(memcmp(vm.ram, expected, sizeof expected) == 0);
}

static void test_branches_and_calls(void)
{
    static const uint8_t code[] = {
        END_TICK,                            /* 0: init */
        SYS, KEY, JZ, LE16(12),               /* 1: tick */
        CALL, LE16(20), JMP, LE16(19),         /* 6: nonzero key */
        WORD(0), WORD(42), ST8,               /* 12: no key */
        END_TICK,                            /* 19: done */
        WORD(0), WORD(99), ST8, RET           /* 20: subroutine */
    };
    size_t size = make_image(code, sizeof code, 1, 1);
    MockHal mock = { .key = HAL_KEY_UP };
    Hal hal = mock_hal(&mock);
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_OK);
    CHECK(vm_run_init(&vm, &hal, 1) == VM_OK);
    CHECK(vm_run_tick(&vm, &hal, 20) == VM_OK && vm.ram[0] == 99);
    CHECK(vm_run_tick(&vm, &hal, 20) == VM_OK && vm.ram[0] == 42);
}

static void test_image_validation(void)
{
    static const uint8_t code[] = { JMP, LE16(3), END_TICK };
    size_t size = make_image(code, sizeof code, VM_RAM_MAX, 3);
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_OK);
    CHECK(vm_load_bytes(&vm, test_image, size - 1u) == VM_ERR_IMAGE);
    CHECK(vm_run_init(&vm, NULL, 5) == VM_ERR_STATE);
    CHECK(vm_load_bytes(&vm, test_image, size + 1u) == VM_ERR_IMAGE);

    test_image[5] = 1;
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_ERR_IMAGE);
    test_image[5] = 0;
    test_image[4] = 2;
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_ERR_IMAGE);
    test_image[4] = 1;
    set_word(10, VM_RAM_MAX + 1u);
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_ERR_IMAGE);
    set_word(10, 0);
    set_word(14, 1);
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_ERR_TARGET);
    set_word(14, 3);
    set_word(VM_HEADER_BYTES + 1, 2);
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_ERR_TARGET);

    test_image[VM_HEADER_BYTES] = 0xFF;
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_ERR_OPCODE);

    static const uint8_t cut_operand[] = { PUSH, 0 };
    size = make_image(cut_operand, sizeof cut_operand, 0, 0);
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_ERR_IMAGE);

    static const uint8_t bad_service[] = { SYS, 0xFF, END_TICK };
    size = make_image(bad_service, sizeof bad_service, 0, 0);
    CHECK(vm_load_bytes(&vm, test_image, size) == VM_ERR_SYSCALL);
}

static void expect_fault(const uint8_t *code, uint16_t size, const Hal *hal,
                         uint32_t budget, VmStatus expected)
{
    size_t image_size = make_image(code, size, 1, 0);
    CHECK(vm_load_bytes(&vm, test_image, image_size) == VM_OK);
    CHECK(vm_run_init(&vm, hal, budget) == expected);
    CHECK(vm_run_init(&vm, hal, budget) == VM_ERR_STATE);
}

static void test_execution_faults(void)
{
    static const uint8_t underflow[] = { DROP, END_TICK };
    static const uint8_t overflow[] = { WORD(1), DUP, JMP, LE16(3) };
    static const uint8_t recursion[] = { CALL, LE16(0), END_TICK };
    static const uint8_t return_underflow[] = { RET };
    static const uint8_t dirty_stack[] = { WORD(1), END_TICK };
    static const uint8_t div_zero[] = { WORD(1), WORD(0), DIV, END_TICK };
    static const uint8_t out_of_bounds[] = { WORD(0), WORD(0x1234), ST16, END_TICK };
    static const uint8_t no_constants[] = { WORD(0), LDC8, END_TICK };
    static const uint8_t loop[] = { JMP, LE16(0) };
    static const uint8_t no_hal[] = { SYS, KEY, DROP, END_TICK };
    static const uint8_t invalid_cell[] = {
        WORD(80), WORD(0), WORD(64), WORD(15), WORD(0), SYS, PUT_CELL, END_TICK
    };

    expect_fault(underflow, sizeof underflow, NULL, 5, VM_ERR_STACK);
    expect_fault(overflow, sizeof overflow, NULL, 512, VM_ERR_STACK);
    expect_fault(recursion, sizeof recursion, NULL, 100, VM_ERR_STACK);
    expect_fault(return_underflow, sizeof return_underflow, NULL, 5, VM_ERR_STACK);
    expect_fault(dirty_stack, sizeof dirty_stack, NULL, 5, VM_ERR_STACK);
    expect_fault(div_zero, sizeof div_zero, NULL, 5, VM_ERR_DIV_ZERO);
    expect_fault(out_of_bounds, sizeof out_of_bounds, NULL, 5, VM_ERR_MEMORY);
    expect_fault(no_constants, sizeof no_constants, NULL, 5, VM_ERR_MEMORY);
    expect_fault(loop, sizeof loop, NULL, 5, VM_ERR_BUDGET);
    expect_fault(no_hal, sizeof no_hal, NULL, 5, VM_ERR_SYSCALL);

    MockHal mock = {0};
    Hal hal = mock_hal(&mock);
    expect_fault(invalid_cell, sizeof invalid_cell, &hal, 10, VM_ERR_SYSCALL);
    CHECK(mock.puts == 0);
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    test_game_image(argv[1]);
    test_time_service();
    test_arithmetic_and_memory();
    test_branches_and_calls();
    test_image_validation();
    test_execution_faults();
    return EXIT_SUCCESS;
}

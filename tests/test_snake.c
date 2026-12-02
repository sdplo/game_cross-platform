#include "game_bytecode.h"
#include "vm/vm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* State layout from main.vmasm. Tests read it to compare the ring, the
 * occupancy map and the visible screen, and to seed short boundary scenarios.
 */
enum {
    STATE = 0, DIR = 2, TURN = 4, SPEED = 8, SCORE = 10, LENGTH = 12,
    HEAD = 14, TAIL = 16, FOOD = 18, BODY = 64, OCCUPIED = 1216
};
enum { TITLE, PLAY, LOST, WON };
enum {
    WIDTH = 32, ROWS = 18, CELLS = WIDTH * ROWS,
    FIRST_HEAD = 304, BUDGET = 20000
};
#define NO_FOOD UINT16_MAX
#define FUZZ_FRAMES UINT32_C(50000)

static Vm vm;
static uint32_t virtual_ms;
static uint32_t frame_number;
static uint32_t active_seed;
static uint8_t next_key;

typedef struct {
    uint8_t glyph;
    uint8_t fg;
    uint8_t bg;
} Cell;

static struct {
    uint8_t before[16];
    Cell cells[HAL_ROWS][HAL_COLS];
    uint8_t after[16];
} screen;

#define CHECK(condition)                                                    \
    do {                                                                    \
        if (!(condition)) {                                                 \
            fprintf(stderr, "%s:%d: %s (seed %08lx, frame %lu)\n",            \
                    __func__, __LINE__, #condition,                          \
                    (unsigned long)active_seed, (unsigned long)frame_number); \
            exit(EXIT_FAILURE);                                             \
        }                                                                   \
    } while (0)

static uint16_t get(unsigned address)
{
    return (uint16_t)((uint32_t)vm.ram[address] |
                      ((uint32_t)vm.ram[address + 1u] << 8u));
}

static void set(unsigned address, uint16_t value)
{
    vm.ram[address] = (uint8_t)value;
    vm.ram[address + 1u] = (uint8_t)((uint32_t)value >> 8u);
}

static uint16_t body(unsigned slot)
{
    return get(BODY + 2u * slot);
}

static uint16_t head_cell(void)
{
    return body(get(HEAD));
}

static void clear(void *context, uint8_t fg, uint8_t bg)
{
    (void)context;
    CHECK(fg <= 15 && bg <= 7);
    for (unsigned y = 0; y < HAL_ROWS; ++y) {
        for (unsigned x = 0; x < HAL_COLS; ++x) {
            screen.cells[y][x] = (Cell){ ' ', fg, bg };
        }
    }
}

static void paint(void *context, uint8_t x, uint8_t y, uint8_t glyph,
                  uint8_t fg, uint8_t bg)
{
    (void)context;
    CHECK(x < HAL_COLS && y < HAL_ROWS);
    CHECK(glyph >= 32 && glyph <= 126 && fg <= 15 && bg <= 7);
    screen.cells[y][x] = (Cell){ glyph, fg, bg };
}

static uint8_t key(void *context)
{
    (void)context;
    uint8_t result = next_key;
    next_key = HAL_KEY_NONE;
    return result;
}

static uint32_t clock_ms(void *context)
{
    (void)context;
    return virtual_ms;
}

static const Hal hal = {
    .clear = clear,
    .put_cell = paint,
    .poll_key = key,
    .now_ms = clock_ms
};

static void check_guards(void)
{
    for (size_t i = 0; i < sizeof screen.before; ++i) {
        CHECK(screen.before[i] == 0xA5 && screen.after[i] == 0x5A);
    }
    CHECK(vm.value_count == 0 && vm.return_count == 0 && !vm.faulted);
}

static void load_game(uint32_t time)
{
    virtual_ms = time;
    frame_number = 0;
    next_key = HAL_KEY_NONE;
    memset(screen.before, 0xA5, sizeof screen.before);
    memset(screen.after, 0x5A, sizeof screen.after);
    CHECK(vm_load_bytes(&vm, game_bytecode, GAME_BYTECODE_SIZE) == VM_OK);
    CHECK(vm_run_init(&vm, &hal, BUDGET) == VM_OK);
    check_guards();
}

static void tick(uint8_t action, uint32_t elapsed_ms)
{
    virtual_ms += elapsed_ms;
    next_key = action;
    ++frame_number;
    VmStatus status = vm_run_tick(&vm, &hal, BUDGET);
    if (status != VM_OK) {
        fprintf(stderr, "VM status %d, pc %u\n", (int)status, (unsigned)vm.pc);
    }
    CHECK(status == VM_OK);
    CHECK(next_key == HAL_KEY_NONE);
    check_guards();
}

static void expect_text(unsigned x, unsigned y, const char *text)
{
    while (*text) {
        CHECK(x < HAL_COLS && y < HAL_ROWS);
        CHECK(screen.cells[y][x++].glyph == (uint8_t)*text++);
    }
}

static void check_arena_cell(unsigned cell, char glyph)
{
    unsigned x = 1u + cell % WIDTH;
    unsigned y = 4u + cell / WIDTH;
    CHECK(screen.cells[y][x].glyph == (uint8_t)glyph);
}

static bool adjacent(unsigned a, unsigned b)
{
    unsigned difference = a > b ? a - b : b - a;
    return difference == WIDTH || (difference == 1 && a / WIDTH == b / WIDTH);
}

static void check_game_state(void)
{
    uint16_t state = get(STATE);
    CHECK(state <= WON);
    if (state == TITLE) {
        CHECK(get(LENGTH) == 0 && get(SCORE) == 0);
        expect_text(32, 7, "R E T R O  S N A K E");
        return;
    }

    uint16_t length = get(LENGTH);
    uint16_t score = get(SCORE);
    uint16_t food = get(FOOD);
    uint16_t speed = get(SPEED);
    unsigned slot = get(TAIL);
    CHECK(length >= 3 && length <= CELLS && score == length - 3u);
    CHECK(speed == (score / 5u < 4u ? score / 5u : 4u));
    CHECK(slot < CELLS && get(HEAD) < CELLS);
    CHECK(get(DIR) >= HAL_KEY_UP && get(DIR) <= HAL_KEY_RIGHT);
    CHECK(get(TURN) <= HAL_KEY_RIGHT);

    uint8_t seen[CELLS] = {0};
    uint16_t previous = 0;
    for (unsigned i = 0; i < length; ++i) {
        uint16_t cell = body(slot);
        CHECK(cell < CELLS && !seen[cell]);
        CHECK(i == 0 || adjacent(previous, cell));
        seen[cell] = 1;
        CHECK(i + 1u < length || slot == get(HEAD));
        slot = (slot + 1u) % CELLS;
        previous = cell;
    }

    if (state == WON) {
        CHECK(length == CELLS && food == NO_FOOD);
        expect_text(31, 9, "BOARD CLEARED!");
    } else {
        CHECK(length < CELLS && food < CELLS && seen[food] == 0);
    }
    if (state == LOST) {
        expect_text(32, 9, "GAME OVER");
    }

    char hud[32];
    snprintf(hud, sizeof hud, "SCORE %03u   SPEED %u",
             (unsigned)score, (unsigned)speed + 1u);
    expect_text(2, 1, hud);

    for (unsigned i = 0; i < CELLS; ++i) {
        CHECK(vm.ram[OCCUPIED + i] == seen[i]);
        if (state == PLAY) {
            char glyph = i == previous ? '@' : seen[i] ? 'o' : i == food ? '*' : ' ';
            check_arena_cell(i, glyph);
        }
    }
}

static void test_controls_and_wall(void)
{
    load_game(UINT32_C(0xFFFFFF80));
    check_game_state();
    tick(HAL_KEY_UP, 0);
    CHECK(get(STATE) == TITLE);
    tick(HAL_KEY_ACTION, 0);
    check_game_state();
    CHECK(screen.cells[4][WIDTH + 1].glyph == '#');
    CHECK(screen.cells[4][WIDTH + 2].glyph == ' ');

    tick(HAL_KEY_LEFT, 299);
    CHECK(get(TURN) == HAL_KEY_NONE && head_cell() == FIRST_HEAD);
    tick(HAL_KEY_NONE, 1);
    CHECK(head_cell() == FIRST_HEAD + 1);
    tick(HAL_KEY_UP, 30);
    tick(HAL_KEY_DOWN, 30);
    tick(HAL_KEY_LEFT, 240);
    CHECK(head_cell() == FIRST_HEAD + 1 - WIDTH && get(DIR) == HAL_KEY_UP);
    check_game_state();

    for (unsigned i = 0; i < 9; ++i) {
        tick(HAL_KEY_NONE, 300);
    }
    CHECK(get(STATE) == LOST);
    check_game_state();
    tick(HAL_KEY_NONE, 500);
    CHECK(get(STATE) == LOST);
    tick(HAL_KEY_RESTART, 0);
    CHECK(get(STATE) == PLAY && head_cell() == FIRST_HEAD);
    check_game_state();
}

static void test_real_food(void)
{
    load_game(0);
    tick(HAL_KEY_ACTION, 0);
    CHECK(get(FOOD) == 174);
    tick(HAL_KEY_UP, 300);
    tick(HAL_KEY_LEFT, 300);
    tick(HAL_KEY_NONE, 300);
    tick(HAL_KEY_UP, 300);
    tick(HAL_KEY_NONE, 300);
    tick(HAL_KEY_NONE, 300);
    CHECK(head_cell() == 174 && get(SCORE) == 1 && get(LENGTH) == 4);
    check_game_state();
    tick(HAL_KEY_RESTART, 0);
    CHECK(get(SCORE) == 0 && get(LENGTH) == 3 && get(SPEED) == 0);
    check_game_state();
}

static void seed_body(const uint16_t *segments, unsigned length, unsigned tail,
                      uint16_t direction, uint16_t food)
{
    memset(vm.ram + OCCUPIED, 0, CELLS);
    for (unsigned i = 0; i < length; ++i) {
        unsigned slot = (tail + i) % CELLS;
        set(BODY + 2u * slot, segments[i]);
        vm.ram[OCCUPIED + segments[i]] = 1;
    }
    unsigned score = length - 3u;
    set(TAIL, (uint16_t)tail);
    set(HEAD, (uint16_t)((tail + length - 1u) % CELLS));
    set(LENGTH, (uint16_t)length);
    set(SCORE, (uint16_t)score);
    set(SPEED, (uint16_t)(score / 5u < 4u ? score / 5u : 4u));
    set(DIR, direction);
    set(FOOD, food);
}

static void test_turns_and_collisions(void)
{
    static const uint16_t square[] = { 66, 67, 99, 98 };
    static const uint16_t hook[] = { 65, 66, 67, 99, 131, 130, 98 };
    static const uint16_t side[] = { 124, 125, 126, 127 };

    load_game(0);
    tick(HAL_KEY_ACTION, 0);
    seed_body(square, sizeof square / sizeof *square, CELLS - 4, HAL_KEY_LEFT, 150);
    tick(HAL_KEY_UP, 300);
    CHECK(get(STATE) == PLAY && head_cell() == 66 && get(HEAD) == 0);
    CHECK(get(TAIL) == CELLS - 3 && vm.ram[OCCUPIED + 66] == 1);

    tick(HAL_KEY_RESTART, 0);
    seed_body(hook, sizeof hook / sizeof *hook, 0, HAL_KEY_UP, 150);
    tick(HAL_KEY_UP, 300);
    CHECK(get(STATE) == LOST && head_cell() == 98);
    check_game_state();

    tick(HAL_KEY_ACTION, 0);
    seed_body(side, sizeof side / sizeof *side, 0, HAL_KEY_RIGHT, 150);
    tick(HAL_KEY_NONE, 300);
    CHECK(get(STATE) == LOST && head_cell() == 127);
    check_game_state();
}

static void test_speed_and_win(void)
{
    static const uint16_t straight[] = { 298, 299, 300, 301, 302, 303, 304 };
    static uint16_t path[CELLS - 1];

    load_game(0);
    tick(HAL_KEY_ACTION, 0);
    seed_body(straight, sizeof straight / sizeof *straight, 0, HAL_KEY_RIGHT, 305);
    tick(HAL_KEY_NONE, 300);
    CHECK(get(SCORE) == 5 && get(SPEED) == 1 && get(LENGTH) == 8);
    expect_text(2, 1, "SCORE 005   SPEED 2");
    tick(HAL_KEY_NONE, 239);
    CHECK(head_cell() == 305);
    tick(HAL_KEY_NONE, 1);
    CHECK(head_cell() == 306);

    tick(HAL_KEY_RESTART, 0);
    for (unsigned i = 0; i < CELLS - 1; ++i) {
        unsigned row = i / WIDTH;
        unsigned col = i % WIDTH;
        path[i] = (uint16_t)(row * WIDTH + (row % 2u ? WIDTH - 1u - col : col));
    }
    seed_body(path, CELLS - 1, 0, HAL_KEY_LEFT, (ROWS - 1) * WIDTH);
    tick(HAL_KEY_NONE, 90);
    CHECK(get(STATE) == WON);
    check_game_state();
    tick(HAL_KEY_ACTION, 0);
    CHECK(get(STATE) == PLAY && get(SCORE) == 0 && get(SPEED) == 0);
    check_game_state();
}

static uint32_t random_value(uint32_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state;
}

static void test_fuzz(void)
{
    static const uint32_t seeds[] = { 0xC0FFEE, 0x8AB19D03, 0x51A7, 0x10001, 0x1234ABCD };
    static const uint8_t actions[] = {
        HAL_KEY_NONE, HAL_KEY_NONE, HAL_KEY_NONE, HAL_KEY_NONE,
        HAL_KEY_NONE, HAL_KEY_NONE, HAL_KEY_NONE, HAL_KEY_NONE,
        HAL_KEY_UP, HAL_KEY_DOWN, HAL_KEY_LEFT, HAL_KEY_RIGHT,
        HAL_KEY_ACTION, HAL_KEY_NONE, HAL_KEY_QUIT, UINT8_MAX
    };
    unsigned losses = 0;
    unsigned moves = 0;
    unsigned growth = 0;
    unsigned frames = 0;
    for (size_t run = 0; run < sizeof seeds / sizeof *seeds; ++run) {
        active_seed = seeds[run];
        uint32_t rng = active_seed;
        load_game(UINT32_MAX - 1000u);
        for (unsigned i = 0; i < FUZZ_FRAMES / (sizeof seeds / sizeof *seeds); ++i) {
            uint16_t old_mode = get(STATE);
            uint16_t old_head = head_cell();
            uint16_t old_score = get(SCORE);
            uint32_t roll = random_value(&rng);
            uint8_t action = (roll >> 8u) % 128u == 0 ? HAL_KEY_RESTART :
                             actions[roll % (sizeof actions / sizeof *actions)];
            uint32_t elapsed = random_value(&rng) % 161u;
            tick(action, elapsed);
            check_game_state();
            uint16_t mode = get(STATE);
            losses += old_mode == PLAY && mode == LOST;
            if (old_mode == PLAY && mode == PLAY && action != HAL_KEY_RESTART) {
                unsigned current_head = head_cell();
                unsigned score = get(SCORE);
                CHECK(score == old_score || score == old_score + 1u);
                CHECK(current_head == old_head || adjacent(current_head, old_head));
                CHECK(score == old_score || current_head != old_head);
                moves += current_head != old_head;
                growth += score > old_score;
            }
            ++frames;
        }
    }
    CHECK(frames == FUZZ_FRAMES);
    fprintf(stderr, "%u frames, %u moves, %u losses, %u growth events\n",
            frames, moves, losses, growth);
    CHECK(losses > 100 && moves > 1000 && growth > 0);
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    if (strcmp(argv[1], "fuzz") == 0) {
        test_fuzz();
    } else {
        CHECK(strcmp(argv[1], "rules") == 0);
        test_controls_and_wall();
        test_real_food();
        test_turns_and_collisions();
        test_speed_and_win();
    }
    return EXIT_SUCCESS;
}

#include "runtime/app.h"
#include "screen.h"

#include <stdio.h>
#include <stdlib.h>

#define BIOS_DAY_TICKS UINT32_C(0x1800B0)
#define BIOS_TICK_WORDS ((const volatile uint16_t __far *)0x0040006CUL)
#define VGA_TEXT ((volatile uint16_t __far *)0xB8000000UL)

typedef struct {
    Screen screen;
    uint32_t previous_ticks;
    uint32_t milliseconds;
    uint16_t fraction;
    uint8_t original_mode;
    uint8_t original_page;
    uint16_t original_cursor;
} Dos;

static Dos dos;

static uint32_t bios_ticks(void)
{
    uint16_t high, low, check;
    do {
        high = BIOS_TICK_WORDS[1];
        low = BIOS_TICK_WORDS[0];
        check = BIOS_TICK_WORDS[1];
    } while (high != check);
    return ((uint32_t)high << 16) | low;
}

static void video_service(uint16_t ax)
{
    __asm__ volatile ("int $0x10" : "+a"(ax) : : "cc", "memory");
}

static void set_cursor(uint16_t shape)
{
    uint16_t ax = 0x0100;
    __asm__ volatile ("int $0x10" : "+a"(ax), "+c"(shape) : : "cc", "memory");
}

static bool dos_init(void *context)
{
    Dos *state = context;
    uint16_t ax = 0x0F00, bx, cx, dx;
    __asm__ volatile ("int $0x10" : "+a"(ax), "=b"(bx) : : "cc", "memory");
    state->original_mode = (uint8_t)ax;
    state->original_page = (uint8_t)(bx >> 8u);
    ax = 0x0300;
    bx = (uint16_t)((uint16_t)state->original_page << 8u);
    __asm__ volatile ("int $0x10" : "+a"(ax), "+b"(bx), "=c"(cx), "=d"(dx)
                      : : "cc", "memory");
    state->original_cursor = cx;
    video_service(0x0003);
    set_cursor(0x2000);

    state->previous_ticks = bios_ticks();
    state->milliseconds = 0;
    state->fraction = 0;
    return true;
}

static void dos_shutdown(void *context)
{
    Dos *state = context;
    video_service(state->original_mode);
    video_service((uint16_t)(0x0500u | state->original_page));
    set_cursor(state->original_cursor);
}

static uint32_t dos_now(void *context)
{
    Dos *state = context;
    uint32_t current = bios_ticks();
    uint32_t previous = state->previous_ticks;
    uint32_t delta = current >= previous ? current - previous :
                     BIOS_DAY_TICKS - previous + current;
    /* 54.925 ms/tick. Split the product to keep it within 32 bits. */
    uint32_t fraction = (delta % 1000u) * UINT32_C(54925) + state->fraction;
    state->milliseconds += (delta / 1000u) * UINT32_C(54925) + fraction / 1000u;
    state->fraction = (uint16_t)(fraction % 1000u);
    state->previous_ticks = current;
    return state->milliseconds;
}

static void dos_delay(void *context, uint32_t ms)
{
    uint32_t start = dos_now(context);
    while (dos_now(context) - start < ms) {
        /* DOS idle interrupt, with the BIOS clock still running. */
        __asm__ volatile ("int $0x28" : : : "cc", "memory");
    }
}

static uint8_t dos_key(void *context)
{
    (void)context;
    uint16_t key;
    __asm__ volatile (
        "movw $0x1100, %%ax\n\t"
        "int $0x16\n\t"
        "jz 1f\n\t"
        "movw $0x1000, %%ax\n\t"
        "int $0x16\n\t"
        "jmp 2f\n"
        "1: xorw %%ax, %%ax\n"
        "2:"
        : "=a"(key) : : "cc", "memory");
    switch ((uint8_t)key) {
    case 0:
    case 0xE0:
        switch (key >> 8u) {
        case 0x48: return HAL_KEY_UP;
        case 0x50: return HAL_KEY_DOWN;
        case 0x4B: return HAL_KEY_LEFT;
        case 0x4D: return HAL_KEY_RIGHT;
        default: return HAL_KEY_NONE;
        }
    case 'w': case 'W': return HAL_KEY_UP;
    case 's': case 'S': return HAL_KEY_DOWN;
    case 'a': case 'A': return HAL_KEY_LEFT;
    case 'd': case 'D': return HAL_KEY_RIGHT;
    case ' ': case '\r': return HAL_KEY_ACTION;
    case 'r': case 'R': return HAL_KEY_RESTART;
    case 'q': case 'Q': case 3: case 27: return HAL_KEY_QUIT;
    default: return HAL_KEY_NONE;
    }
}

static void dos_clear(void *context, uint8_t fg, uint8_t bg)
{
    Dos *state = context;
    screen_clear(&state->screen, fg, bg);
}

static void dos_put(void *context, uint8_t x, uint8_t y, uint8_t ch, uint8_t fg, uint8_t bg)
{
    Dos *state = context;
    screen_put(&state->screen, x, y, ch, fg, bg);
}

static void dos_present(void *context)
{
    Dos *state = context;
    if (state->screen.dirty) {
        for (unsigned i = 0; i < SCREEN_BYTES; i += 2) {
            uint16_t ch = state->screen.cells[i];
            uint16_t attr = state->screen.cells[i + 1u];
            VGA_TEXT[i / 2u] = ch | (attr << 8u);
        }
        state->screen.dirty = false;
    }
}

int main(void)
{
    static const Hal hal = {
        &dos, dos_init, dos_shutdown, dos_clear, dos_put, dos_present,
        dos_key, dos_now, dos_delay
    };
    if (app_start(&hal)) {
        while (app_tick()) {
            hal.delay_ms(hal.context, 15);
        }
        app_stop();
    }
    if (app_error()) {
        fputs(app_error(), stderr);
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

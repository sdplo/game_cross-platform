#include "screen.h"

static uint8_t attribute(uint8_t fg, uint8_t bg)
{
    return (uint8_t)((bg << 4) | fg);
}

void screen_clear(Screen *screen, uint8_t fg, uint8_t bg)
{
    uint8_t attr = attribute(fg, bg);
    for (unsigned i = 0; i < SCREEN_BYTES; i += 2) {
        screen->cells[i] = ' ';
        screen->cells[i + 1] = attr;
    }
    screen->dirty = true;
}

void screen_put(Screen *screen, uint8_t x, uint8_t y, uint8_t ch,
                uint8_t fg, uint8_t bg)
{
    unsigned i = 2u * ((unsigned)y * HAL_COLS + x);
    uint8_t attr = attribute(fg, bg);
    if (screen->cells[i] != ch || screen->cells[i + 1] != attr) {
        screen->cells[i] = ch;
        screen->cells[i + 1] = attr;
        screen->dirty = true;
    }
}

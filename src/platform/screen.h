#ifndef RETRO_SCREEN_H
#define RETRO_SCREEN_H

#include "hal.h"

enum { SCREEN_BYTES = HAL_ROWS * HAL_COLS * 2 };

typedef struct {
    uint8_t cells[SCREEN_BYTES]; /* ASCII, VGA attribute, in row-major order. */
    bool dirty;
} Screen;

void screen_clear(Screen *screen, uint8_t fg, uint8_t bg);
void screen_put(Screen *screen, uint8_t x, uint8_t y, uint8_t ch,
                uint8_t fg, uint8_t bg);

#endif

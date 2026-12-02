#ifndef RETRO_HAL_H
#define RETRO_HAL_H

#include <stdbool.h>
#include <stdint.h>

enum {
    HAL_COLS = 80,
    HAL_ROWS = 25
};

enum {
    HAL_KEY_NONE = 0,
    HAL_KEY_UP,
    HAL_KEY_DOWN,
    HAL_KEY_LEFT,
    HAL_KEY_RIGHT,
    HAL_KEY_ACTION,
    HAL_KEY_RESTART,
    HAL_KEY_QUIT
};

/* Video operations modify a pending frame until present() is called.
 * Colors use VGA palette indices (foreground 0..15, background 0..7).
 * Glyphs are printable ASCII. clear() fills the screen with spaces.
 * poll_key() returns the next action, or HAL_KEY_NONE without waiting.
 * now_ms() is monotonic modulo 2^32. delay_ms() is for blocking hosts;
 * an event-loop host schedules its next frame and leaves delay_ms NULL.
 */
typedef struct {
    void *context;
    bool (*init)(void *context);
    void (*shutdown)(void *context);
    void (*clear)(void *context, uint8_t fg_color, uint8_t bg_color);
    void (*put_cell)(void *context, uint8_t x, uint8_t y, uint8_t ch,
                     uint8_t fg_color, uint8_t bg_color);
    void (*present)(void *context);
    uint8_t (*poll_key)(void *context);
    uint32_t (*now_ms)(void *context);
    void (*delay_ms)(void *context, uint32_t milliseconds);
} Hal;

#endif

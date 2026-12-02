#include "runtime/app.h"
#include "screen.h"

#include <emscripten.h>
#include <stdlib.h>

enum { KEY_CAPACITY = 32 };

typedef struct {
    Screen screen;
    uint8_t keys[KEY_CAPACITY];
    unsigned read, count;
    double clock_start;
} Web;

static Web web;

EM_JS(void, draw_canvas, (const uint8_t *cells, unsigned length), {
    Module.drawFrame(HEAPU8.subarray(cells, cells + length));
});

EM_JS(void, show_error, (const char *message), {
    Module.reportError(UTF8ToString(message));
});

EMSCRIPTEN_KEEPALIVE void web_enqueue_key(unsigned key)
{
    if (key >= HAL_KEY_UP && key <= HAL_KEY_RESTART && web.count < KEY_CAPACITY) {
        web.keys[(web.read + web.count) % KEY_CAPACITY] = (uint8_t)key;
        web.count++;
    }
}

static bool web_init(void *context)
{
    Web *state = context;
    state->clock_start = emscripten_get_now();
    return true;
}

static void web_shutdown(void *context)
{
    (void)context;
}

static uint32_t web_now(void *context)
{
    const Web *state = context;
    return (uint32_t)(uint64_t)(emscripten_get_now() - state->clock_start);
}

static uint8_t web_key(void *context)
{
    Web *state = context;
    if (state->count == 0) {
        return HAL_KEY_NONE;
    }
    uint8_t key = state->keys[state->read];
    state->read = (state->read + 1u) % KEY_CAPACITY;
    state->count--;
    return key;
}

static void web_clear(void *context, uint8_t fg, uint8_t bg)
{
    Web *state = context;
    screen_clear(&state->screen, fg, bg);
}

static void web_put(void *context, uint8_t x, uint8_t y, uint8_t ch, uint8_t fg, uint8_t bg)
{
    Web *state = context;
    screen_put(&state->screen, x, y, ch, fg, bg);
}

static void web_present(void *context)
{
    Web *state = context;
    if (state->screen.dirty) {
        draw_canvas(state->screen.cells, SCREEN_BYTES);
        state->screen.dirty = false;
    }
}

static void frame(void)
{
    if (!app_tick()) {
        emscripten_cancel_main_loop();
        app_stop();
        if (app_error()) {
            show_error(app_error());
        }
    }
}

int main(void)
{
    static const Hal hal = {
        &web, web_init, web_shutdown, web_clear, web_put, web_present,
        web_key, web_now, NULL
    };
    if (!app_start(&hal)) {
        show_error(app_error());
        return EXIT_FAILURE;
    }
    emscripten_set_main_loop(frame, 0, false);
    return EXIT_SUCCESS;
}

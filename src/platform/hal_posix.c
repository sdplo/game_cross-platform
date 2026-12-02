#define _POSIX_C_SOURCE 200809L

#include "runtime/app.h"
#include "screen.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static const int exit_signals[] = { SIGINT, SIGTERM, SIGHUP, SIGQUIT };
static volatile sig_atomic_t exit_requested;

typedef struct {
    Screen screen;
    struct termios original;
    struct sigaction original_signals[sizeof exit_signals / sizeof *exit_signals];
    unsigned signal_count;
    bool terminal_active;
    bool screen_active;
    uint8_t escape_state;
    uint32_t escape_started;
} Posix;

static Posix posix;

static void stop_requested(int signal_number)
{
    (void)signal_number;
    exit_requested = 1;
}

static void restore_terminal(void *context)
{
    Posix *state = context;
    if (state->screen_active) {
        fputs("\033[0m\033[?7h\033[?25h\033[?1049l", stdout);
        fflush(stdout);
        state->screen_active = false;
    }
    if (state->terminal_active) {
        while (tcsetattr(STDIN_FILENO, TCSAFLUSH, &state->original) < 0 && errno == EINTR) {
        }
        state->terminal_active = false;
    }
    while (state->signal_count > 0) {
        unsigned i = --state->signal_count;
        sigaction(exit_signals[i], &state->original_signals[i], NULL);
    }
}

static void restore_at_exit(void)
{
    restore_terminal(&posix);
}

static bool posix_init(void *context)
{
    Posix *state = context;
    struct winsize size;
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO) ||
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) < 0 ||
        size.ws_col < HAL_COLS || size.ws_row < HAL_ROWS ||
        tcgetattr(STDIN_FILENO, &state->original) < 0) {
        return false;
    }
    if (atexit(restore_at_exit) != 0) {
        return false;
    }

    struct sigaction action = {0};
    action.sa_handler = stop_requested;
    sigemptyset(&action.sa_mask);
    for (unsigned i = 0; i < sizeof exit_signals / sizeof *exit_signals; ++i) {
        if (sigaction(exit_signals[i], &action, &state->original_signals[i]) < 0) {
            restore_terminal(state);
            return false;
        }
        state->signal_count++;
    }

    struct termios raw = state->original;
    raw.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON);
    raw.c_oflag &= ~OPOST;
    raw.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
    raw.c_cflag &= ~(CSIZE | PARENB);
    raw.c_cflag |= CS8;
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) < 0) {
        restore_terminal(state);
        return false;
    }
    state->terminal_active = true;

    state->screen_active = true;
    if (fputs("\033[?1049h\033[?25l\033[?7l\033[2J", stdout) == EOF ||
        fflush(stdout) == EOF) {
        restore_terminal(state);
        return false;
    }
    return true;
}

static uint32_t posix_now(void *context)
{
    (void)context;
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) != 0) {
        return 0;
    }
    return (uint32_t)time.tv_sec * UINT32_C(1000) + (uint32_t)(time.tv_nsec / 1000000L);
}

static void posix_delay(void *context, uint32_t ms)
{
    (void)context;
    struct timespec remaining = { (time_t)(ms / 1000u), (long)(ms % 1000u) * 1000000L };
    while (!exit_requested && nanosleep(&remaining, &remaining) < 0 && errno == EINTR) {
    }
}

static void posix_clear(void *context, uint8_t fg, uint8_t bg)
{
    Posix *state = context;
    screen_clear(&state->screen, fg, bg);
}

static void posix_put(void *context, uint8_t x, uint8_t y, uint8_t ch, uint8_t fg, uint8_t bg)
{
    Posix *state = context;
    screen_put(&state->screen, x, y, ch, fg, bg);
}

static void posix_present(void *context)
{
    static const unsigned ansi[] = { 0, 4, 2, 6, 1, 5, 3, 7 };
    Posix *state = context;
    if (!state->screen.dirty) {
        return;
    }
    unsigned previous = 256;
    for (unsigned y = 0; y < HAL_ROWS; ++y) {
        fprintf(stdout, "\033[%u;1H", y + 1u);
        for (unsigned x = 0; x < HAL_COLS; ++x) {
            unsigned i = 2u * (y * HAL_COLS + x);
            unsigned attr = state->screen.cells[i + 1u];
            if (attr != previous) {
                unsigned fg = (attr & 8u ? 90u : 30u) + ansi[attr & 7u];
                unsigned bg = 40u + ansi[(attr >> 4) & 7u];
                fprintf(stdout, "\033[%u;%um", fg, bg);
                previous = attr;
            }
            fputc(state->screen.cells[i], stdout);
        }
    }
    if (fflush(stdout) == EOF) {
        exit_requested = 1;
    }
    state->screen.dirty = false;
}

static uint8_t plain_key(unsigned char ch)
{
    switch (ch) {
    case 'w': case 'W': return HAL_KEY_UP;
    case 's': case 'S': return HAL_KEY_DOWN;
    case 'a': case 'A': return HAL_KEY_LEFT;
    case 'd': case 'D': return HAL_KEY_RIGHT;
    case ' ': case '\r': case '\n': return HAL_KEY_ACTION;
    case 'r': case 'R': return HAL_KEY_RESTART;
    case 'q': case 'Q': return HAL_KEY_QUIT;
    default: return HAL_KEY_NONE;
    }
}

static uint8_t read_key(void *context)
{
    Posix *state = context;
    if (exit_requested) {
        return HAL_KEY_QUIT;
    }
    if (state->escape_state && posix_now(state) - state->escape_started >= 60u) {
        bool was_escape = state->escape_state == 1;
        state->escape_state = 0;
        if (was_escape) {
            return HAL_KEY_QUIT;
        }
    }

    unsigned char ch;
    for (unsigned limit = 0; limit < 64 && read(STDIN_FILENO, &ch, 1) == 1; ++limit) {
        if (ch == 3) {
            return HAL_KEY_QUIT;
        }
        if (ch == 27) {
            state->escape_state = 1;
            state->escape_started = posix_now(state);
            continue;
        }
        if (state->escape_state == 1) {
            state->escape_state = ch == '[' || ch == 'O' ? 2 : 0;
            if (state->escape_state == 2) {
                continue;
            }
            return HAL_KEY_QUIT;
        }
        if (state->escape_state == 2) {
            if (ch < 0x40) {
                continue;
            }
            state->escape_state = 0;
            switch (ch) {
            case 'A': return HAL_KEY_UP;
            case 'B': return HAL_KEY_DOWN;
            case 'C': return HAL_KEY_RIGHT;
            case 'D': return HAL_KEY_LEFT;
            default: continue;
            }
        }
        uint8_t key = plain_key(ch);
        if (key != HAL_KEY_NONE) {
            return key;
        }
    }
    return HAL_KEY_NONE;
}

int main(int argc, char **argv)
{
    static const Hal hal = {
        &posix, posix_init, restore_terminal, posix_clear, posix_put,
        posix_present, read_key, posix_now, posix_delay
    };
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [game.vm]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (argc == 2 ? app_start_file(&hal, argv[1]) : app_start(&hal)) {
        while (app_tick()) {
            hal.delay_ms(hal.context, 15);
        }
        app_stop();
    }

    if (app_error()) {
        fprintf(stderr, "%s\n", app_error());
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

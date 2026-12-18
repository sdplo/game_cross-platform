#ifndef PRACT4_IO_H
#define PRACT4_IO_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    const char *path;
    bool interactive;
    bool no_pause;
} Options;

typedef struct {
    FILE *stream;
    const int32_t *demo;
    size_t count;
    size_t next;
    bool close_stream;
} Input;

void console_setup(void);
bool options_read(Options *options, int argc, char **argv, bool allow_interactive);
int finish(const Options *options, bool ok);
bool parse_int32(const char *token, int32_t *value);
bool input_open(Input *input, const char *path, bool interactive,
                const int32_t *demo, size_t count);
void input_close(Input *input);
bool input_read(Input *input, int32_t *value);
bool fit_result(int64_t value, int32_t *result);
const char *demo_binary_path(const char *executable);

extern const int32_t demo_sum[10];
extern const int32_t demo_coefficients[3];

#endif

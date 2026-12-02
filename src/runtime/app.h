#ifndef RETRO_APP_H
#define RETRO_APP_H

#include "platform/hal.h"

bool app_start(const Hal *hal);
bool app_tick(void);
void app_stop(void);
const char *app_error(void);

#ifdef GAME_ENABLE_FILE
bool app_start_file(const Hal *hal, const char *path);
#endif

#endif

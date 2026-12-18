#ifndef LAB_RND_H
#define LAB_RND_H

#include <stdint.h>

static uint32_t next_rnd(void)
{
    // Ненулевое состояние сохраняется между вызовами.
    static uint32_t state = 1;

    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;

    return state;
}

#endif

#pragma once
#include "Services/random.h"

enum { HOST_SEED = 4910 };
static inline bool host_word(void *context, uint32_t *word)
{
    uint32_t *seed = context;
    *seed = *seed * 1664525u + 1013904223u;
    *word = *seed;
    return true;
}

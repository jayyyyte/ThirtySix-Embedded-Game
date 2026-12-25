#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef bool (*ReadWord)(void *context, uint32_t *word);
typedef struct {
    ReadWord read;
    void *context;
} RandomSource;

enum { SHAPE_COUNT = 9, MAX_DRAWS = 8 };
typedef enum { RNG_SUCCESS, RNG_READ_FAILED, RNG_EXHAUSTED } DrawResult;
DrawResult draw_shape(RandomSource source, uint32_t level, uint8_t *index);

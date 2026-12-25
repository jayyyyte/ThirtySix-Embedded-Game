#pragma once
#include "Game/game.h"

enum { SAMPLE_MS = 5, DEBOUNCE_MS = 25, FIRST_REPEAT = 250, REPEAT = 90 };
typedef struct {
    uint32_t sample, changed[6], repeated;
    unsigned raw, stable, blocked, direction;
    bool repeating;
} Buttons;

/* Pin levels normalized to pressed bits, Down uses DOWN_PRESS. */
unsigned buttons_poll(Buttons *b, uint32_t now, unsigned pins);
void buttons_flush(Buttons *b);

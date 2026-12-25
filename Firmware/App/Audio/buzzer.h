#pragma once
#include "Game/game.h"

/* Zero requests quiet output. The adapter owns the timer and polarity. */
typedef bool (*PwmWrite)(void *context, unsigned hz);
typedef struct {
    PwmWrite write;
    void *context;
    uint32_t began, duration;
} Buzzer;
bool buzzer_update(Buzzer *b, uint32_t now, Effect effect, bool stop);

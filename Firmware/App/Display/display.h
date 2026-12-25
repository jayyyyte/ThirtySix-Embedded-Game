#pragma once
#include "Game/game.h"

enum { SCREEN_W = 240, SCREEN_H = 320, PIXELS = SCREEN_W * SCREEN_H };
typedef struct {
    volatile uint32_t *pixels;
    Board cached;
    Mode mode;
    uint32_t score, best, lines, frames;
    uint8_t next;
    bool flash;
} Display;
bool display_draw(Display *display, const GameState *state);

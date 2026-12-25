#pragma once
#include "Audio/buzzer.h"
#include "Display/display.h"
#include "Input/buttons.h"

typedef struct {
    Game game;
    Buttons buttons;
    Buzzer buzzer;
    Display screen;
    uint32_t sample;
} App;
typedef unsigned (*ReadPins)(void);
void app_init(App *app, RandomSource random, PwmWrite pwm, void *context,
              volatile uint32_t *pixels, Fault fault);
bool app_step(App *app, uint32_t now, ReadPins read_pins);

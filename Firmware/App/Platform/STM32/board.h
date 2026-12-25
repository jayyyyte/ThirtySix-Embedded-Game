#pragma once
#include "Services/app.h"

Fault board_init(volatile uint32_t **pixels);
unsigned board_pins(void);
bool board_word(void *context, uint32_t *out);
bool board_pwm(void *context, unsigned hz);
void board_indicate(Fault fault, uint32_t now);

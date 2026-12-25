#include "Platform/STM32/board.h"
#include "stm32f4xx_hal.h"

static App app;

void SysTick_Handler(void)
{
    HAL_IncTick();
}

int main(void)
{
    volatile uint32_t *pixels = NULL;
    Fault fault = board_init(&pixels);
    app_init(&app, (RandomSource){board_word, NULL}, board_pwm, NULL, pixels, fault);
    for (;;) {
        uint32_t now = HAL_GetTick();
        if (app.game.state.mode == GAME_ERROR) board_indicate(app.game.state.fault, now);
        else app_step(&app, now, board_pins);
        __WFI(); /* SysTick wakes the foreground loop every millisecond. */
    }
}

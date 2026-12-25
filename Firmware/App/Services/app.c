#include "app.h"

void app_init(App *a, RandomSource random, PwmWrite pwm, void *context,
              volatile uint32_t *pixels, Fault fault)
{
    *a = (App){.screen.pixels = pixels, .buzzer = {.write = pwm, .context = context}};
    if (!fault && (!pwm || !pwm(context, 0))) fault = PWM_FAULT;
    game_init(&a->game, random, fault);
    if (pixels) display_draw(&a->screen, game_snapshot(&a->game));
}

bool app_step(App *a, uint32_t now, ReadPins read_pins)
{
    unsigned actions = 0;
    if (now - a->sample >= SAMPLE_MS) {
        a->sample = now;
        actions = buttons_poll(&a->buttons, now, read_pins());
    }
    Mode previous = a->game.state.mode;
    Effect effect = game_update(&a->game, now, actions);
    Mode mode = a->game.state.mode;
    if (mode != previous) buttons_flush(&a->buttons);
    bool stop = mode == PAUSED || mode == GAME_ERROR ||
                (mode == PLAYING && previous != PLAYING);
    if (a->buzzer.write && (a->buzzer.duration || effect != SILENT || (stop && mode != previous))
        && !buzzer_update(&a->buzzer, now, effect, stop))
        game_fail(&a->game, PWM_FAULT);
    return a->screen.pixels && display_draw(&a->screen, game_snapshot(&a->game));
}

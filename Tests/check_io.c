#include "Services/app.h"
#include "Platform/Host/sequence.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "line %d: %s\n", __LINE__, #c); exit(1); } } while (0)

void check_buttons(void)
{
    Buttons b = {0};
    CHECK(!buttons_poll(&b, 5, DROP));
    CHECK(!buttons_poll(&b, 10, 0));
    unsigned once = DROP | ROTATE | USER;
    CHECK(!buttons_poll(&b, 15, once));
    CHECK(!buttons_poll(&b, 35, once));
    CHECK(buttons_poll(&b, 40, once) == once);
    CHECK(!buttons_poll(&b, 400, once));
    CHECK(!buttons_poll(&b, 405, MOVE_LEFT));
    CHECK(buttons_poll(&b, 430, MOVE_LEFT) == MOVE_LEFT);
    CHECK(!buttons_poll(&b, 675, MOVE_LEFT));
    CHECK(buttons_poll(&b, 680, MOVE_LEFT) == MOVE_LEFT);
    CHECK(!buttons_poll(&b, 765, MOVE_LEFT));
    CHECK(buttons_poll(&b, 770, MOVE_LEFT) == MOVE_LEFT);
    unsigned both = MOVE_LEFT | MOVE_RIGHT;
    buttons_poll(&b, 775, both);
    CHECK(!buttons_poll(&b, 800, both));
    CHECK(!buttons_poll(&b, 2000, both));
    b = (Buttons){0};
    buttons_poll(&b, UINT32_MAX - 9u, DOWN_PRESS);
    CHECK(buttons_poll(&b, 15, DOWN_PRESS) == DOWN_PRESS);
    buttons_poll(&b, 20, 0);
    CHECK(buttons_poll(&b, 45, 0) == DOWN_RELEASE);
}

static unsigned pins, reads, writes, output;
static bool broken;
static unsigned read_pins(void) { ++reads; return pins; }
static bool pwm(void *context, unsigned hz)
{
    (void)context;
    ++writes;
    output = hz;
    return !broken;
}

static bool fixed(void *context, uint32_t *out)
{
    (void)context;
    *out = 0;
    return true;
}

static App app;
static uint32_t pixels[PIXELS];
static void sample(uint32_t t, unsigned raw)
{
    pins = raw;
    app_step(&app, t, read_pins);
    app_step(&app, t + 25, read_pins);
}

static void save_frame(const char *path)
{
    FILE *file = fopen(path, "wb");
    CHECK(file);
    fprintf(file, "P6\n240 320\n255\n");
    for (int i = 0; i < PIXELS; ++i)
        for (int shift = 16; shift >= 0; shift -= 8)
            fputc((int)((pixels[i] >> shift) & 255u), file);
    CHECK(!fclose(file));
}

static void play_demo(bool dump)
{
    uint32_t seed = HOST_SEED;
    app_init(&app, (RandomSource){host_word, &seed}, pwm, NULL, pixels, NO_FAULT);
    sample(5, USER);
    sample(35, 0);
    const int targets[] = {0,3,6,9};
    uint32_t t = 65;
    for (int i = 0; i < 4; ++i) {
        int dx = targets[i] - app.game.state.active.at.x;
        for (int n = 0; n < abs(dx); ++n) {
            sample(t, dx > 0 ? MOVE_RIGHT : MOVE_LEFT);
            sample(t + 30, 0);
            t += 60;
        }
        if (i == 3 && dump) save_frame("before.ppm");
        sample(t, DROP);
        sample(t + 30, 0);
        t += 60;
    }
    const GameState *s = game_snapshot(&app.game);
    CHECK(s->lines == 1 && s->score == 110 && s->last.removed == 11);
    CHECK(s->board.cell[15][9] == 2 && !s->board.cell[15][10]);
    CHECK(output == 2400 && s->flashing && app.screen.flash);
    if (dump) save_frame("link.ppm");
    sample(t + 120, MOVE_LEFT);
    if (dump) save_frame("after.ppm");
    CHECK(!output && !s->flashing && !app.screen.flash && s->active.at.x == 3);
}

void check_io(bool dump)
{
    play_demo(dump);
    writes = reads = 0;
    Buzzer b = {.write = pwm};
    CHECK(buzzer_update(&b, UINT32_MAX - 19u, LOCK, false) && output);
    CHECK(buzzer_update(&b, 19, SILENT, false) && output);
    CHECK(buzzer_update(&b, 20, SILENT, false) && !output && writes == 2);
    CHECK(buzzer_update(&b, 30, CIRCUIT, false) && output == 2400);
    CHECK(buzzer_update(&b, 31, SILENT, true) && !output);
    CHECK(buzzer_update(&b, 35, END_GAME, false) && output == 440);
    CHECK(buzzer_update(&b, 315, SILENT, false) && !output);
    app_init(&app, (RandomSource){fixed, NULL}, pwm, NULL, pixels, NO_FAULT);
    /* Each poster piece must also have a matching preview color. */
    static const uint32_t colors[SHAPE_COUNT] = {
        0xffff641au, 0xffffca18u, 0xff627ff5u, 0xff32edacu, 0xff47d8ffu,
        0xffc18affu, 0xffff497du, 0xffb2ef48u, 0xffff8752u
    };
    for (int id = 0; id < SHAPE_COUNT; ++id) {
        int area = 0;
        for (int i = 90*SCREEN_W; i < 240*SCREEN_W; ++i)
            if (pixels[i] == colors[id]) ++area;
        CHECK(area >= 200);
    }
    if (dump) save_frame("menu.ppm");
    CHECK(app.screen.frames == 1 && !app_step(&app, 4, read_pins) && !reads);
    sample(5, USER | DROP);
    GameState *s = &app.game.state;
    CHECK(s->mode == PLAYING && !s->locks);
    CHECK(!app_step(&app, 40, read_pins) && app.screen.frames == 2);
    sample(50, 0);
    sample(80, DROP);
    CHECK(s->locks == 1 && output && pixels[263 * SCREEN_W + 71] == 0xffff641au);
    CHECK(pixels[47 * SCREEN_W + 65] == 0xfffffce8u);
    CHECK(pixels[244 * SCREEN_W + 66] == 0xffff641au);
    CHECK(pixels[244 * SCREEN_W + 69] == 0xff030720u);
    CHECK(!s->board.cell[14][4]);
    sample(110, USER);
    CHECK(s->mode == PAUSED && !output);
    if (dump) save_frame("pause.ppm");
    sample(140, 0);
    sample(170, USER);
    CHECK(s->mode == PLAYING);
    sample(200, 0);
    if (dump) {
        GameState preview = *s;
        preview.score = 660;
        preview.best = 8690;
        preview.next = 1;
        preview.lines = 6;
        preview.active = shape_spawn(3);
        preview.active.at.y = 2;
        for (int x = 0; x < COLS; ++x)
            for (int y = 15; y >= ((const int[]){10,12,11,13,16,14,14,12,15,11,12})[x]; --y)
                preview.board.cell[y][x] = (uint8_t)(1 + (x*3 + y*y + x*y) % 4);
        display_draw(&app.screen, &preview);
        save_frame("play.ppm");
    }
    for (uint8_t id = 0; id < SHAPE_COUNT; ++id) {
        GameState example = *s;
        example.active = shape_spawn(id);
        example.next = id;
        example.active.at.y = 2;
        CHECK(display_draw(&app.screen, &example));
        int preview_pixels = 0;
        for (int y = 124; y < 166; ++y)
            for (int x = 183; x < 225; ++x)
                if (pixels[y*SCREEN_W+x] == colors[id]) ++preview_pixels;
        CHECK(preview_pixels > 0);
        Piece p = example.active;
        CHECK(app.screen.cached.cell[2][p.at.x + p.blocks[0].x] == (p.color | 16));
        if (dump && id == 3) save_frame("hook.ppm");
    }
    GameState overlap = *s;
    overlap.active = shape_rotated(shape_spawn(0));
    overlap.active.at.y = 11;
    overlap.score = overlap.best = overlap.lines = UINT32_MAX;
    CHECK(display_draw(&app.screen, &overlap));
    CHECK(app.screen.cached.cell[13][4] == (1 | 16));
    CHECK(app.screen.cached.cell[14][4] == (1 | 32));
    CHECK(!display_draw(&app.screen, &overlap));
    CHECK(display_draw(&app.screen, s));
    CHECK(app.screen.cached.cell[13][4] == 0);
    for (int i = 0; i < 15; ++i) {
        sample(230u + 60u*(unsigned)i, DROP);
        sample(260u + 60u*(unsigned)i, 0);
    }
    CHECK(s->mode == GAME_OVER && output == 440);
    if (dump) save_frame("end.ppm");
    sample(1130, USER | DROP);
    CHECK(s->mode == PLAYING && !s->locks && !output);
    sample(1160, 0);
    sample(1190, DROP);
    sample(1220, USER);
    CHECK(s->mode == PAUSED && s->locks == 1);
    sample(1250, 0);
    sample(1280, DROP);
    sample(1310, DROP);
    CHECK(s->mode == PLAYING && !s->locks && !output);
    sample(1340, 0);
    broken = true;
    sample(1370, DROP);
    CHECK(s->mode == GAME_ERROR && s->fault == PWM_FAULT);
    app_init(&app, (RandomSource){0}, NULL, NULL, pixels, RNG_FAULT);
    CHECK(app.game.state.fault == RNG_FAULT);
}

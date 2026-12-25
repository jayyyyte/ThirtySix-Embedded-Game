#include "game.h"

const GameState *game_snapshot(const Game *g) { return &g->state; }

void game_fail(Game *g, Fault fault)
{
    g->state.mode = GAME_ERROR;
    g->state.fault = fault;
    g->state.flashing = false;
}

void game_init(Game *g, RandomSource source, Fault fault)
{
    *g = (Game){.random = source, .state.mode = BOOT, .state.next = SHAPE_COUNT};
    if (fault) game_fail(g, fault);
    else g->state.mode = MENU;
}

static bool draw_next(Game *g)
{
    GameState *s = &g->state;
    DrawResult draw = draw_shape(g->random, level_for(s->lines), &s->next);
    if (draw != RNG_SUCCESS) {
        game_fail(g, draw == RNG_EXHAUSTED ? DRAW_FAULT : RNG_FAULT);
        return false;
    }
    return true;
}

static void spawn(Game *g)
{
    GameState *s = &g->state;
    if (s->next == SHAPE_COUNT && !draw_next(g)) return;
    s->active = shape_spawn(s->next);
    s->next = SHAPE_COUNT;
    if (!fits(&s->board, &s->active)) s->mode = GAME_OVER;
    else draw_next(g);
}

static void user_action(Game *g, uint32_t now, bool restart)
{
    GameState *s = &g->state;
    if (restart || s->mode == MENU || s->mode == GAME_OVER) {
        *s = (GameState){.best = s->best, .next = SHAPE_COUNT, .mode = PLAYING, .tick = now};
        spawn(g);
    } else if (s->mode == PLAYING || s->mode == PAUSED) {
        s->mode = s->mode == PLAYING ? PAUSED : PLAYING;
        s->down = s->flashing = false;
        s->elapsed = 0;
        s->tick = now;
    }
}

static bool move_piece(GameState *s, int dx, int dy)
{
    Piece next = s->active;
    next.at.x += dx;
    next.at.y += dy;
    if (!fits(&s->board, &next)) return false;
    s->active = next;
    return true;
}

static Effect lock_piece(Game *g)
{
    GameState *s = &g->state;
    const Piece *p = &s->active;
    for (int i = 0; i < p->count; ++i)
        s->board.cell[p->at.y + p->blocks[i].y][p->at.x + p->blocks[i].x] = p->color;
    ++s->locks;
    s->elapsed = 0;
    s->last = resolve(&s->board);
    s->score += s->last.points;
    s->lines += s->last.lines;
    if (s->score > s->best) s->best = s->score;
    s->flashing = s->last.lines > 0;
    s->flash_tick = s->tick;
    spawn(g);
    if (s->mode == GAME_ERROR) return SILENT;
    if (s->mode == GAME_OVER) return END_GAME;
    return s->flashing ? CIRCUIT : LOCK;
}

Effect game_update(Game *g, uint32_t now, unsigned actions)
{
    GameState *s = &g->state;
    bool restart = s->mode == PAUSED && (actions & DROP) && !(actions & USER);
    if ((actions & USER) || restart) {
        user_action(g, now, restart);
        return SILENT;
    }
    if (s->mode != PLAYING) return SILENT;
    uint32_t delta = now - s->tick;
    s->tick = now;
    if (s->flashing && now - s->flash_tick >= 115u) s->flashing = false;
    if (actions & DOWN_PRESS) s->down = true;
    if (actions & DOWN_RELEASE) s->down = false;
    if (actions & DROP) {
        s->active = landing(&s->board, s->active);
        return lock_piece(g);
    }
    int dx = !!(actions & MOVE_RIGHT) - !!(actions & MOVE_LEFT);
    if (dx) move_piece(s, dx, 0);
    if (actions & ROTATE) {
        Piece next = shape_rotated(s->active);
        if (fits(&s->board, &next)) s->active = next;
    }
    uint32_t period = s->down ? SOFT_MS : fall_ms(s->lines);
    if (actions & (DOWN_PRESS | DOWN_RELEASE)) s->elapsed = 0;
    uint32_t cap = MAX_STEPS * period;
    s->elapsed = delta >= cap - s->elapsed ? cap : s->elapsed + delta;
    while (s->elapsed >= period) {
        s->elapsed -= period;
        if (!move_piece(s, 0, 1)) return lock_piece(g);
    }
    return SILENT;
}

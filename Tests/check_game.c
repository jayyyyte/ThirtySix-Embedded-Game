#include "Game/game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); exit(1); \
} } while (0)

typedef struct { uint32_t word, calls; bool fail; } Stream;
static bool read_word(void *context, uint32_t *out)
{
    Stream *s = context;
    ++s->calls;
    *out = s->word;
    return !s->fail;
}

static bool reject_once(void *context, uint32_t *out)
{
    unsigned *calls = context;
    *out = (*calls)++ == 0 ? UINT32_MAX : UINT32_MAX - 16u;
    return true;
}

static Game started(Stream *stream, uint32_t tick)
{
    Game g;
    game_init(&g, (RandomSource){read_word, stream}, NO_FAULT);
    CHECK(game_snapshot(&g)->mode == MENU && stream->calls == 0);
    game_update(&g, tick, USER);
    CHECK(g.state.mode == PLAYING && stream->calls == 2);
    return g;
}

static void rotations(void)
{
    const int counts[] = {3,3,4,5,5,5,5,5,5};
    for (unsigned i = 0; i < SHAPE_COUNT; ++i) {
        Stream stream = {.word = i < 3 ? i : i < 6 ? i + 27 : i + 45};
        Game g = started(&stream, 0);
        Piece p = g.state.active;
        CHECK(p.color == i+1 && p.at.x == 4 && p.at.y == 0 && p.count == counts[i]);
        for (int j = 0; j < 4; ++j) game_update(&g, 0, ROTATE);
        CHECK(g.state.active.count == p.count && g.state.active.color == p.color);
        for (int k = 0; k < p.count; ++k)
            CHECK(g.state.active.blocks[k].x == p.blocks[k].x &&
                  g.state.active.blocks[k].y == p.blocks[k].y);
    }
    Stream stream = {0};
    Game g = started(&stream, 0);
    GameState *s = &g.state;
    s->board.cell[2][4] = 1;
    game_update(&g, 0, ROTATE);
    CHECK(s->active.blocks[2].x == 2);
    s->board.cell[2][4] = 0;
    game_update(&g, 0, ROTATE);
    CHECK(s->active.blocks[2].y == 2);
    for (int i = 0; i < 9; ++i) game_update(&g, 0, MOVE_RIGHT);
    game_update(&g, 0, ROTATE);
    CHECK(s->active.at.x == 10 && s->active.blocks[2].y == 2);
    s->board.cell[0][9] = 1;
    game_update(&g, 0, MOVE_LEFT);
    CHECK(s->active.at.x == 10);
}

static void gravity(void)
{
    Stream stream = {0};
    Game g = started(&stream, 0);
    GameState *s = &g.state;
    game_update(&g, 749, 0);
    CHECK(!s->active.at.y);
    game_update(&g, 750, 0);
    game_update(&g, 750, DOWN_PRESS);
    game_update(&g, 814, 0);
    CHECK(s->active.at.y == 1);
    game_update(&g, 815, 0);
    CHECK(s->active.at.y == 2);
    game_update(&g, 815, DOWN_RELEASE);
    game_update(&g, 12000, 0);
    CHECK(s->active.at.y == 2 + MAX_STEPS);
    s->active.at.y = 14;
    CHECK(game_update(&g, 13000, DROP | MOVE_LEFT | ROTATE) == LOCK);
    CHECK(s->locks == 1 && s->board.cell[15][5] && !s->active.at.y);
    s->active.at.y = 14;
    game_update(&g, 13001, DROP);
    CHECK(s->locks == 2 && stream.calls == 4 && s->board.cell[14][4]);
    s->active.at.y = 13;
    CHECK(game_update(&g, 13751, 0) == LOCK && s->locks == 3 && !s->elapsed);
}

static void lines(void)
{
    Board b = {0};
    for (int x = 0; x <= 5; ++x) b.cell[15][x] = 1;
    for (int x = 6; x < COLS; ++x) b.cell[14][x] = 2;
    Board copy = b;
    CHECK(resolve(&b).removed == 0 && !memcmp(&b, &copy, sizeof b));
    b.cell[14][5] = 2;
    copy = b;
    CHECK(!resolve(&b).removed && !memcmp(&b, &copy, sizeof b));

    /* A complete row touches both a stack and a suspended cell. */
    memset(b.cell[15], 1, COLS);
    b.cell[13][7] = 3;
    b.cell[10][7] = 4;
    copy = b;
    Resolution r = resolve(&b);
    CHECK(r.lines == 1 && r.points == 110 && r.removed == COLS);
    CHECK(!memcmp(b.cell[1], copy.cell[0], (ROWS - 1) * COLS));
    CHECK(r.flash.cell[15][7] && !r.flash.cell[14][7]);

    b = (Board){0};
    memset(b.cell[2], 1, COLS);
    memset(b.cell[8], 1, COLS);
    b.cell[0][3] = 2;
    b.cell[4][3] = 3;
    b.cell[9][3] = 4;
    r = resolve(&b);
    CHECK(r.points == 220 && r.lines == 2);
    CHECK(!b.cell[0][3] && b.cell[2][3] == 2 && b.cell[5][3] == 3 && b.cell[9][3] == 4);
    memset(&b, 1, sizeof b);
    r = resolve(&b);
    Board empty = {0};
    CHECK(r.points == 1760 && r.lines == ROWS && !memcmp(&b, &empty, sizeof b));
    CHECK(level_for(2) == 1 && level_for(3) == 2 && fall_ms(3) == 700);
    CHECK(fall_ms(36) == 150 && fall_ms(UINT32_MAX) == 150);
    Stream stream = {0};
    Game g = started(&stream, 0);
    memset(g.state.board.cell[15], 2, COLS);
    g.state.board.cell[15][4] = g.state.board.cell[15][5] = g.state.board.cell[15][6] = 0;
    CHECK(game_update(&g, 1, DROP) == CIRCUIT);
    CHECK(g.state.score == 110 && g.state.lines == 1 && g.state.flashing);
    game_update(&g, 116, 0);
    CHECK(!g.state.flashing && g.state.best == 110);
}

static void states(void)
{
    Stream stream = {0};
    Game g = started(&stream, 0);
    GameState *s = &g.state;
    game_update(&g, 700, 0);
    game_update(&g, 701, USER);
    game_update(&g, 500000, ROTATE | MOVE_LEFT);
    CHECK(s->mode == PAUSED && !s->locks && s->active.at.x == 4);
    game_update(&g, 500001, USER);
    game_update(&g, 500750, 0);
    CHECK(!s->active.at.y);
    game_update(&g, 500751, 0);
    CHECK(s->active.at.y == 1);
    Game paused = g;
    stream.word = 30;
    game_update(&paused, 500752, DROP);
    CHECK(paused.state.next == 3);
    stream.word = 1;
    game_update(&paused, 500753, DROP);
    CHECK(paused.state.active.color == shape_spawn(3).color && paused.state.next == 1);
    paused = g;
    paused.state.score = paused.state.best = 110;
    game_update(&paused, 500752, USER);
    game_update(&paused, 500753, DROP);
    CHECK(paused.state.mode == PLAYING && paused.state.best == 110);
    CHECK(!paused.state.score && !paused.state.active.at.y && !paused.state.locks);
    s->board.cell[0][4] = 3;
    s->score = s->best = 120;
    s->lines = 1;
    CHECK(game_update(&g, 500752, DROP | DOWN_PRESS) == END_GAME);
    CHECK(s->mode == GAME_OVER);
    game_update(&g, 500753, USER | DROP);
    Board empty = {0};
    CHECK(s->mode == PLAYING && !s->down && !s->score && !s->locks && !s->lines);
    CHECK(!memcmp(&s->board, &empty, sizeof empty) && s->best == 120);
}

void check_buttons(void);
void check_io(bool dump);

static void distribution(void)
{
    const uint32_t levels[] = {1, 3, 4, 6, 7, UINT32_MAX};
    const unsigned expected[][3] = {{10,7,3}, {7,9,4}, {5,9,6}};
    Stream stream = {0};
    for (unsigned i = 0; i < 6; ++i) {
        unsigned counts[SHAPE_COUNT] = {0};
        for (stream.word = 0; stream.word < 60; ++stream.word) {
            uint8_t id;
            CHECK(draw_shape((RandomSource){read_word, &stream}, levels[i], &id) == RNG_SUCCESS);
            CHECK(id < SHAPE_COUNT);
            ++counts[id];
        }
        for (int j = 0; j < SHAPE_COUNT; ++j)
            CHECK(counts[j] == expected[i/2][j/3]);
    }
    for (unsigned boundary = 9; boundary <= 18; boundary += 9) {
        stream = (Stream){0};
        Game g = started(&stream, 0);
        g.state.lines = boundary - 1;
        memset(g.state.board.cell[15], 1, COLS);
        memset(&g.state.board.cell[15][4], 0, 3);
        stream.word = boundary == 9 ? 21 : 42;
        CHECK(game_update(&g, 1, DROP) == CIRCUIT);
        CHECK(g.state.lines == boundary && g.state.active.color == 1);
        CHECK(g.state.next == (boundary == 9 ? 3 : 6));
        game_update(&g, 2, USER);
        stream.word = 21;
        game_update(&g, 3, DROP);
        CHECK(!g.state.lines && g.state.active.color == 1 && g.state.next == 0);
    }
}

static void faults(void)
{
    distribution();
    check_buttons();
    unsigned calls = 0;
    uint8_t index = 0;
    CHECK(draw_shape((RandomSource){reject_once, &calls}, 1, &index) == RNG_SUCCESS);
    CHECK(calls == 2 && index == 8);
    Stream stream = {0};
    Game g = started(&stream, UINT32_MAX - 499u);
    game_update(&g, 250, 0);
    CHECK(g.state.active.at.y == 1);
    stream.fail = true;
    game_update(&g, 251, DROP);
    CHECK(g.state.mode == GAME_ERROR && g.state.fault == RNG_FAULT && stream.calls == 3);
    stream = (Stream){.word = UINT32_MAX};
    game_init(&g, (RandomSource){read_word, &stream}, NO_FAULT);
    game_update(&g, 0, USER);
    CHECK(g.state.fault == DRAW_FAULT && stream.calls == MAX_DRAWS);
    game_init(&g, (RandomSource){0}, SDRAM_FAULT);
    CHECK(g.state.mode == GAME_ERROR && g.state.fault == SDRAM_FAULT);
}

static void simulation(void)
{
    Stream stream = {0};
    uint32_t seed = 36, tick = UINT32_MAX - 5000u;
    Game g = started(&stream, tick);
    unsigned total = 0, restarts = 0;
    const unsigned keys[] = {0,MOVE_LEFT,MOVE_RIGHT,ROTATE,DROP,DOWN_PRESS,DOWN_RELEASE,0};
    for (int n = 0; n < 50000; ++n) {
        seed = seed * 1664525u + 1013904223u;
        stream.word = seed;
        unsigned input = keys[seed >> 29];
        if (g.state.mode == GAME_OVER) {
            input = USER;
            ++restarts;
        }
        tick += seed % 201u;
        if (game_update(&g, tick, input) != SILENT) ++total;
        const GameState *s = game_snapshot(&g);
        CHECK(s->mode == GAME_OVER || (s->mode == PLAYING && fits(&s->board, &s->active)));
        CHECK(s->last.lines <= ROWS && s->last.removed <= CELLS);
        for (int y = 0; y < ROWS; ++y)
            for (int x = 0; x < COLS; ++x) CHECK(s->board.cell[y][x] <= SHAPE_COUNT);
    }
    CHECK(total > 1000 && restarts > 10);
    printf("50000 steps, %u locks, %u restarts\n", total, restarts);
}

int main(int argc, char **argv)
{
    void (*tests[])(void) = {rotations, gravity, lines, states, faults, simulation};
    if (argc >= 2 && !strcmp(argv[1], "IO")) {
        check_io(argc == 3 && !strcmp(argv[2], "--dump"));
        return 0;
    }
    if (argc != 2 || strlen(argv[1]) != 3 || strncmp(argv[1], "T0", 2)) return 2;
    int i = argv[1][2] - '1';
    if (i < 0 || i >= 6) return 2;
    tests[i]();
    puts("PASS");
    return 0;
}

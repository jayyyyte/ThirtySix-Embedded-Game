#pragma once
#include "Services/random.h"

enum { COLS = 11, ROWS = 16, CELLS = COLS * ROWS, MAX_BLOCKS = 5,
       SOFT_MS = 65, MAX_STEPS = 4 };

typedef struct { uint8_t cell[ROWS][COLS]; } Board;
typedef struct { int x, y; } CellPoint;
typedef struct {
    CellPoint at, blocks[MAX_BLOCKS];
    int count;
    uint8_t color;
} Piece;

Piece shape_spawn(uint8_t index);
Piece shape_rotated(Piece piece);
Piece landing(const Board *board, Piece piece);
bool fits(const Board *board, const Piece *piece);

typedef struct {
    uint32_t points, lines, removed;
    Board flash; /* Full rows before compaction, in screen coordinates. */
} Resolution;
Resolution resolve(Board *board);
uint32_t level_for(uint32_t lines);
uint32_t fall_ms(uint32_t lines);

typedef enum { BOOT, MENU, PLAYING, PAUSED, GAME_OVER, GAME_ERROR } Mode;
typedef enum { NO_FAULT, CLOCK_FAULT, LCD_FAULT, SDRAM_FAULT, PWM_FAULT,
               RNG_FAULT, DRAW_FAULT } Fault;
typedef enum {
    MOVE_LEFT = 1, MOVE_RIGHT = 2, ROTATE = 4, DOWN_PRESS = 8,
    DOWN_RELEASE = 16, DROP = 32, USER = 64
} Action;
typedef enum { SILENT, LOCK, CIRCUIT, END_GAME } Effect;

typedef struct {
    Mode mode;
    Fault fault;
    Board board;
    Piece active;
    uint8_t next; /* Shape index, or SHAPE_COUNT before the first draw. */
    uint32_t score, best, lines, locks;
    uint32_t tick, elapsed, flash_tick;
    bool down, flashing;
    Resolution last;
} GameState;
typedef struct { GameState state; RandomSource random; } Game;

void game_init(Game *game, RandomSource source, Fault fault);
void game_fail(Game *game, Fault fault);
Effect game_update(Game *game, uint32_t now, unsigned actions);
const GameState *game_snapshot(const Game *game);

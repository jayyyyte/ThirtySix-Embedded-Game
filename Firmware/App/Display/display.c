#include "display.h"
#include <string.h>
#include <stdlib.h>

#define BG     0xff030720u
#define GRID   0xff192d61u
#define ORANGE 0xffff641au
#define MINT   0xff32edacu
#define GOLD   0xffffca18u
#define BLUE   0xff627ff5u
#define WHITE  0xfffffce8u
#define EDGE   0xff7394dbu

enum { X0 = 8, Y0 = 46, CELL = 14, SIDE = 204, ACTIVE = 16, GHOST = 32, FLASH = SHAPE_COUNT + 1 };
static const uint32_t palette[] = {
    BG, ORANGE, GOLD, BLUE, MINT, 0xff47d8ffu, 0xffc18affu,
    0xffff497du, 0xffb2ef48u, 0xffff8752u, WHITE
};

/* Five columns, least significant bit at the top. */
static const uint8_t font[][5] = {
    {62,65,65,65,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
    {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
    {54,73,73,73,54},{6,73,73,41,30},
    {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
    {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
    {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
    {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
    {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
    {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
    {3,4,120,4,3},{97,81,73,69,67}
};

static void rect(Display *d, int x, int y, int w, int h, uint32_t color)
{
    for (int row = y; row < y + h; ++row)
        for (int col = x; col < x + w; ++col)
            d->pixels[row * SCREEN_W + col] = color;
}

#ifdef _WIN32
#define MAIN_KEY "ENTER"
#define DROP_KEY "SPACE"
#else
#define MAIN_KEY "USER"
#define DROP_KEY "DROP"
#endif

/* Negative sizes select the slanted arcade lettering. */
static void label(Display *d, int center, int y, int size, const char *str, uint32_t color)
{
    int scale = size < 0 ? -size : size;
    int x = center - ((int)strlen(str) * 6 - 1) * scale / 2;
    for (; *str; ++str, x += scale * 6) {
        if (*str == ' ') continue;
        int id = *str >= 'A' ? *str - 'A' + 10 : *str - '0';
        for (int j = 0; j < 7; ++j) {
            int shift = size < 0 ? (3 - j) * scale / 3 : 0;
            for (int i = 0; i < 5; ++i)
                if ((font[id][i] >> j) & 1)
                    rect(d, x + scale*i + shift, y + scale*j, scale + scale/2, scale, color);
        }
    }
}

static void number(Display *d, int cx, int y, int digits, uint32_t value)
{
    char buf[11];
    char *p = buf + 10;
    *p = 0;
    do {
        *--p = (char)('0' + value % 10u);
        value /= 10u;
    } while (value || p > buf + 10 - digits);
    int scale = strlen(p) <= 5 ? 2 : 1;
    label(d, cx, y + (2 - scale)*3, scale, p, WHITE);
}

static void stripes(Display *d, int x, int y, uint32_t color)
{
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 7; ++j)
            rect(d, x + 7*i + 6-j, y + 2*j, 4, 2, color);
}

static void frame(Display *d, int x, int y, int w, int h, uint32_t edge)
{
    for (int i = 0; i < 2; ++i) {
        int top = y + i*(h-2), left = x + i*(w-2);
        rect(d, x+10, top, w-20, 2, edge);
        rect(d, left, y+10, 2, h-20, edge);
        for (int j = 0; j < 2; ++j) {
            rect(d, x+j*(w-8), top, 8, 2, WHITE);
            rect(d, left, y+j*(h-8), 2, 8, WHITE);
        }
    }
}

/* Draw the same cut-corner jewel at preview, board and poster sizes. */
static void block(Display *d, int x, int y, int n, uint32_t color)
{
    int lip = n >= 16 ? 3 : 2;
    int cut = n >= 16 ? 2 : 1;
    uint32_t half = (color & 0x00fefefeu) >> 1;
    uint32_t light = 0xff000000u | (half + 0x007f7f7fu);
    uint32_t shade = 0xff000000u | (half + ((color & 0x00fcfcfcu) >> 2));
    rect(d, x+cut, y, n-2*cut, n, 0xff000000u | half);
    rect(d, x, y+cut, n, n-2*cut, shade);
    rect(d, x+cut, y, n-2*cut, lip, light);
    rect(d, x, y+cut, cut, n-2*cut-lip, light);
    rect(d, x+cut, y+lip, n-2*cut, n-2*lip, color);
    rect(d, x+lip, y+lip+1, cut+1, cut+1, WHITE);
    if (n >= 13) {
        rect(d, x+lip+cut+2, y+lip+1, cut, 1, light);
        rect(d, x+n-2*lip, y+n-lip-1, lip, 1, shade);
    }
}

static void miniature(Display *d, int cx, int cy, uint8_t id, int size)
{
    Piece p = shape_spawn(id);
    int w = 0, h = 0;
    for (int i = 0; i < p.count; ++i) {
        if (p.blocks[i].x >= w) w = p.blocks[i].x + 1;
        if (p.blocks[i].y >= h) h = p.blocks[i].y + 1;
    }
    for (int i = 0; i < p.count; ++i)
        block(d, cx - w*size/2 + p.blocks[i].x*size,
              cy - h*size/2 + p.blocks[i].y*size, size-1, palette[p.color]);
}

static void tile(Display *d, int x, int y, int code)
{
    uint32_t color = palette[code & 15];
    rect(d, x+1, y+1, CELL-1, CELL-1, BG);
    if (code & GHOST) {
        for (int side = 2; side <= 12; side += 10)
            for (int k = 2; k <= 10; k += 4) {
                rect(d, x+side, y+k, 1, 3, color);
                rect(d, x+k, y+side, 3, 1, color);
            }
    } else if (code & ACTIVE) {
        rect(d, x+1, y+1, 13, 13, WHITE);
        block(d, x+2, y+2, 11, color);
    } else if (code) block(d, x+1, y+1, 13, color);
}

/* Seven-bit scanlines for the custom DROP 36 wordmark. */
static void logo(Display *d, int cx, int y, int sx, int sy)
{
    static const uint8_t glyph[6][9] = {
        {124,126,103,99,99,99,103,126,124},
        {126,127,99,99,126,124,110,103,99},
        {62,127,99,99,99,99,99,127,62},
        {126,127,99,99,127,126,96,96,96},
        {126,127,3,3,62,3,3,127,126},
        {62,126,96,96,126,127,99,127,62}
    };
    static const uint32_t ink[2][9] = {
        {WHITE,WHITE,WHITE,WHITE,WHITE,0xffceeaffu,0xffa4d6ffu,0xff82baffu,0xff6994ffu},
        {0xffffef85u,GOLD,GOLD,0xffffab20u,0xffff9120u,ORANGE,ORANGE,0xffff4850u,0xffff3874u}
    };
    for (int layer = 1; layer >= 0; --layer) {
        for (int i = 0; i < 6; ++i) {
            int left = cx - 49*sx/2 + (8*i + (i >= 4 ? 2 : 0))*sx;
            for (int row = 0; row < 9; ++row) {
                int lean = (4-row)*sx/3;
                uint32_t color = layer ? (i < 4 ? 0xff303199u : 0xff9f185du) : ink[i >= 4][row];
                for (int col = 0; col < 7; ++col)
                    if (glyph[i][row] & (64 >> col))
                        rect(d, left+col*sx+lean, y+row*sy+layer*sy, sx, sy, color);
            }
        }
    }
}

static void sky(Display *d)
{
    /* Perspective floor and fixed stars cost no work while the menu is idle. */
    for (int y = 0; y < 100; ++y) {
        for (int ray = -10; ray <= 10; ++ray) {
            int x = 120 + ray*(12 + y/2);
            if (x >= 0 && x < SCREEN_W) rect(d, x, 220+y, 1, 1, GRID);
        }
    }
    for (int y = 220, step = 4; y < SCREEN_H; y += step, step += 4)
        rect(d, 0, y, SCREEN_W, 1, GRID);
    for (int i = 0; i < 72; ++i)
        rect(d, (i*89+5)%238, (i*i*11+31*i+7)%218, 1, 1, i%3 ? GRID : EDGE);
    static const uint8_t stars[][2] = {
        {17,24},{216,17},{33,98},{141,104},{16,198},{184,165},{225,221},{79,150}
    };
    for (unsigned i = 0; i < sizeof stars / sizeof stars[0]; ++i) {
        int x = stars[i][0], y = stars[i][1];
        rect(d, x-3, y, 7, 1, i%2 ? GOLD : MINT);
        rect(d, x, y-4, 1, 9, i%2 ? GOLD : MINT);
        rect(d, x-1, y-1, 3, 3, WHITE);
    }
}

static void start_button(Display *d)
{
    for (int shadow = 1; shadow >= 0; --shadow) {
        int y = 255 + shadow*5;
        uint32_t color = shadow ? 0xff008e88u : MINT;
        rect(d, 33, y, 174, 38, color);
        rect(d, 29, y+4, 182, 30, color);
        rect(d, 26, y+8, 188, 22, color);
    }
    rect(d, 35, 255, 170, 2, 0xffc7ffeau);
    rect(d, 39, 264, 47, 21, BG);
    rect(d, 41, 283, 43, 2, 0xff008e88u);
    label(d, 62, 270, 1, MAIN_KEY, WHITE);
    label(d, 131, 267, -2, "START", BG);
    for (int i = 0; i < 7; ++i)
        rect(d, 180, 267+i*2, 3*(4-abs(3-i)), 2, BG);
}

static void menu(Display *d)
{
    sky(d);
    stripes(d, 51, 11, ORANGE);
    label(d, 120, 15, 1, "THIRTY SIX", WHITE);
    stripes(d, 165, 11, ORANGE);
    logo(d, 120, 35, 4, 5);

    /* Motion trails behind the falling Cross. */
    rect(d, 112, 93, 2, 32, 0xff9f185du);
    rect(d, 120, 102, 2, 19, 0xffff497du);
    rect(d, 129, 98, 2, 23, 0xff9f185du);
    static const uint8_t poster[SHAPE_COUNT][3] = {
        {90,223,16}, {169,125,14}, {67,112,16},
        {22,140,15}, {213,113,14}, {67,187,16},
        {120,155,24}, {151,214,16}, {211,187,15}
    };
    for (uint8_t id = 0; id < SHAPE_COUNT; ++id)
        miniature(d, poster[id][0], poster[id][1], id, poster[id][2]);
    start_button(d);
}

static void layout(Display *d)
{
    stripes(d, 7, 13, ORANGE);
    logo(d, 94, 10, 2, 2);
    for (int y = 0; y <= ROWS; ++y)
        rect(d, X0, Y0+y*CELL, COLS*CELL+1, 1, GRID);
    for (int x = 0; x <= COLS; ++x)
        rect(d, X0+x*CELL, Y0, 1, ROWS*CELL+1, GRID);
    label(d, SIDE, 46, 2, "SCORE", ORANGE);
    label(d, SIDE, 107, 2, "NEXT", ORANGE);
    label(d, SIDE, 181, 2, "BEST", ORANGE);
    label(d, SIDE, 237, 2, "LEVEL", ORANGE);
    rect(d, 175, 93, 59, 1, EDGE);
    rect(d, 175, 168, 59, 1, EDGE);
    rect(d, 175, 225, 59, 1, EDGE);
    rect(d, 8, 288, 224, 1, GRID);
    label(d, 120, 300, 1, MAIN_KEY " TO PAUSE", WHITE);
}

static void stats(Display *d, const GameState *s)
{
    rect(d, 174, 68, 61, 14, BG);
    rect(d, 174, 201, 61, 14, BG);
    rect(d, 174, 257, 61, 14, BG);
    number(d, SIDE, 68, 5, s->score);
    number(d, SIDE, 201, 5, s->best);
    number(d, SIDE, 257, 2, level_for(s->lines));
    rect(d, 181, 8, 59, 24, BG);
    label(d, 210, 9, 1, "LINES", MINT);
    number(d, 210, 18, 2, s->lines);
    d->score = s->score;
    d->best = s->best;
    d->lines = s->lines;
}

static void overlay(Display *d, const GameState *s)
{
    static const char *const faults[] = {"UNKNOWN","CLOCK","LCD","SDRAM","PWM","RNG READ","RNG RETRY"};
    bool pause = s->mode == PAUSED;
    uint32_t accent = pause ? GOLD : ORANGE;
    for (int x = 8; x < SCREEN_W; x += 14)
        rect(d, x, 0, 1, SCREEN_H, GRID);
    for (int y = 6; y < SCREEN_H; y += 14)
        rect(d, 0, y, SCREEN_W, 1, GRID);
    rect(d, 0, 15, SCREEN_W, 38, BG);
    logo(d, 120, 19, 3, 3);
    rect(d, 0, 259, SCREEN_W, 47, BG);
    label(d, 66, 279, 1, "LINES", MINT);
    number(d, 128, 275, 2, s->lines);
    if (pause) label(d, 120, 294, 1, DROP_KEY " TO RESTART", GOLD);
    for (int i = 0; i < 3; ++i)
        rect(d, 176+7*i, 284-i*5, 5, 5+i*5, MINT);
    rect(d, 13, 80, 214, 160, BG);
    frame(d, 16, 83, 208, 154, accent);

    if (s->mode == GAME_ERROR) {
        label(d, 120, 109, -3, "ERROR", accent);
        label(d, 120, 151, 2, faults[s->fault], WHITE);
        label(d, 120, 200, 1, "CHECK AND RESET", MINT);
        return;
    }
    label(d, 120, 104, -3, pause ? "PAUSED" : "GAME OVER", accent);
    if (pause) {
        rect(d, 109, 141, 7, 21, GOLD);
        rect(d, 124, 141, 7, 21, GOLD);

    } else {
        label(d, 74, 141, 1, "SCORE", MINT);
        label(d, 166, 141, 1, "BEST", MINT);
        number(d, 74, 155, 5, s->score);
        number(d, 166, 155, 5, s->best);
    }
    rect(d, 27, 187, 186, 32, MINT);
    label(d, 120, 196, 2, pause ? MAIN_KEY " RESUME" : MAIN_KEY " RESTART", BG);
}

static void paint_piece(Board *frame, Piece p, uint8_t flag)
{
    for (int i = 0; i < p.count; ++i)
        frame->cell[p.at.y+p.blocks[i].y][p.at.x+p.blocks[i].x] = p.color | flag;
}

bool display_draw(Display *d, const GameState *s)
{
    bool reset = d->mode != s->mode;
    if (!reset && s->mode != PLAYING) return false;
    bool dirty = reset;
    if (reset) {
        d->mode = s->mode;
        rect(d, 0, 0, SCREEN_W, SCREEN_H, BG);
        if (s->mode != PLAYING) {
            if (s->mode == MENU) menu(d);
            else overlay(d, s);
            d->flash = false;
            ++d->frames;
            return true;
        }
        layout(d);
    }
    if (reset || d->score != s->score || d->lines != s->lines || d->best != s->best) {
        stats(d, s);
        dirty = true;
    }
    if (reset || d->next != s->next) {
        rect(d, 183, 124, 42, 42, BG);
        if (s->next < SHAPE_COUNT) miniature(d, SIDE, 145, s->next, 10);
        d->next = s->next;
        dirty = true;
    }
    if (reset || d->flash != s->flashing) {
        frame(d, X0-4, Y0-4, COLS*CELL+9, ROWS*CELL+9, s->flashing ? WHITE : EDGE);
        d->flash = s->flashing;
        dirty = true;
    }
    Board cells = s->board;
    paint_piece(&cells, landing(&s->board, s->active), GHOST);
    paint_piece(&cells, s->active, ACTIVE);
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            if (s->flashing && s->last.flash.cell[y][x]) cells.cell[y][x] = FLASH;
            if (!reset && cells.cell[y][x] == d->cached.cell[y][x]) continue;
            tile(d, X0 + CELL*x, Y0 + CELL*y, cells.cell[y][x]);
            dirty = true;
        }
    }
    d->cached = cells;
    if (dirty) ++d->frames;
    return dirty;
}

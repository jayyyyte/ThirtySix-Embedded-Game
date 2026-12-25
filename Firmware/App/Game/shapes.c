#include "game.h"

static const Piece shapes[SHAPE_COUNT] = {
    /* Basic */
    { {0,0}, {{0,0},{1,0},{2,0}},             3, 1 }, /* Beam */
    { {0,0}, {{0,0},{0,1},{1,1}},             3, 2 }, /* Corner */
    { {0,0}, {{0,0},{1,0},{0,1},{1,1}},       4, 3 }, /* Core */
    /* Standard */
    { {0,0}, {{0,0},{0,1},{0,2},{0,3},{1,3}}, 5, 4 }, /* Hook */
    { {0,0}, {{0,0},{1,0},{2,0},{1,1},{1,2}}, 5, 5 }, /* Fork */
    { {0,0}, {{0,0},{0,1},{1,1},{1,2},{2,2}}, 5, 6 }, /* Wave */
    /* Advanced */
    { {0,0}, {{1,0},{0,1},{1,1},{2,1},{1,2}}, 5, 7 }, /* Cross */
    { {0,0}, {{0,0},{2,0},{0,1},{1,1},{2,1}}, 5, 8 }, /* Gate */
    { {0,0}, {{0,0},{1,0},{1,1},{1,2},{2,2}}, 5, 9 }  /* Bolt */
};

Piece shape_spawn(uint8_t index)
{
    Piece p = shapes[index];
    int width = 0;
    for (int i = 0; i < p.count; ++i)
        if (p.blocks[i].x >= width) width = p.blocks[i].x + 1;
    p.at.x = (COLS - width) / 2;
    return p;
}

Piece shape_rotated(Piece p)
{
    int min_x = ROWS, min_y = COLS;
    for (int i = 0; i < p.count; ++i) {
        CellPoint a = p.blocks[i];
        p.blocks[i] = (CellPoint){-a.y, a.x};
        if (-a.y < min_x) min_x = -a.y;
        if (a.x < min_y) min_y = a.x;
    }
    for (int i = 0; i < p.count; ++i) {
        p.blocks[i].x -= min_x;
        p.blocks[i].y -= min_y;
    }
    return p;
}

Piece landing(const Board *board, Piece piece)
{
    if (!piece.count) return piece;
    do { ++piece.at.y; } while (fits(board, &piece));
    --piece.at.y;
    return piece;
}

bool fits(const Board *board, const Piece *p)
{
    for (int i = 0; i < p->count; ++i) {
        int x = p->at.x + p->blocks[i].x, y = p->at.y + p->blocks[i].y;
        if (x < 0 || y < 0 || x >= COLS || y >= ROWS || board->cell[y][x])
            return false;
    }
    return true;
}

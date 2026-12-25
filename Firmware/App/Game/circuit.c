#include "game.h"
#include <string.h>

Resolution resolve(Board *board)
{
    Resolution r = {0};
    int dest = ROWS;
    for (int y = ROWS - 1; y >= 0; --y) {
        const uint8_t *row = board->cell[y];
        if (!memchr(row, 0, COLS)) {
            memcpy(r.flash.cell[y], row, COLS);
            ++r.lines;
        } else {
            /* Move whole rows so gaps survive the clear. */
            --dest;
            if (dest != y) memcpy(board->cell[dest], row, COLS);
        }
    }
    memset(board->cell, 0, (size_t)dest * sizeof board->cell[0]);
    r.removed = r.lines * COLS;
    r.points = 10u * r.removed;
    return r;
}

uint32_t level_for(uint32_t lines) { return 1u + lines / 3u; }

uint32_t fall_ms(uint32_t lines)
{
    uint32_t rank = level_for(lines) - 1u;
    return rank >= 12u ? 150u : 750u - 50u * rank;
}

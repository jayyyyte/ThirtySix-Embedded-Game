#include "buttons.h"

void buttons_flush(Buttons *b)
{
    b->blocked = b->raw | b->stable;
    b->direction = 0;
}

unsigned buttons_poll(Buttons *b, uint32_t now, unsigned pins)
{
    static const unsigned keys[] = {MOVE_LEFT,MOVE_RIGHT,ROTATE,DOWN_PRESS,DROP,USER};
    if (now - b->sample < SAMPLE_MS) return 0;
    b->sample = now;
    unsigned old = b->stable;
    for (int i = 0; i < 6; ++i) {
        unsigned key = keys[i];
        if ((pins ^ b->raw) & key) b->changed[i] = now;
        if (now - b->changed[i] < DEBOUNCE_MS) continue;
        if (pins & key) b->stable |= key;
        else {
            b->stable &= ~key;
            b->blocked &= ~key;
        }
    }
    b->raw = pins;
    unsigned held = b->stable & ~b->blocked;
    unsigned out = held & ~old & (ROTATE | DROP | USER | DOWN_PRESS);
    if ((old & DOWN_PRESS) && !(b->stable & DOWN_PRESS)) out |= DOWN_RELEASE;
    unsigned dir = held & (MOVE_LEFT | MOVE_RIGHT);
    if (dir == (MOVE_LEFT | MOVE_RIGHT)) dir = 0;
    if (dir != b->direction) {
        b->direction = dir;
        b->repeated = now;
        b->repeating = false;
        out |= dir;
    } else if (dir && now - b->repeated >= (b->repeating ? REPEAT : FIRST_REPEAT)) {
        b->repeated = now;
        b->repeating = true;
        out |= dir;
    }
    return out;
}

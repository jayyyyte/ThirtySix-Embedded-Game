#include "buzzer.h"

bool buzzer_update(Buzzer *b, uint32_t now, Effect effect, bool stop)
{
    static const struct { unsigned hz, ms; } pulse[] = {
        [SILENT] = {0,0}, [LOCK] = {1050,40},
        [CIRCUIT] = {2400,125}, [END_GAME] = {440,280}
    };
    if (stop || (b->duration && now - b->began >= b->duration)) {
        b->duration = 0;
        if (!b->write(b->context, 0)) return false;
    }
    if (stop || effect == SILENT) return true;
    b->began = now;
    b->duration = pulse[effect].ms;
    if (b->write(b->context, pulse[effect].hz)) return true;
    b->duration = 0;
    b->write(b->context, 0);
    return false;
}

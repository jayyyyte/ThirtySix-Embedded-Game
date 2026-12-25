#include "random.h"

DrawResult draw_shape(RandomSource source, uint32_t level, uint8_t *index)
{
    /* 60 equal slots allow 5% increments split evenly among three pieces. */
    enum { SLOTS = 60 };
    static const uint8_t cutoffs[][2] = {
        {30, 51}, /* 50 / 35 / 15 */
        {21, 48}, /* 35 / 45 / 20 */
        {15, 42}  /* 25 / 45 / 30 */
    };
    const uint8_t *band = cutoffs[level < 4 ? 0 : level < 7 ? 1 : 2];
    const uint32_t limit = UINT32_MAX - UINT32_MAX % SLOTS;
    for (int i = 0; i < MAX_DRAWS; ++i) {
        uint32_t word;
        if (!source.read || !source.read(source.context, &word))
            return RNG_READ_FAILED;
        if (word < limit) {
            unsigned slot = word % SLOTS;
            unsigned first = slot < band[0] ? 0u : slot < band[1] ? 3u : 6u;
            *index = (uint8_t)(first + slot % 3u);
            return RNG_SUCCESS;
        }
    }
    return RNG_EXHAUSTED;
}

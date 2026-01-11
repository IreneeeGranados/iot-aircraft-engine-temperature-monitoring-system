#include "random_offset.h"
#include <zephyr/random/random.h>

int32_t random_offset_mdegC(int32_t max_offset_mdegC)
{
    if (max_offset_mdegC <= 0) {
        return 0;
    }

    /* Get 32-bit random number */
    uint32_t r = sys_rand32_get();

    /* Map to range [-max_offset, +max_offset] */
    int32_t range = 2 * max_offset_mdegC + 1;
    int32_t offset = (int32_t)(r % range) - max_offset_mdegC;

    return offset;
}

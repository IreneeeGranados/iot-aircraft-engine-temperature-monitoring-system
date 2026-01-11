#ifndef RANDOM_OFFSET_H
#define RANDOM_OFFSET_H

#include <stdint.h>

/**
 * @brief Generate a signed random offset in milli-degrees Celsius.
 *
 * Example:
 *   max_offset = 2000  ->  range: [-2000, +2000] m°C
 *
 * @param max_offset_mdegC Maximum absolute offset
 * @return Signed random offset in m°C
 */
int32_t random_offset_mdegC(int32_t max_offset_mdegC);

#endif /* RANDOM_OFFSET_H */

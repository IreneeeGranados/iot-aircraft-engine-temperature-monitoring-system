#ifndef LED_MATRIX_DRIVER_H
#define LED_MATRIX_DRIVER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the micro:bit v2 5x5 LED matrix via Zephyr Display API.
 *
 * @return 0 on success, negative errno on failure.
 */
int led_matrix_init(void);

/**
 * @brief Set LED matrix brightness/contrast.
 *
 * Note: Some display drivers interpret this as contrast/brightness.
 *
 * @param level Brightness level (0..255). Higher usually means brighter.
 * @return 0 on success, negative errno on failure.
 */
int led_matrix_set_brightness(uint8_t level);

/**
 * @brief Clear the LED matrix (all pixels off).
 *
 * @return 0 on success, negative errno on failure.
 */
int led_matrix_clear(void);

/**
 * @brief Show a 5x5 pattern on the LED matrix.
 *
 * pattern[y][x] should be 0 (off) or 1 (on).
 *
 * @param pattern 5x5 pattern buffer
 * @return 0 on success, negative errno on failure.
 */
int led_matrix_show_pattern(const uint8_t pattern[5][5]);

#ifdef __cplusplus
}
#endif

#endif /* LED_MATRIX_DRIVER_H */

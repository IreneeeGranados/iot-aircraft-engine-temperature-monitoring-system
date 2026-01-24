#ifndef LED_MATRIX_DRIVER_H
#define LED_MATRIX_DRIVER_H

#include <zephyr/kernel.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the LED matrix driver.
 *
 * @return 0 on success, negative errno on failure.
 */
int led_matrix_init(void);

/**
 * @brief Set display brightness (0-255).
 *
 * @param level Brightness level (0 = off, 255 = max)
 * @return 0 on success, negative errno on failure.
 */
int led_matrix_set_brightness(uint8_t level);

/**
 * @brief Clear the LED matrix (all LEDs off).
 *
 * @return 0 on success, negative errno on failure.
 */
int led_matrix_clear(void);

/**
 * @brief Show a raw 5-byte pre-bit-packed buffer on the LED matrix.
 *
 * Each byte represents one row, bits 0-4 = columns 0-4.
 * This is the most efficient way to display patterns.
 *
 * @param buf Pre-bit-packed 5-byte buffer (one byte per row)
 * @return 0 on success, negative errno on failure.
 */
int led_matrix_show_raw(const uint8_t buf[5]);

/**
 * @brief Show a 5x5 pattern on the LED matrix.
 *
 * pattern[y][x] should be 0 (off) or 1 (on).
 * This is a convenience wrapper that packs the pattern and calls show_raw().
 *
 * @param pattern 5x5 pattern buffer
 * @return 0 on success, negative errno on failure.
 */
int led_matrix_show_pattern(const uint8_t pattern[5][5]);

/* -----------------------------------------------------------------------------
 * Predefined patterns (pre-bit-packed for efficiency)
 * Use with led_matrix_show_raw()
 * -------------------------------------------------------------------------- */

/* Flight mode patterns */
extern const uint8_t LED_PATTERN_STARTUP[5];   /* Upward arrow (engine starting) */
extern const uint8_t LED_PATTERN_CRUISE[5];    /* "C" for Cruise mode */
extern const uint8_t LED_PATTERN_EMERGENCY[5]; /* "!" warning pattern */
extern const uint8_t LED_PATTERN_IDLE[5];      /* "I" for Idle/Off mode */

#ifdef __cplusplus
}
#endif

#endif /* LED_MATRIX_DRIVER_H */

#ifndef SPEAKER_DRIVER_H
#define SPEAKER_DRIVER_H

#include <zephyr/kernel.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the speaker PWM device.
 *
 * @return 0 on success, negative errno on failure.
 */
int speaker_init(void);

/**
 * @brief Stop the speaker (silence).
 *
 * @return 0 on success, negative errno on failure.
 */
int speaker_stop(void);

/**
 * @brief Set alarm state (simple on/off at 500 Hz).
 *
 * Call this every loop iteration for reliable operation.
 *
 * @param on true = alarm on (500 Hz tone), false = silent
 * @return 0 on success, negative errno on failure.
 */
int speaker_set_alarm(bool on);

/**
 * @brief Start a continuous tone (non-blocking).
 *
 * The tone will continue until speaker_stop() is called.
 *
 * @param freq_hz Tone frequency in Hz (0 = silence)
 * @return 0 on success, negative errno on failure.
 */
int speaker_start_tone(uint32_t freq_hz);

/**
 * @brief Play a tone for a given duration (blocking).
 *
 * @param freq_hz Tone frequency in Hz (0 = silence)
 * @param duration_ms Duration in milliseconds
 * @return 0 on success, negative errno on failure.
 */
int speaker_play_tone(uint32_t freq_hz, uint32_t duration_ms);

#ifdef __cplusplus
}
#endif

#endif /* SPEAKER_DRIVER_H */

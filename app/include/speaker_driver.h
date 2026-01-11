#ifndef SPEAKER_DRIVER_H
#define SPEAKER_DRIVER_H

#include <zephyr/kernel.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the speaker PWM device (DT alias: speaker_pwm).
 *
 * @return 0 on success, negative errno on failure.
 */
int speaker_init(void);

/**
 * @brief Play a tone for a given duration (blocking).
 *
 * If freq_hz is 0, the speaker will be silent for duration_ms.
 *
 * @param freq_hz Tone frequency in Hz
 * @param duration_ms Duration in milliseconds
 * @return 0 on success, negative errno on failure.
 */
int speaker_play_tone(uint32_t freq_hz, uint32_t duration_ms);

/**
 * @brief Stop the speaker (silence).
 *
 * @return 0 on success, negative errno on failure.
 */
int speaker_stop(void);

#ifdef __cplusplus
}
#endif

#endif /* SPEAKER_DRIVER_H */

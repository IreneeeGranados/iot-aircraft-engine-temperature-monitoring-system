#ifndef TEMPERATURE_SENSOR_H
#define TEMPERATURE_SENSOR_H

#include <zephyr/kernel.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the internal temperature sensor (DT_NODELABEL(temp)).
 *
 * @return 0 on success, negative errno on failure.
 */
int temperature_sensor_init(void);

/**
 * @brief Read the die temperature in milli-degrees Celsius (m°C).
 *
 * Example: 23750 -> 23.750°C
 *
 * @param out_temp_mdegC Output temperature in m°C
 * @return 0 on success, negative errno on failure.
 */
int temperature_sensor_read_mdegC(int32_t *out_temp_mdegC);

#ifdef __cplusplus
}
#endif

#endif /* TEMPERATURE_SENSOR_H */

#ifndef BLE_TRANSPORT_H
#define BLE_TRANSPORT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize BLE, register a generic GATT transport service and start advertising.
 *
 * This module does NOT read sensors. Main application calls ble_transport_send().
 *
 * @return 0 on success, negative errno on failure.
 */
int ble_transport_init(void);

/**
 * @brief Send arbitrary payload via notification (and update readable value).
 *
 * If there is no connection or notifications are not enabled, returns 0 (not an error).
 *
 * @param data Pointer to payload
 * @param len  Payload length in bytes (must be <= BLE_TRANSPORT_MAX_PAYLOAD)
 * @return 0 on success (or not subscribed / not connected), negative errno on failure.
 */
int ble_transport_send(const void *data, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /* BLE_TRANSPORT_H */

/**
 * @file ble_protocol.h
 * @brief BLE Communication Protocol Definition
 * 
 * Defines the data format for BLE notifications sent by the IoT Aircraft
 * Engine ITT Monitoring System.
 */

#ifndef BLE_PROTOCOL_H
#define BLE_PROTOCOL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * BLE Payload Format
 * =========================================================================
 * 
 * Total payload size: 3 bytes
 * 
 * Byte offset | Description           | Data type        | Range
 * ------------|-----------------------|------------------|------------------
 * 0           | Temperature LSB       | uint8_t          | 0-255
 * 1           | Temperature MSB       | uint8_t          | 0-255
 * 2           | Flight Mode Status    | uint8_t          | 0-3
 * 
 * Temperature encoding:
 *   - Format: 16-bit signed integer, little-endian
 *   - Units: Degrees Celsius (°C)
 *   - Range: -32768 to +32767
 *   - Reconstruction: temp = (byte[1] << 8) | byte[0]
 * 
 * Flight Mode Status values:
 *   - 0x00: IDLE       - Engine off, natural cooling
 *   - 0x01: STARTUP    - Engine ignition sequence
 *   - 0x02: CRUISE     - Normal operating mode
 *   - 0x03: EMERGENCY  - Thermal runaway / overheat condition
 * 
 * ========================================================================= */

#define BLE_PAYLOAD_SIZE            3       /* Total bytes per notification */
#define BLE_TEMP_LSB_OFFSET         0       /* Temperature low byte */
#define BLE_TEMP_MSB_OFFSET         1       /* Temperature high byte */
#define BLE_STATUS_OFFSET           2       /* Flight mode status */

/* Flight mode status codes (matches flight_mode_t enum in main.c) */
#define BLE_STATUS_IDLE             0x00
#define BLE_STATUS_STARTUP          0x01
#define BLE_STATUS_CRUISE           0x02
#define BLE_STATUS_EMERGENCY        0x03

/**
 * @brief Decode temperature from BLE payload
 * 
 * @param payload Pointer to 3-byte BLE payload
 * @return Temperature in degrees Celsius
 */
static inline int16_t ble_decode_temperature(const uint8_t *payload)
{
    return (int16_t)((payload[BLE_TEMP_MSB_OFFSET] << 8) | payload[BLE_TEMP_LSB_OFFSET]);
}

/**
 * @brief Decode flight mode status from BLE payload
 * 
 * @param payload Pointer to 3-byte BLE payload
 * @return Flight mode status code (0-3)
 */
static inline uint8_t ble_decode_status(const uint8_t *payload)
{
    return payload[BLE_STATUS_OFFSET];
}

/**
 * @brief Get human-readable status name
 * 
 * @param status Status code (0-3)
 * @return String representation of status
 */
static inline const char* ble_status_to_string(uint8_t status)
{
    switch (status) {
        case BLE_STATUS_IDLE:       return "IDLE";
        case BLE_STATUS_STARTUP:    return "STARTUP";
        case BLE_STATUS_CRUISE:     return "CRUISE";
        case BLE_STATUS_EMERGENCY:  return "EMERGENCY";
        default:                    return "UNKNOWN";
    }
}

#ifdef __cplusplus
}
#endif

#endif /* BLE_PROTOCOL_H */

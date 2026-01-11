# Micro:bit v2 – Zephyr Project Source Code Documentation

This document describes the purpose and usage of all `.c` and `.h` files located
in the `app/src` and `app/include` directories.

The project follows a modular architecture where application logic, Bluetooth
communication, and hardware drivers are clearly separated.

---

## Directory Overview

app/
├── include/
│   ├── ble_transport.h
│   ├── button_driver.h
│   ├── led_matrix_driver.h
│   ├── random_offset.h
│   ├── speaker_driver.h
│   └── temperature_sensor.h
│
└── src/
    ├── ble_transport.c
    ├── button_driver.c
    ├── led_matrix_driver.c
    ├── main.c
    ├── random_offset.c
    ├── speaker_driver.c
    └── temperature_sensor.c

---

## main.c

Purpose:
Main application entry point and system orchestrator.

Responsibilities:
- Initializes all required modules (BLE, sensor, display, buttons, speaker).
- Runs the main application loop.
- Reads temperature values (real or simulated).
- Applies random offsets when enabled.
- Sends telemetry data via BLE.
- Triggers UI feedback (LED matrix, speaker).

---

## ble_transport.h

Purpose:
Public interface for the Bluetooth Low Energy transport layer.

Exposed API:
- ble_transport_init()
- ble_transport_send(const void *data, uint16_t len)

Usage:
Included by main.c to send data without accessing Zephyr BLE internals.

---

## ble_transport.c

Purpose:
Encapsulates all Bluetooth Low Energy functionality.

Responsibilities:
- Enable Bluetooth stack.
- Configure and start advertising.
- Define custom GATT service and characteristic.
- Handle connection and disconnection events.
- Send data using GATT notifications.

Design rule:
This module is data-agnostic. It only transmits raw bytes.

---

## button_driver.h

Purpose:
Public interface for micro:bit button handling.

Provides:
- Button initialization.
- Callback registration for button press events.

Usage:
Allows main.c to react to Button A / Button B presses without dealing with GPIO interrupts.

---

## button_driver.c

Purpose:
Implements GPIO interrupt-based button handling.

Responsibilities:
- Configure Button A and Button B using DeviceTree aliases.
- Handle interrupts with minimal ISR logic.
- Debounce button presses.
- Trigger user callbacks on press events only.

---

## led_matrix_driver.h

Purpose:
Public API for controlling the micro:bit 5x5 LED matrix.

Provides:
- Initialization
- Brightness control
- Clear display
- Show 5x5 patterns

Patterns are provided as simple 5x5 arrays by the application.

---

## led_matrix_driver.c

Purpose:
Implements LED matrix control using Zephyr Display API.

Responsibilities:
- Obtain display device from DeviceTree.
- Set correct pixel format and brightness.
- Convert 5x5 patterns into hardware-compatible buffers.
- Write data to the display.

All display-specific formatting is hidden from main.c.

---

## random_offset.h

Purpose:
Public API for generating random offsets for sensor simulation.

Provides:
- random_offset_mdegC(max_offset)

Used to simulate changing temperature values for testing.

---

## random_offset.c

Purpose:
Implements random or pseudo-random offset generation.

Responsibilities:
- Use Zephyr random/entropy services if available.
- Provide stable random values for testing logic.
- Keep randomness logic out of main.c.

---

## speaker_driver.h

Purpose:
Public API for speaker/buzzer control via PWM.

Provides:
- Initialization
- Play tone (frequency + duration)
- Stop output

---

## speaker_driver.c

Purpose:
Implements speaker control using Zephyr PWM API.

Responsibilities:
- Configure PWM device from DeviceTree.
- Convert frequency to PWM period.
- Generate tones with 50% duty cycle.
- Stop PWM output when needed.

---

## temperature_sensor.h

Purpose:
Public interface for temperature sensor access.

Provides:
- Initialization
- Read temperature in milli-degrees Celsius (m°C)

Using integer m°C avoids floating-point BLE payloads.

---

## temperature_sensor.c

Purpose:
Implements temperature reading using Zephyr Sensor API.

Responsibilities:
- Access internal nRF temperature sensor via DeviceTree.
- Fetch sensor samples.
- Convert sensor_value to milli-degrees Celsius.
- Return stable integer values to the application.

---

## Module Interaction Summary

Typical data flow:
- temperature_sensor.c reads temperature
- random_offset.c modifies value (optional)
- main.c processes logic
- ble_transport.c sends data over BLE

UI flow:
- button_driver.c detects press
- main.c decides action
- led_matrix_driver.c or speaker_driver.c provides feedback
/*
 * IoT Aircraft Engine Temperature Monitoring System
 * Platform: Micro:bit v2 (Zephyr RTOS)
 *
 * Modular architecture:
 * - speaker_driver: PWM-based speaker control
 * - led_matrix_driver: LED matrix display
 * - button_driver: Button GPIO handling
 * - temperature_sensor: Temperature reading
 * - ble_transport: BLE GATT communications
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/sensor.h>

#include "ble_transport.h"
#include "temperature_sensor.h"
#include "speaker_driver.h"
#include "button_driver.h"
#include "led_matrix_driver.h"

/* -----------------------------------------------------------------------------
 * Configuration
 * -------------------------------------------------------------------------- */
#define TEMP_THRESHOLD_C      30      /* Alarm triggers at 30°C */

/* Simulation parameters */
#define SIM_TEMP_MIN          20      /* Minimum simulated temperature (°C) */
#define SIM_TEMP_MAX          35      /* Maximum simulated temperature (°C) */
#define SIM_TEMP_STEP         1       /* Temperature change per second */

/* -----------------------------------------------------------------------------
 * Global State
 * -------------------------------------------------------------------------- */
static volatile bool simulated_mode = false;
static int8_t sim_temp = SIM_TEMP_MIN;
static int8_t sim_direction = 1;      /* 1 = rising, -1 = falling */

/* -----------------------------------------------------------------------------
 * Simulated Temperature Generator (sawtooth wave 20-35°C)
 * -------------------------------------------------------------------------- */
static uint8_t get_simulated_temperature(void)
{
    uint8_t current = (uint8_t)sim_temp;

    /* Update for next iteration (sawtooth wave pattern) */
    sim_temp += sim_direction * SIM_TEMP_STEP;

    /* Reverse direction at boundaries */
    if (sim_temp >= SIM_TEMP_MAX) {
        sim_temp = SIM_TEMP_MAX;
        sim_direction = -1;
    } else if (sim_temp <= SIM_TEMP_MIN) {
        sim_temp = SIM_TEMP_MIN;
        sim_direction = 1;
    }

    return current;
}

/* -----------------------------------------------------------------------------
 * Button Callbacks (mode switching)
 * -------------------------------------------------------------------------- */
static void on_button_press(button_id_t id, uint32_t ts_ms, void *ctx)
{
    ARG_UNUSED(ctx);
    ARG_UNUSED(ts_ms);

    if (id == BUTTON_A) {
        /* Switch to Real Sensor Mode */
        simulated_mode = false;
        printk("Mode: REAL SENSOR\n");
        led_matrix_show_raw(LED_PATTERN_R);
    } else {
        /* Switch to Simulated Mode */
        simulated_mode = true;
        /* Reset simulation to starting point */
        sim_temp = SIM_TEMP_MIN;
        sim_direction = 1;
        printk("Mode: SIMULATED\n");
        led_matrix_show_raw(LED_PATTERN_S);
    }
}

/* -----------------------------------------------------------------------------
 * Main Application
 * -------------------------------------------------------------------------- */
int main(void)
{
    int err;
    int32_t temp_mdegC;
    uint8_t temp_degC;

    printk("=== Aircraft Engine Temperature Monitor ===\n");
    printk("Button A: Real Sensor Mode\n");
    printk("Button B: Simulated Temperature Mode\n");

    /* -------------------------------------------------------------------------
     * Initialize BLE Transport
     * ----------------------------------------------------------------------- */
    err = ble_transport_init();
    if (err) {
        printk("BLE transport init failed (err %d)\n", err);
        return 0;
    }
    printk("BLE initialized. Advertising as JET_ENGINE_SENSOR...\n");

    /* -------------------------------------------------------------------------
     * Initialize Temperature Sensor
     * ----------------------------------------------------------------------- */
    err = temperature_sensor_init();
    if (err) {
        printk("Temperature sensor init failed (err %d)\n", err);
        /* Continue anyway - we can use simulation mode */
    }

    /* -------------------------------------------------------------------------
     * Initialize Speaker
     * ----------------------------------------------------------------------- */
    err = speaker_init();
    if (err) {
        printk("Speaker init failed (err %d)\n", err);
        /* Continue - alarm just won't work */
    }

    /* -------------------------------------------------------------------------
     * Initialize Buttons
     * ----------------------------------------------------------------------- */
    button_set_user_callback(on_button_press, NULL);
    err = button_init_interrupts();
    if (err) {
        printk("Button init failed (err %d) - mode switching disabled\n", err);
    } else {
        printk("Buttons initialized: A=Real, B=Simulated\n");
    }

    /* -------------------------------------------------------------------------
     * Initialize LED Matrix
     * ----------------------------------------------------------------------- */
    err = led_matrix_init();
    if (err) {
        printk("LED matrix init failed (err %d)\n", err);
    } else {
        /* Show initial pattern (Real mode) */
        led_matrix_show_raw(LED_PATTERN_R);
    }

    printk("Waiting for BLE connection...\n");

    /* -------------------------------------------------------------------------
     * Main Loop - Read temperature, send via BLE, control alarm
     * ----------------------------------------------------------------------- */
    while (1) {
        /* Get temperature based on current mode */
        if (simulated_mode) {
            temp_degC = get_simulated_temperature();
            printk("[SIM] Temp: %d C\n", temp_degC);
        } else {
            err = temperature_sensor_read_mdegC(&temp_mdegC);
            if (err) {
                printk("Sensor read failed (err %d)\n", err);
                k_sleep(K_SECONDS(1));
                continue;
            }
            temp_degC = (uint8_t)(temp_mdegC / 1000);
            printk("[REAL] Temp: %d C\n", temp_degC);
        }

        /* --------- Alarm Logic --------- */
        /* Set alarm state every loop iteration (matching microbit_sender) */
        bool alarm_on = (temp_degC >= TEMP_THRESHOLD_C);
        int alarm_ret = speaker_set_alarm(alarm_on);
        if (alarm_on) {
            printk("ALARM: ON (ret=%d)\n", alarm_ret);
        }

        /* --------- BLE Telemetry --------- */
        err = ble_transport_send(&temp_degC, sizeof(temp_degC));
        if (err) {
            /* Ignore send errors - may not be connected */
        }

        k_sleep(K_SECONDS(1));
    }

    return 0;
}

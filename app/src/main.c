/*
 * IoT Aircraft Engine ITT (Inter-Turbine Temperature) Monitoring System
 * Platform: Micro:bit v2 (Zephyr RTOS)
 *
 * Simulates ITT for Rolls-Royce AE 3007A engine (Embraer Legacy)
 * Flight modes:
 *   - Button A: Startup Mode (ITT rises 20°C → 650°C, possible Hot Start)
 *   - Button B: Cruise Mode (stable 550-620°C)
 *   - A+B: Emergency Overheat (thermal runaway toward 950°C)
 *
 * Modular architecture:
 * - speaker_driver: PWM-based speaker control
 * - led_matrix_driver: LED matrix display
 * - button_driver: Button GPIO handling with combo detection
 * - temperature_sensor: Temperature reading (unused in simulation)
 * - ble_transport: BLE GATT communications
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/random/random.h>

#include "ble_transport.h"
#include "temperature_sensor.h"
#include "speaker_driver.h"
#include "button_driver.h"
#include "led_matrix_driver.h"

/* -----------------------------------------------------------------------------
 * ITT Temperature Configuration (Rolls-Royce AE 3007A)
 * -------------------------------------------------------------------------- */
#define ITT_AMBIENT             25    /* Idle/ambient temperature (°C) */
#define ITT_STARTUP_TARGET      650   /* Normal startup target (°C) */
#define ITT_HOT_START_TEMP      820   /* Hot start temperature (°C) */
#define ITT_CRUISE_MIN          550   /* Cruise minimum (°C) */
#define ITT_CRUISE_MAX          620   /* Cruise maximum (°C) */
#define ITT_EMERGENCY_MAX       950   /* Emergency maximum (°C) */

#define ITT_ALARM_THRESHOLD     800   /* Temperature for alarm activation */

#define HOT_START_PROBABILITY   15    /* 15% chance of hot start */

/* Simulation step sizes (per second) */
#define ITT_COOLING_STEP        20    /* °C per second during idle cooling */
#define STARTUP_STEP            45    /* °C per second during startup */
#define CRUISE_STEP             5     /* °C oscillation in cruise */
#define EMERGENCY_STEP          35    /* °C per second during emergency */

/* -----------------------------------------------------------------------------
 * Flight Mode Enum
 * -------------------------------------------------------------------------- */
typedef enum {
    FLIGHT_MODE_IDLE,       /* Engine off - natural cooling */
    FLIGHT_MODE_STARTUP,    /* Engine ignition */
    FLIGHT_MODE_CRUISE,     /* Stable cruise operation */
    FLIGHT_MODE_EMERGENCY,  /* Thermal runaway / engine fire */
} flight_mode_t;

/* -----------------------------------------------------------------------------
 * Global State
 * -------------------------------------------------------------------------- */
static volatile flight_mode_t current_mode = FLIGHT_MODE_IDLE;
static volatile bool engine_on = false;    /* Engine state: false = off/idle, true = on */
static int16_t current_itt = ITT_AMBIENT;  /* Current ITT in °C */
static int8_t cruise_direction = 1;        /* 1 = rising, -1 = falling */
static bool hot_start_triggered = false;   /* True if hot start occurred */
static bool startup_complete = false;      /* True when startup reaches target */

/* -----------------------------------------------------------------------------
 * ITT Simulation Functions
 * -------------------------------------------------------------------------- */

/**
 * @brief Simulate idle/engine off with natural cooling
 * Temperature decreases by 5°C per second until reaching 25°C minimum
 */
static int16_t simulate_idle(void)
{
    if (current_itt > ITT_AMBIENT) {
        current_itt -= ITT_COOLING_STEP;
        if (current_itt < ITT_AMBIENT) {
            current_itt = ITT_AMBIENT;
        }
    }
    return current_itt;
}

/**
 * @brief Simulate engine startup ITT profile
 * ITT rises from ambient (25°C) toward 650°C, with 15% chance of Hot Start (>800°C)
 */
static int16_t simulate_startup(void)
{
    if (!startup_complete) {
        /* Determine if hot start on first call */
        static bool hot_start_checked = false;
        if (!hot_start_checked) {
            hot_start_checked = true;
            uint32_t rand_val = sys_rand32_get() % 100;
            hot_start_triggered = (rand_val < HOT_START_PROBABILITY);
            if (hot_start_triggered) {
                printk("[ITT] HOT START DETECTED!\n");
            }
        }

        int16_t target = hot_start_triggered ? ITT_HOT_START_TEMP : ITT_STARTUP_TARGET;

        /* Ramp up toward target */
        if (current_itt < target) {
            current_itt += STARTUP_STEP;
            if (current_itt > target) {
                current_itt = target;
            }
        }

        /* Check if startup complete */
        if (current_itt >= target) {
            startup_complete = true;
            if (!hot_start_triggered) {
                /* Normal startup complete - could transition to cruise */
                printk("[ITT] Startup complete at %d°C\n", current_itt);
            }
        }
    }

    /* If hot start, stay at hot temperature */
    if (hot_start_triggered && current_itt >= ITT_HOT_START_TEMP) {
        /* Oscillate slightly around hot start temp */
        current_itt = ITT_HOT_START_TEMP + (sys_rand32_get() % 30);
    }

    return current_itt;
}

/**
 * @brief Simulate cruise ITT profile
 * ITT oscillates between 550°C and 620°C (safe operating range)
 */
static int16_t simulate_cruise(void)
{
    /* Oscillate between cruise min and max */
    current_itt += cruise_direction * CRUISE_STEP;

    if (current_itt >= ITT_CRUISE_MAX) {
        current_itt = ITT_CRUISE_MAX;
        cruise_direction = -1;
    } else if (current_itt <= ITT_CRUISE_MIN) {
        current_itt = ITT_CRUISE_MIN;
        cruise_direction = 1;
    }

    return current_itt;
}

/**
 * @brief Simulate emergency overheat (thermal runaway)
 * ITT rises uncontrollably toward 950°C
 */
static int16_t simulate_emergency(void)
{
    /* Rapid uncontrolled rise */
    if (current_itt < ITT_EMERGENCY_MAX) {
        current_itt += EMERGENCY_STEP;
        if (current_itt > ITT_EMERGENCY_MAX) {
            current_itt = ITT_EMERGENCY_MAX;
        }
    }

    /* At max, add some fluctuation to simulate instability */
    if (current_itt >= ITT_EMERGENCY_MAX - 20) {
        current_itt = ITT_EMERGENCY_MAX - (sys_rand32_get() % 30);
    }

    return current_itt;
}

/* -----------------------------------------------------------------------------
 * Button Callbacks (flight mode switching)
 * -------------------------------------------------------------------------- */
static void on_button_press(button_id_t id, uint32_t ts_ms, void *ctx)
{
    ARG_UNUSED(ctx);
    ARG_UNUSED(ts_ms);

    switch (id) {
    case BUTTON_A:
        if (current_mode == FLIGHT_MODE_EMERGENCY) {
            /* Emergency Recovery: stay ON but switch to IDLE for cooling */
            current_mode = FLIGHT_MODE_IDLE;
            engine_on = true;
            printk("Emergency Recovery -> Cooling down toward Cruise range\n");
            led_matrix_show_raw(LED_PATTERN_IDLE);
        } else if (engine_on) {
            /* Normal Shutdown: switch OFF */
            engine_on = false;
            current_mode = FLIGHT_MODE_IDLE;
            printk("Engine OFF -> IDLE (cooling down)\n");
            led_matrix_show_raw(LED_PATTERN_IDLE);
        } else {
            /* Turn engine ON -> go to STARTUP */
            engine_on = true;
            current_mode = FLIGHT_MODE_STARTUP;
            current_itt = ITT_AMBIENT;
            startup_complete = false;
            hot_start_triggered = false;
            printk("Engine ON -> STARTUP (Engine Ignition)\n");
            led_matrix_show_raw(LED_PATTERN_STARTUP);
        }
        break;

    case BUTTON_B:
        /* Cruise Mode - only works when engine is ON */
        if (engine_on) {
            current_mode = FLIGHT_MODE_CRUISE;
            current_itt = ITT_CRUISE_MIN;
            cruise_direction = 1;
            printk("Mode: CRUISE (Stable Operation)\n");
            led_matrix_show_raw(LED_PATTERN_CRUISE);
        } else {
            printk("Button B ignored - engine is OFF\n");
        }
        break;

    case BUTTON_AB:
        /* Emergency Overheat Mode - only works when engine is ON */
        if (engine_on) {
            current_mode = FLIGHT_MODE_EMERGENCY;
            /* Keep current temperature as starting point */
            printk("Mode: EMERGENCY OVERHEAT!\n");
            led_matrix_show_raw(LED_PATTERN_EMERGENCY);
        } else {
            printk("Button A+B ignored - engine is OFF\n");
        }
        break;

    default:
        break;
    }
}

/* -----------------------------------------------------------------------------
 * Main Application
 * -------------------------------------------------------------------------- */
int main(void)
{
    int err;
    int16_t itt_value;

    printk("=== Rolls-Royce AE 3007A ITT Monitor ===\n");
    printk("Button A: Master On/Off Switch\n");
    printk("Button B: Cruise Mode (when engine ON)\n");
    printk("A+B: Emergency Overheat (when engine ON)\n");
    printk("Alarm threshold: %d°C\n", ITT_ALARM_THRESHOLD);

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
     * Initialize Temperature Sensor (optional - for real mode if needed)
     * ----------------------------------------------------------------------- */
    err = temperature_sensor_init();
    if (err) {
        printk("Temperature sensor init failed (err %d) - using simulation only\n", err);
    }

    /* -------------------------------------------------------------------------
     * Initialize Speaker
     * ----------------------------------------------------------------------- */
    err = speaker_init();
    if (err) {
        printk("Speaker init failed (err %d)\n", err);
    }

    /* -------------------------------------------------------------------------
     * Initialize Buttons
     * ----------------------------------------------------------------------- */
    button_set_user_callback(on_button_press, NULL);
    err = button_init_interrupts();
    if (err) {
        printk("Button init failed (err %d) - mode switching disabled\n", err);
    } else {
        printk("Buttons initialized: A=Startup, B=Cruise, A+B=Emergency\n");
    }

    /* -------------------------------------------------------------------------
     * Initialize LED Matrix
     * ----------------------------------------------------------------------- */
    err = led_matrix_init();
    if (err) {
        printk("LED matrix init failed (err %d)\n", err);
    } else {
        /* Show initial pattern (IDLE mode - engine off) */
        led_matrix_show_raw(LED_PATTERN_IDLE);
    }

    printk("Starting ITT simulation in IDLE mode (engine OFF)...\n");

    /* -------------------------------------------------------------------------
     * Main Loop - Simulate ITT, send via BLE, control alarm
     * ----------------------------------------------------------------------- */
    while (1) {
        /* Get ITT based on current flight mode */
        switch (current_mode) {
        case FLIGHT_MODE_IDLE:
            itt_value = simulate_idle();
            printk("[IDLE] ITT: %d°C (cooling)\n", itt_value);
            /* Auto-transition to CRUISE if recovering from Emergency */
            if (engine_on && itt_value <= ITT_CRUISE_MAX) {
                current_mode = FLIGHT_MODE_CRUISE;
                printk("Recovery complete: Stable temperature reached. Mode: CRUISE\n");
                led_matrix_show_raw(LED_PATTERN_CRUISE);
            }
            break;

        case FLIGHT_MODE_STARTUP:
            itt_value = simulate_startup();
            printk("[STARTUP] ITT: %d°C%s\n", itt_value,
                   hot_start_triggered ? " HOT START!" : "");
            break;

        case FLIGHT_MODE_CRUISE:
            itt_value = simulate_cruise();
            printk("[CRUISE] ITT: %d°C\n", itt_value);
            break;

        case FLIGHT_MODE_EMERGENCY:
            itt_value = simulate_emergency();
            printk("[EMERGENCY] ITT: %d°C - THERMAL RUNAWAY!\n", itt_value);
            break;

        default:
            itt_value = ITT_AMBIENT;
            break;
        }

        /* --------- Alarm Logic --------- */
        bool alarm_on = (itt_value >= ITT_ALARM_THRESHOLD);
        int alarm_ret = speaker_set_alarm(alarm_on);
        if (alarm_on) {
            printk("ALARM: ITT EXCEEDED %d°C (ret=%d)\n", ITT_ALARM_THRESHOLD, alarm_ret);
        }

        /* --------- BLE Telemetry --------- */
        /* Send 3-byte payload: [temp_low, temp_high, status]
         * byte[0] = Temperature LSB (little-endian)
         * byte[1] = Temperature MSB
         * byte[2] = Flight mode status (0=IDLE, 1=STARTUP, 2=CRUISE, 3=EMERGENCY)
         */
        uint8_t ble_data[3];
        ble_data[0] = (uint8_t)(itt_value & 0xFF);         /* Temperature low byte */
        ble_data[1] = (uint8_t)((itt_value >> 8) & 0xFF);  /* Temperature high byte */
        ble_data[2] = (uint8_t)current_mode;               /* Flight mode status */
        err = ble_transport_send(ble_data, sizeof(ble_data));
        if (err) {
            /* Ignore send errors - may not be connected */
        }

        k_sleep(K_SECONDS(1));
    }

    return 0;
}

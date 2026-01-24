#include "led_matrix_driver.h"

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

/* Use DT_CHOSEN like the working microbit_sender */
static const struct device *display_dev;
static bool display_ready;

int led_matrix_init(void)
{
    display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

    if (!device_is_ready(display_dev)) {
        printk("LED matrix device not ready!\n");
        display_ready = false;
        return -ENODEV;
    }

    /* Match microbit_sender initialization order exactly */
    display_set_pixel_format(display_dev, PIXEL_FORMAT_MONO01);
    display_set_brightness(display_dev, 127);
    
    /* Clear display buffer before enabling */
    static const uint8_t clear_buf[5] = {0, 0, 0, 0, 0};
    struct display_buffer_descriptor desc = {
        .buf_size = 5,
        .width = 5,
        .height = 5,
        .pitch = 8,
    };
    display_write(display_dev, 0, 0, &desc, clear_buf);
    
    display_blanking_off(display_dev);

    display_ready = true;
    printk("LED Matrix initialized\n");
    return 0;
}

int led_matrix_set_brightness(uint8_t level)
{
    if (!display_ready) {
        return -ENODEV;
    }
    return display_set_brightness(display_dev, level);
}

int led_matrix_clear(void)
{
    static const uint8_t empty[5] = {0, 0, 0, 0, 0};
    return led_matrix_show_raw(empty);
}


// masked_buf[i] = buf[i] & 0x1F;  /* Keep only lower 5 bits */  --> This was the error
int led_matrix_show_raw(const uint8_t buf[5])
{
    if (!display_ready) {
        printk("LED: display not ready!\n");
        return -ENODEV;
    }
    if (!buf) {
        return -EINVAL;
    }

    printk("LED: [%02x %02x %02x %02x %02x]\n", 
           buf[0], buf[1], buf[2], buf[3], buf[4]);

    struct display_buffer_descriptor desc = {
        .buf_size = 5,
        .width = 5,
        .height = 5,
        .pitch = 8,  /* pitch is 8 for Micro:bit LED matrix */
    };

    int ret = display_write(display_dev, 0, 0, &desc, buf);
    if (ret < 0) {
        printk("LED: display_write failed: %d\n", ret);
    }
    return ret;
} 

int led_matrix_show_pattern(const uint8_t pattern[5][5])
{
    if (!display_ready) {
        return -ENODEV;
    }
    if (!pattern) {
        return -EINVAL;
    }

    /* Pack each row into one byte (bits 0-4 = columns 0-4) */
    uint8_t buf[5];
    for (int row = 0; row < 5; row++) {
        buf[row] = 0;
        for (int col = 0; col < 5; col++) {
            if (pattern[row][col]) {
                buf[row] |= (1u << col);
            }
        }
    }

    return led_matrix_show_raw(buf);
}

/* -----------------------------------------------------------------------------
 * Predefined patterns (hardcoded bytes to avoid macro expansion issues)
 * Each byte is one row, bits 0-4 = columns 0-4
 * -------------------------------------------------------------------------- */

/* Pattern for Startup mode - upward arrow (engine starting) 
 * Visual representation (· = off, █ = on):
 *   ··█··
 *   ·███·
 *   █·█·█
 *   ··█··
 *   ··█··
 */
const uint8_t LED_PATTERN_STARTUP[5] = {
    0x04,  /* Row 0: 00100 -> ··█·· */
    0x0E,  /* Row 1: 01110 -> ·███· */
    0x15,  /* Row 2: 10101 -> █·█·█ */
    0x04,  /* Row 3: 00100 -> ··█·· */
    0x04,  /* Row 4: 00100 -> ··█·· */
};

/* Pattern for Cruise mode - "C"
 * Visual representation:
 *   ·███·
 *   █····
 *   █····
 *   █····
 *   ·███·
 */
const uint8_t LED_PATTERN_CRUISE[5] = {
    0x0E,  /* Row 0: 01110 -> ·███· */
    0x01,  /* Row 1: 00001 -> █···· */
    0x01,  /* Row 2: 00001 -> █···· */
    0x01,  /* Row 3: 00001 -> █···· */
    0x0E,  /* Row 4: 01110 -> ·███· */
};

/* Pattern for Emergency mode - "!" warning
 * Visual representation:
 *   ··█··
 *   ··█··
 *   ··█··
 *   ·····
 *   ··█··
 */
const uint8_t LED_PATTERN_EMERGENCY[5] = {
    0x04,  /* Row 0: 00100 -> ··█·· */
    0x04,  /* Row 1: 00100 -> ··█·· */
    0x04,  /* Row 2: 00100 -> ··█·· */
    0x00,  /* Row 3: 00000 -> ····· */
    0x04,  /* Row 4: 00100 -> ··█·· */
};

/* Pattern for Idle mode - "I" (engine off)
 * Visual representation:
 *   ·███·
 *   ··█··
 *   ··█··
 *   ··█··
 *   ·███·
 */
const uint8_t LED_PATTERN_IDLE[5] = {
    0x0E,  /* Row 0: 01110 -> ·███· */
    0x04,  /* Row 1: 00100 -> ··█·· */
    0x04,  /* Row 2: 00100 -> ··█·· */
    0x04,  /* Row 3: 00100 -> ··█·· */
    0x0E,  /* Row 4: 01110 -> ·███· */
};


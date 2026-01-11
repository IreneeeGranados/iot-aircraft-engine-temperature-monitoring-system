#include "led_matrix_driver.h"

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/sys/printk.h>

#define LED_MATRIX_NODE DT_NODELABEL(led_matrix)

#if !DT_NODE_HAS_STATUS(LED_MATRIX_NODE, okay)
#error "led_matrix node not found/okay. Check bbc_microbit_v2.dts or your overlay."
#endif

static const struct device *display_dev;
static bool display_ready;

/* Pack 5x5 bits (row-major) into 4 bytes (25 bits total) */
static void pattern_to_bitpacked(const uint8_t pattern[5][5], uint8_t out_buf[4])
{
    out_buf[0] = out_buf[1] = out_buf[2] = out_buf[3] = 0;

    for (int y = 0; y < 5; y++) {
        for (int x = 0; x < 5; x++) {
            int bit_index = y * 5 + x;        /* 0..24 */
            int byte_i = bit_index / 8;       /* 0..3 */
            int bit_i  = bit_index % 8;       /* 0..7 */

            if (pattern[y][x]) {
                out_buf[byte_i] |= (uint8_t)(1u << bit_i);
            }
        }
    }
}

int led_matrix_init(void)
{
    display_dev = DEVICE_DT_GET(LED_MATRIX_NODE);

    if (!device_is_ready(display_dev)) {
        printk("LED matrix device not ready!\n");
        display_ready = false;
        return -ENODEV;
    }

    display_blanking_off(display_dev);

    /* Best-effort pixel format */
    (void)display_set_pixel_format(display_dev, PIXEL_FORMAT_MONO01);

    display_ready = true;
    return 0;
}

int led_matrix_set_brightness(uint8_t level)
{
    if (!display_ready) {
        return -ENODEV;
    }
    return display_set_contrast(display_dev, level);
}

int led_matrix_clear(void)
{
    static const uint8_t empty[5][5] = {
        {0,0,0,0,0},
        {0,0,0,0,0},
        {0,0,0,0,0},
        {0,0,0,0,0},
        {0,0,0,0,0},
    };
    return led_matrix_show_pattern(empty);
}

int led_matrix_show_pattern(const uint8_t pattern[5][5])
{
    if (!display_ready) {
        return -ENODEV;
    }
    if (!pattern) {
        return -EINVAL;
    }

    /* 25 bits -> 4 bytes */
    uint8_t buf[4];
    pattern_to_bitpacked(pattern, buf);

    struct display_buffer_descriptor desc = {
        .width = 5,
        .height = 5,
        .pitch = 5,
        .buf_size = sizeof(buf),
    };

    return display_write(display_dev, 0, 0, &desc, buf);
}

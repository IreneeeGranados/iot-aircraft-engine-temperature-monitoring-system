#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include "led_matrix_driver.h"

static const uint8_t PATTERN_X[5][5] = {
    {1,0,0,0,1},
    {0,1,0,1,0},
    {0,0,1,0,0},
    {0,1,0,1,0},
    {1,0,0,0,1},
};

static const uint8_t PATTERN_NEW[5][5] = {
    {1,0,0,0,1},
    {1,1,0,1,0},
    {1,0,1,0,0},
    {1,1,0,1,0},
    {1,0,0,0,1},
};
static const uint8_t PATTERN_S[5][5] = {
    {1,1,1,1,1},
    {1,0,0,0,0},
    {1,1,1,1,1},
    {0,0,0,0,1},
    {1,1,1,1,1},
};

static const uint8_t PATTERN_R[5][5] = {
    {1,1,1,1,1},
    {1,0,0,0,1},
    {1,1,1,1,0},
    {1,0,1,0,0},
    {1,0,0,1,0},
};

static const uint8_t PATTERN_HEART[5][5] = {
    {1,1,0,1,1},
    {1,0,1,0,1},
    {1,0,0,0,1},
    {0,1,0,1,0},
    {0,0,1,0,0},
};

int main(void)
{
    int ret = led_matrix_init();
    if (ret < 0) {
        printk("led_matrix_init failed: %d\n", ret);
        return 0;
    }

    (void)led_matrix_set_brightness(80);

    while (1) {
        (void)led_matrix_show_pattern(PATTERN_HEART);
        k_msleep(300);

        (void)led_matrix_clear();
        k_msleep(300);
    }

    return 0;
}

#include "temperature_sensor.h"

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

/* Your code uses the nRF internal temperature sensor node */
#define TEMP_NODE DT_NODELABEL(temp)

#if !DT_NODE_HAS_STATUS(TEMP_NODE, okay)
#error "DT_NODELABEL(temp) not found or not okay. Check board DTS/support."
#endif

static const struct device *temp_dev;
static bool temp_ready;

int temperature_sensor_init(void)
{
    temp_dev = DEVICE_DT_GET(TEMP_NODE);

    if (!device_is_ready(temp_dev)) {
        printk("Temperature sensor NOT ready!\n");
        temp_ready = false;
        return -ENODEV;
    }

    temp_ready = true;
    return 0;
}

int temperature_sensor_read_mdegC(int32_t *out_temp_mdegC)
{
    if (!out_temp_mdegC) {
        return -EINVAL;
    }
    if (!temp_ready || !temp_dev) {
        return -ENODEV;
    }

    int ret = sensor_sample_fetch(temp_dev);
    if (ret != 0) {
        printk("sensor_sample_fetch error: %d\n", ret);
        return ret;
    }

    struct sensor_value temp;
    ret = sensor_channel_get(temp_dev, SENSOR_CHAN_DIE_TEMP, &temp);
    if (ret != 0) {
        printk("sensor_channel_get error: %d\n", ret);
        return ret;
    }

    /* sensor_value: val1 = integer, val2 = fractional in 1e-6 */
    int64_t mdeg = (int64_t)temp.val1 * 1000LL + (int64_t)temp.val2 / 1000LL;
    *out_temp_mdegC = (int32_t)mdeg;

    return 0;
}

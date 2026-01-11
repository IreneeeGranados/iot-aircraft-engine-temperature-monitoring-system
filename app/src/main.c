// #include <zephyr/kernel.h>
// #include <zephyr/sys/printk.h>
// #include "button_driver.h"
// #include "led_matrix_driver.h"




// static const uint8_t PATTERN_S[5][5] = {
//     {1,1,1,1,1},
//     {1,0,0,0,0},
//     {1,1,1,1,1},
//     {0,0,0,0,1},
//     {1,1,1,1,1},
// };

// static const uint8_t PATTERN_R[5][5] = {
//     {1,1,1,1,1},
//     {1,0,0,0,1},
//     {1,1,1,1,0},
//     {1,0,1,0,0},
//     {1,0,0,1,0},
// };

// static const uint8_t PATTERN_HEART[5][5] = {
//     {1,1,0,1,1},
//     {1,0,1,0,1},
//     {1,0,0,0,1},
//     {0,1,0,1,0},
//     {0,0,1,0,0},
// };

// static void on_press(button_id_t id, uint32_t ts_ms, void *ctx)
// {
//     ARG_UNUSED(ctx);
//     if (id == BUTTON_A) {
//         led_matrix_show_pattern(PATTERN_S);
//     } else {
//         led_matrix_show_pattern(PATTERN_R);
//     }
  
// }

// int main(void)
// {
//     int ret = led_matrix_init();
//     if (ret < 0) {
//         printk("led_matrix_init failed: %d\n", ret);
//         return 0;
//     }
//     (void)led_matrix_set_brightness(80);

//     /* 1) Callback’i register et */
//     button_set_user_callback(on_press, NULL);

//     /* 2) Interrupt’ları başlat */
//     ret = button_init_interrupts();
//     if (ret < 0) {
//         printk("Button init failed\n");
//         return 0;
//     }



//     while (1) {
//         k_sleep(K_FOREVER);
//     }

//     return 0;
// }

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include "ble_transport.h"

int main(void)
{
    int err;
    uint8_t counter = 0;

    printk("=== BLE Transport nRF Connect Test ===\n");

    /* BLE init + advertising */
    err = ble_transport_init();
    if (err) {
        printk("BLE transport init failed (err %d)\n", err);
        return 0;
    }

    printk("Waiting for phone connection...\n");

    while (1) {
        /* Her saniye artan bir byte gönder */
        err = ble_transport_send(&counter, sizeof(counter));
        if (err) {
            printk("Send failed (err %d)\n", err);
        } else {
            printk("Sent value: %d\n", counter);
        }

        counter++;
        k_sleep(K_SECONDS(1));
    }

    return 0;
}

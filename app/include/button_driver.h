#ifndef BUTTON_DRIVER_H
#define BUTTON_DRIVER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BUTTON_A = 0,
    BUTTON_B = 1,
    BUTTON_AB = 2,  /* Both buttons pressed simultaneously (Emergency mode) */
} button_id_t;

typedef void (*button_user_cb_t)(button_id_t id, uint32_t timestamp_ms, void *user_ctx);

/**
 * @brief Initialize Button A/B with GPIO interrupts.
 *
 * @return 0 on success, negative errno on failure.
 */
int button_init_interrupts(void);

/**
 * @brief Register a user callback that will run in a worker context (NOT in ISR).
 *
 * This callback is invoked ONLY on button press events.
 *
 * @param cb User callback (can be NULL to unregister)
 * @param user_ctx User context pointer passed back to cb
 */
void button_set_user_callback(button_user_cb_t cb, void *user_ctx);

#ifdef __cplusplus
}
#endif

#endif /* BUTTON_DRIVER_H */

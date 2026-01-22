#include "button_driver.h"

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <errno.h>

#define BUTTON_A_NODE DT_ALIAS(sw0)
#define BUTTON_B_NODE DT_ALIAS(sw1)

#if !DT_NODE_HAS_STATUS(BUTTON_A_NODE, okay)
#error "DT_ALIAS(sw0) not found/okay. Button A alias missing in DTS."
#endif
#if !DT_NODE_HAS_STATUS(BUTTON_B_NODE, okay)
#error "DT_ALIAS(sw1) not found/okay. Button B alias missing in DTS."
#endif

static const struct gpio_dt_spec button_a = GPIO_DT_SPEC_GET(BUTTON_A_NODE, gpios);
static const struct gpio_dt_spec button_b = GPIO_DT_SPEC_GET(BUTTON_B_NODE, gpios);

static struct gpio_callback cb_a;
static struct gpio_callback cb_b;

/* ---- Debounce ---- */
#define DEBOUNCE_MS 30
static uint32_t last_press_ms_a;
static uint32_t last_press_ms_b;

/* ---- Combo detection (A+B simultaneous press) ---- */
#define COMBO_WINDOW_MS 150  /* Time window for detecting simultaneous press */
static volatile bool pending_a = false;
static volatile bool pending_b = false;
static uint32_t pending_a_time = 0;
static uint32_t pending_b_time = 0;

/* ---- Raw event queue (ISR -> worker) ---- */
#define RAW_EVENT_Q_LEN 16

typedef struct {
    button_id_t id;
    bool level;            /* logical pin level from gpio_pin_get_dt() */
    uint32_t timestamp_ms;
} raw_event_t;

K_MSGQ_DEFINE(raw_event_q, sizeof(raw_event_t), RAW_EVENT_Q_LEN, 4);

/* ---- User callback (runs in worker context) ---- */
static button_user_cb_t user_cb;
static void *user_cb_ctx;

void button_set_user_callback(button_user_cb_t cb, void *user_ctx)
{
    user_cb = cb;
    user_cb_ctx = user_ctx;
}

static uint32_t now_ms(void)
{
    return (uint32_t)k_uptime_get_32();
}

static uint32_t *last_press_ptr(button_id_t id)
{
    return (id == BUTTON_A) ? &last_press_ms_a : &last_press_ms_b;
}

static bool debounce_press_accept(button_id_t id, uint32_t t_ms)
{
    uint32_t *lastp = last_press_ptr(id);
    if ((t_ms - *lastp) < DEBOUNCE_MS) {
        return false;
    }
    *lastp = t_ms;
    return true;
}

/* ---- Worker ---- */
static void process_raw_events_work(struct k_work *work);
static K_WORK_DEFINE(raw_work, process_raw_events_work);

static void process_raw_events_work(struct k_work *work)
{
    ARG_UNUSED(work);

    raw_event_t raw;
    uint32_t now = now_ms();

    while (k_msgq_get(&raw_event_q, &raw, K_NO_WAIT) == 0) {

        /*
         * PRESS-only behavior:
         * We call the user callback ONLY when the logical level indicates "pressed".
         * Release events are ignored completely.
         */
        if (!raw.level) {
            continue; /* ignore release */
        }

        if (!debounce_press_accept(raw.id, raw.timestamp_ms)) {
            continue;
        }

        /*
         * Combo detection logic:
         * Track pending presses and check if both A and B are pressed within COMBO_WINDOW_MS
         */
        if (raw.id == BUTTON_A) {
            /* Check if B is pending within combo window */
            if (pending_b && (raw.timestamp_ms - pending_b_time) < COMBO_WINDOW_MS) {
                /* Combo detected! Report A+B and clear pending */
                pending_b = false;
                pending_a = false;
                if (user_cb) {
                    user_cb(BUTTON_AB, raw.timestamp_ms, user_cb_ctx);
                }
            } else {
                /* Mark A as pending */
                pending_a = true;
                pending_a_time = raw.timestamp_ms;
            }
        } else if (raw.id == BUTTON_B) {
            /* Check if A is pending within combo window */
            if (pending_a && (raw.timestamp_ms - pending_a_time) < COMBO_WINDOW_MS) {
                /* Combo detected! Report A+B and clear pending */
                pending_a = false;
                pending_b = false;
                if (user_cb) {
                    user_cb(BUTTON_AB, raw.timestamp_ms, user_cb_ctx);
                }
            } else {
                /* Mark B as pending */
                pending_b = true;
                pending_b_time = raw.timestamp_ms;
            }
        }
    }

    /* After processing all queued events, fire any expired pending single-button presses */
    now = now_ms();
    if (pending_a && (now - pending_a_time) >= COMBO_WINDOW_MS) {
        pending_a = false;
        if (user_cb) {
            user_cb(BUTTON_A, pending_a_time, user_cb_ctx);
        }
    }
    if (pending_b && (now - pending_b_time) >= COMBO_WINDOW_MS) {
        pending_b = false;
        if (user_cb) {
            user_cb(BUTTON_B, pending_b_time, user_cb_ctx);
        }
    }
}

/* ---- ISR helpers ---- */
static void gpio_isr_common(button_id_t id, const struct gpio_dt_spec *spec)
{
    int val = gpio_pin_get_dt(spec);
    if (val < 0) {
        return;
    }

    raw_event_t ev = {
        .id = id,
        .level = (val > 0),        /* logical pressed? */
        .timestamp_ms = now_ms(),
    };

    (void)k_msgq_put(&raw_event_q, &ev, K_NO_WAIT);

    /* Defer processing to worker thread */
    k_work_submit(&raw_work);
}

static void isr_a(const struct device *port, struct gpio_callback *cb, uint32_t pins)
{
    ARG_UNUSED(port);
    ARG_UNUSED(cb);
    ARG_UNUSED(pins);
    gpio_isr_common(BUTTON_A, &button_a);
}

static void isr_b(const struct device *port, struct gpio_callback *cb, uint32_t pins)
{
    ARG_UNUSED(port);
    ARG_UNUSED(cb);
    ARG_UNUSED(pins);
    gpio_isr_common(BUTTON_B, &button_b);
}

int button_init_interrupts(void)
{
    if (!device_is_ready(button_a.port) || !device_is_ready(button_b.port)) {
        printk("Button GPIO device not ready!\n");
        return -ENODEV;
    }

    int ret;

    ret = gpio_pin_configure_dt(&button_a, GPIO_INPUT);
    if (ret < 0) {
        printk("gpio_pin_configure_dt(A) failed: %d\n", ret);
        return ret;
    }

    ret = gpio_pin_configure_dt(&button_b, GPIO_INPUT);
    if (ret < 0) {
        printk("gpio_pin_configure_dt(B) failed: %d\n", ret);
        return ret;
    }

    /*
     * EDGE_BOTH is robust across boards.
     * We will ignore releases in the worker anyway.
     */
    ret = gpio_pin_interrupt_configure_dt(&button_a, GPIO_INT_EDGE_BOTH);
    if (ret < 0) {
        printk("gpio_pin_interrupt_configure_dt(A) failed: %d\n", ret);
        return ret;
    }

    ret = gpio_pin_interrupt_configure_dt(&button_b, GPIO_INT_EDGE_BOTH);
    if (ret < 0) {
        printk("gpio_pin_interrupt_configure_dt(B) failed: %d\n", ret);
        return ret;
    }

    gpio_init_callback(&cb_a, isr_a, BIT(button_a.pin));
    ret = gpio_add_callback(button_a.port, &cb_a);
    if (ret < 0) {
        printk("gpio_add_callback(A) failed: %d\n", ret);
        return ret;
    }

    gpio_init_callback(&cb_b, isr_b, BIT(button_b.pin));
    ret = gpio_add_callback(button_b.port, &cb_b);
    if (ret < 0) {
        printk("gpio_add_callback(B) failed: %d\n", ret);
        return ret;
    }

    last_press_ms_a = 0;
    last_press_ms_b = 0;

    return 0;
}

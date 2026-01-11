#include "speaker_driver.h"

#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>   /* NSEC_PER_SEC */

/* DT alias from your code */
#define SPEAKER_NODE DT_ALIAS(speaker_pwm)

#if !DT_NODE_HAS_STATUS(SPEAKER_NODE, okay)
#error "speaker-pwm alias not found. Check overlay: aliases { speaker-pwm = &speaker_pwm; };"
#endif


static const struct pwm_dt_spec speaker = PWM_DT_SPEC_GET(SPEAKER_NODE);
static bool speaker_ready;

int speaker_init(void)
{
    if (!device_is_ready(speaker.dev)) {
        printk("Speaker PWM device not ready!\n");
        speaker_ready = false;
        return -ENODEV;
    }

    speaker_ready = true;

    /* Ensure speaker is silent on init */
    (void)speaker_stop();

    return 0;
}

int speaker_stop(void)
{
    if (!speaker_ready) {
        return -ENODEV;
    }

    /* Any valid period is fine when pulse=0 (silent). Use 1ms. */
    return pwm_set_dt(&speaker, 1000000U /* 1 ms in ns */, 0U);
}

int speaker_play_tone(uint32_t freq_hz, uint32_t duration_ms)
{
    if (!speaker_ready) {
        return -ENODEV;
    }

    if (freq_hz == 0U) {
        /* Silence */
        int ret = speaker_stop();
        k_msleep(duration_ms);
        return ret;
    }

    /* Period in nanoseconds: 1/f */
    uint32_t period_ns = (uint32_t)(NSEC_PER_SEC / freq_hz);
    uint32_t pulse_ns  = period_ns / 2U; /* 50% duty cycle */

    int ret = pwm_set_dt(&speaker, period_ns, pulse_ns);
    if (ret < 0) {
        printk("pwm_set_dt failed (%d)\n", ret);
        return ret;
    }

    k_msleep(duration_ms);

    /* Turn off after tone */
    ret = pwm_set_dt(&speaker, period_ns, 0U);
    return ret;
}

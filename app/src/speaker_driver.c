#include "speaker_driver.h"

#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

/* Use PWM0 directly */
static const struct device *pwm_dev;
static bool speaker_ready;

/* Default period for 500 Hz tone: 2000000 ns = 2 ms */
#define DEFAULT_BEEP_PERIOD_NS 2000000U

int speaker_init(void)
{
    pwm_dev = DEVICE_DT_GET(DT_NODELABEL(pwm0));
    
    if (!device_is_ready(pwm_dev)) {
        printk("Speaker PWM device not ready!\n");
        speaker_ready = false;
        return -ENODEV;
    }

    speaker_ready = true;
    printk("Speaker initialized (PWM0 on P0.00)\n");

    /* Ensure speaker is silent on init */
    speaker_stop();

    return 0;
}

int speaker_stop(void)
{
    if (!speaker_ready) {
        return -ENODEV;
    }

    /* Channel 0, period, 0 pulse = silent */
    return pwm_set(pwm_dev, 0, PWM_NSEC(DEFAULT_BEEP_PERIOD_NS), PWM_NSEC(0), 0);
}

int speaker_set_alarm(bool on)
{
    if (!speaker_ready) {
        printk("speaker_set_alarm: NOT READY!\n");
        return -ENODEV;
    }

    int ret;
    if (on) {
        /* 50% duty cycle for audible tone */
        ret = pwm_set(pwm_dev, 0, PWM_NSEC(DEFAULT_BEEP_PERIOD_NS), 
                      PWM_NSEC(DEFAULT_BEEP_PERIOD_NS / 2), 0);
        if (ret < 0) {
            printk("speaker_set_alarm ON failed: %d\n", ret);
        }
    } else {
        ret = pwm_set(pwm_dev, 0, PWM_NSEC(DEFAULT_BEEP_PERIOD_NS), PWM_NSEC(0), 0);
        if (ret < 0) {
            printk("speaker_set_alarm OFF failed: %d\n", ret);
        }
    }
    return ret;
}

int speaker_start_tone(uint32_t freq_hz)
{
    if (!speaker_ready) {
        return -ENODEV;
    }

    if (freq_hz == 0U) {
        return speaker_stop();
    }

    uint32_t period_ns = (uint32_t)(NSEC_PER_SEC / freq_hz);
    uint32_t pulse_ns  = period_ns / 2U;

    return pwm_set(pwm_dev, 0, PWM_NSEC(period_ns), PWM_NSEC(pulse_ns), 0);
}

int speaker_play_tone(uint32_t freq_hz, uint32_t duration_ms)
{
    if (!speaker_ready) {
        return -ENODEV;
    }

    if (freq_hz == 0U) {
        int ret = speaker_stop();
        k_msleep(duration_ms);
        return ret;
    }

    uint32_t period_ns = (uint32_t)(NSEC_PER_SEC / freq_hz);
    uint32_t pulse_ns  = period_ns / 2U;

    int ret = pwm_set(pwm_dev, 0, PWM_NSEC(period_ns), PWM_NSEC(pulse_ns), 0);
    if (ret < 0) {
        printk("pwm_set failed (%d)\n", ret);
        return ret;
    }

    k_msleep(duration_ms);

    return pwm_set(pwm_dev, 0, PWM_NSEC(period_ns), PWM_NSEC(0), 0);
}

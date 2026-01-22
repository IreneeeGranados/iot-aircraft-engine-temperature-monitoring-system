#include "speaker_driver.h"

#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

/* Get PWM device from device tree using the alias (like microbit_sender) */
static const struct pwm_dt_spec pwm_buzzer = PWM_DT_SPEC_GET(DT_ALIAS(pwm_buzzer));
static bool speaker_ready;

/* Default period for 500 Hz tone: 2000000 ns = 2 ms */
#define DEFAULT_BEEP_PERIOD_NS 2000000U

int speaker_init(void)
{
    if (!pwm_is_ready_dt(&pwm_buzzer)) {
        printk("Speaker PWM device not ready!\n");
        speaker_ready = false;
        return -ENODEV;
    }

    speaker_ready = true;
    printk("Speaker initialized (PWM1 on P0.00 - internal speaker)\n");

    /* Ensure speaker is silent on init */
    speaker_stop();

    return 0;
}

int speaker_stop(void)
{
    if (!speaker_ready) {
        return -ENODEV;
    }

    /* Period with 0 pulse = silent */
    return pwm_set_dt(&pwm_buzzer, DEFAULT_BEEP_PERIOD_NS, 0);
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
        ret = pwm_set_dt(&pwm_buzzer, DEFAULT_BEEP_PERIOD_NS, DEFAULT_BEEP_PERIOD_NS / 2);
        if (ret < 0) {
            printk("speaker_set_alarm ON failed: %d\n", ret);
        }
    } else {
        ret = pwm_set_dt(&pwm_buzzer, DEFAULT_BEEP_PERIOD_NS, 0);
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

    return pwm_set_dt(&pwm_buzzer, period_ns, pulse_ns);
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

    int ret = pwm_set_dt(&pwm_buzzer, period_ns, pulse_ns);
    if (ret < 0) {
        printk("pwm_set_dt failed (%d)\n", ret);
        return ret;
    }

    k_msleep(duration_ms);

    return pwm_set_dt(&pwm_buzzer, period_ns, 0);
}

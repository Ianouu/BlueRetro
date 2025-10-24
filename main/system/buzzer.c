/*
 * Copyright (c) 2025
 * SPDX-License-Identifier: Apache-2.0
 *
 * Simple passive buzzer driver using LEDC PWM (ESP-IDF).
 * Designed not to conflict with existing LED usage:
 * - Uses LEDC HIGH_SPEED mode
 * - Uses TIMER_2 and CHANNEL_3 by default
 */

#include "buzzer.h"

#include <stdio.h>
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "esp_timer.h"

static int s_buzzer_gpio = -1;
static bool s_active_high = true;
static bool s_inited = false;

static const ledc_mode_t     s_mode = LEDC_HIGH_SPEED_MODE;
static const ledc_timer_t    s_timer = LEDC_TIMER_2;
static const ledc_channel_t  s_channel = LEDC_CHANNEL_3;
static const ledc_timer_bit_t s_res = LEDC_TIMER_10_BIT; /* 10-bit -> 1024 levels */

static esp_timer_handle_t s_oneshot_timer = NULL;

static inline uint32_t buzzer_max_duty(void) {
    return (1u << s_res) - 1u;
}

static void buzzer_oneshot_cb(void* arg) {
    (void)arg;
    /* Stop PWM and set idle level according to polarity */
    if (s_inited) {
        /* idle_level: 0 for active-high, 1 for active-low */
        ledc_stop(s_mode, s_channel, s_active_high ? 0 : 1);
    }
}

void buzzer_init(uint32_t gpio, bool active_high) {
    s_buzzer_gpio = (int)gpio;
    s_active_high = active_high;

    /* Configure LEDC timer (frequency will be set dynamically per beep) */
    ledc_timer_config_t timer_cfg = {
        .speed_mode       = s_mode,
        .duty_resolution  = s_res,
        .timer_num        = s_timer,
        .freq_hz          = 2000, /* default placeholder */
        .clk_cfg          = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&timer_cfg);

    /* Configure LEDC channel for the buzzer GPIO */
    ledc_channel_config_t ch_cfg = {
        .gpio_num   = s_buzzer_gpio,
        .speed_mode = s_mode,
        .channel    = s_channel,
        .intr_type  = LEDC_INTR_DISABLE,
        .timer_sel  = s_timer,
        .duty       = 0, /* idle */
        .hpoint     = 0,
        .flags      = { .output_invert = 0 },
    };
    ledc_channel_config(&ch_cfg);

    /* Ensure idle level is correct when stopped */
    ledc_stop(s_mode, s_channel, s_active_high ? 0 : 1);

    if (s_oneshot_timer == NULL) {
        const esp_timer_create_args_t oneshot_args = {
            .callback = &buzzer_oneshot_cb,
            .arg = NULL,
            .name = "buzzer_oneshot"
        };
        esp_timer_create(&oneshot_args, &s_oneshot_timer);
    }

    s_inited = true;
}

void buzzer_beep(uint32_t freq_hz, uint32_t duration_ms) {
    if (!s_inited || s_buzzer_gpio < 0) {
        return;
    }

    /* Configure frequency for this beep */
    ledc_set_freq(s_mode, s_timer, freq_hz);

    /* 50% duty for passive buzzers */
    const uint32_t duty = buzzer_max_duty() / 2u;
    ledc_set_duty(s_mode, s_channel, duty);
    ledc_update_duty(s_mode, s_channel);

    /* (Re)start oneshot timer to stop the beep */
    if (s_oneshot_timer) {
        esp_timer_stop(s_oneshot_timer); /* safe if not running */
        esp_timer_start_once(s_oneshot_timer, (uint64_t)duration_ms * 1000ULL);
    }
}

void buzzer_stop(void) {
    if (!s_inited) {
        return;
    }
    if (s_oneshot_timer) {
        esp_timer_stop(s_oneshot_timer);
    }
    ledc_stop(s_mode, s_channel, s_active_high ? 0 : 1);
}
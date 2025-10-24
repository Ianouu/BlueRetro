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
/* If your buzzer is ACTIVE (with internal oscillator), set s_is_passive = false to drive it with DC level. */
static bool s_is_passive = true;

static const ledc_mode_t     s_mode = LEDC_HIGH_SPEED_MODE;
static const ledc_timer_t    s_timer = LEDC_TIMER_2;
static const ledc_channel_t  s_channel = LEDC_CHANNEL_3;
static const ledc_timer_bit_t s_res = LEDC_TIMER_10_BIT; /* 10-bit -> 1024 levels */

static esp_timer_handle_t s_oneshot_timer = NULL;

/* Simple mode: no coalescing state to keep behavior predictable */

/* State used by simple mode handlers */
static bool s_running = false;
static uint32_t s_curr_freq_hz = 0;
static uint64_t s_beep_end_us = 0;


static inline uint32_t buzzer_max_duty(void) {
    return (1u << s_res) - 1u;
}

static void buzzer_oneshot_cb(void* arg) {
    (void)arg;
    /* Smoothly ramp down to 0% and keep PWM running to avoid audible ticks */
    if (s_inited) {
        (void)ledc_set_fade_time_and_start(s_mode, s_channel, 0, 3 /* ms */, LEDC_FADE_NO_WAIT);
        /* Safety: ensure 0% after fade window */
        ledc_set_duty(s_mode, s_channel, 0);
        ledc_update_duty(s_mode, s_channel);
    }
    s_running = false;
    s_curr_freq_hz = 0;
    s_beep_end_us = 0;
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

    /* Ensure idle level is quiet (0% duty) without stopping PWM to avoid ticks */
    ledc_set_duty(s_mode, s_channel, 0);
    ledc_update_duty(s_mode, s_channel);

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

void buzzer_set_type(bool is_passive) {
    s_is_passive = is_passive;
}

void buzzer_beep(uint32_t freq_hz, uint32_t duration_ms) {
    if (!s_inited || s_buzzer_gpio < 0 || duration_ms == 0) {
        return;
    }

    const uint64_t now_us = (uint64_t)esp_timer_get_time();
    const uint64_t new_end_us = now_us + (uint64_t)duration_ms * 1000ULL;

    if (!s_is_passive) {
        /* ACTIVE buzzer: drive constant ON (no PWM), frequency ignored. */
        s_curr_freq_hz = 0;
        s_running = true;
        s_beep_end_us = new_end_us;

        /* Set ON level via LEDC idle output */
        ledc_stop(s_mode, s_channel, s_active_high ? 1 : 0);

        if (s_oneshot_timer) {
            esp_timer_stop(s_oneshot_timer);
            const uint64_t dur_us = (uint64_t)duration_ms * 1000ULL;
            esp_timer_start_once(s_oneshot_timer, dur_us);
        }
        return;
    }

    /* PASSIVE buzzer path (PWM tone) */
    if (freq_hz == 0) {
        return;
    }

    /* If already beeping, avoid restarting PWM: just update frequency (if changed)
       and extend the oneshot timer to the new end. This prevents "tic tic" artifacts. */
    if (s_running) {
        if (s_curr_freq_hz != freq_hz) {
            ledc_set_freq(s_mode, s_timer, freq_hz);
            s_curr_freq_hz = freq_hz;
        }
        s_beep_end_us = (new_end_us > s_beep_end_us) ? new_end_us : s_beep_end_us;

        if (s_oneshot_timer) {
            esp_timer_stop(s_oneshot_timer);
            const uint64_t remain_us = (s_beep_end_us > (uint64_t)esp_timer_get_time())
                                     ? (s_beep_end_us - (uint64_t)esp_timer_get_time())
                                     : 1000ULL; /* at least 1 ms */
            esp_timer_start_once(s_oneshot_timer, remain_us);
        }
        return;
    }

    /* First start or after completion: configure PWM fresh */
    ledc_set_freq(s_mode, s_timer, freq_hz);

    /* 50% duty for passive buzzers. Start from 0 and ramp quickly to avoid "ticks". */
    const uint32_t duty = buzzer_max_duty() / 2u;
    /* Ensure we start from 0% */
    ledc_set_duty(s_mode, s_channel, 0);
    ledc_update_duty(s_mode, s_channel);
    /* Quick fade to target duty (requires ledc_fade_func_install called once elsewhere, done by err_led_init) */
    (void)ledc_set_fade_time_and_start(s_mode, s_channel, duty, 3 /*ms*/, LEDC_FADE_NO_WAIT);

    s_running = true;
    s_curr_freq_hz = freq_hz;
    s_beep_end_us = new_end_us;

    if (s_oneshot_timer) {
        const uint64_t dur_us = (uint64_t)duration_ms * 1000ULL;
        esp_timer_stop(s_oneshot_timer); /* safe if not running */
        esp_timer_start_once(s_oneshot_timer, dur_us);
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
    s_running = false;
    s_curr_freq_hz = 0;
    s_beep_end_us = 0;
}


/* Melodies are defined in a separate TU to keep constants in rodata once */
#include "buzzer_melodies.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* Blocking melody player built atop non-blocking buzzer_beep.
 * pause_ms: inter-note pause when legato == false.
 * legato: when true, play next note immediately without extra pause.
 */
void playMelody(const Note* melody, int numNotes, int pause_ms, bool legato) {
    if (!melody || numNotes <= 0) {
        return;
    }
    for (int i = 0; i < numNotes; i++) {
        const uint32_t f = melody[i].freq_hz;
        const uint32_t d = melody[i].duration_ms;

        if (f == 0 || d == 0) {
            // Rest: just wait the duration
            if (d) {
                vTaskDelay(pdMS_TO_TICKS(d));
            }
        } else {
            // Trigger tone then wait for its duration
            buzzer_beep(f, d);
            vTaskDelay(pdMS_TO_TICKS(d));
        }

        if (!legato && pause_ms > 0) {
            vTaskDelay(pdMS_TO_TICKS(pause_ms));
        }
    }
}

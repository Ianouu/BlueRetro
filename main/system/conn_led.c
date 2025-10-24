/*
 * Connection LEDs for P1 and P2 (ESP32 DevKitV1)
 * P1 LED: D2 (GPIO2)
 * P2 LED: D4 (GPIO4)
 *
 * Uses LEDC PWM with independent timer/channel to avoid conflicts:
 * - err_led uses LEDC TIMER_0 / CHANNEL_0
 * - buzzer uses LEDC TIMER_2 / CHANNEL_3
 * - connection LEDs use LEDC TIMER_1 / CHANNEL_1 and CHANNEL_2
 */
#include "conn_led.h"

#include "gpio.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* LEDC configuration for connection LEDs */
#define CONN_LED_LEDC_MODE   LEDC_HIGH_SPEED_MODE
#define CONN_LED_LEDC_TIMER  LEDC_TIMER_1
#define CONN_LED_LEDC_CH_P1  LEDC_CHANNEL_1
#define CONN_LED_LEDC_CH_P2  LEDC_CHANNEL_2
#define CONN_LED_LEDC_RES    LEDC_TIMER_13_BIT
#define CONN_LED_LEDC_FREQ_HZ 2000 /* pleasant PWM for visible fade without flicker */

static inline uint32_t conn_led_max_duty(void) {
    return (1u << CONN_LED_LEDC_RES) - 1u;
}

static const ledc_channel_t s_conn_led_channels[2] = { CONN_LED_LEDC_CH_P1, CONN_LED_LEDC_CH_P2 };
static const int s_conn_led_pins[2] = { CONN_LED_P1_GPIO, CONN_LED_P2_GPIO };

/* Per-port polarity (active high/low), defaults chosen for common DevKitV1 wiring:
   - GPIO2 (D2) is often active LOW for onboard LED, so default 0
   - GPIO4 (D4) default active HIGH */
static const uint8_t s_active_high[2] = { CONN_LED_P1_ACTIVE_HIGH, CONN_LED_P2_ACTIVE_HIGH };

static inline uint32_t duty_on_for_port(int i) {
    return s_active_high[i] ? conn_led_max_duty() : 0;
}
static inline uint32_t duty_off_for_port(int i) {
    return s_active_high[i] ? 0 : conn_led_max_duty();
}

void conn_leds_init(void) {
    /* Pre-configure pins as GPIO outputs at OFF level to avoid power-on glitches */
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << CONN_LED_P1_GPIO) | (1ULL << CONN_LED_P2_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = false,
        .pull_down_en = false,
        .intr_type = GPIO_INTR_DISABLE,
    };
    (void)gpio_config_iram(&cfg);
    /* OFF level by polarity (active high => level 0, active low => level 1) */
    for (int i = 0; i < 2; i++) {
        int pin = s_conn_led_pins[i];
        int off_level = s_active_high[i] ? 0 : 1;
        (void)gpio_set_level_iram((gpio_num_t)pin, off_level);
    }

    /* Configure LEDC timer for connection LEDs */
    ledc_timer_config_t tcfg = {
        .speed_mode       = CONN_LED_LEDC_MODE,
        .duty_resolution  = CONN_LED_LEDC_RES,
        .timer_num        = CONN_LED_LEDC_TIMER,
        .freq_hz          = CONN_LED_LEDC_FREQ_HZ,
        .clk_cfg          = LEDC_AUTO_CLK,
    };
    (void)ledc_timer_config(&tcfg);

    /* Configure both channels, default OFF */
    for (int i = 0; i < 2; i++) {
        ledc_channel_config_t ccfg = {
            .gpio_num   = s_conn_led_pins[i],
            .speed_mode = CONN_LED_LEDC_MODE,
            .channel    = s_conn_led_channels[i],
            .intr_type  = LEDC_INTR_DISABLE,
            .timer_sel  = CONN_LED_LEDC_TIMER,
            .duty       = 0, /* set real OFF level just after config */
            .hpoint     = 0,
            .flags      = { .output_invert = 0 },
        };
        (void)ledc_channel_config(&ccfg);

        /* Ensure default OFF level according to polarity */
        (void)ledc_set_duty(CONN_LED_LEDC_MODE, s_conn_led_channels[i], duty_off_for_port(i));
        (void)ledc_update_duty(CONN_LED_LEDC_MODE, s_conn_led_channels[i]);
    }

    /* Note: ledc_fade_func_install(0) is already called by err_led_init().
       If not, fades will still work with blocking duty updates below. */

    /* Perform a default boot fade (fade-in then fade-out) */
    conn_leds_boot_fade(400, 400, 120);
}

void conn_leds_boot_fade(uint32_t up_ms, uint32_t down_ms, uint32_t hold_ms) {
    /* Fade-in both LEDs according to their polarity */
    for (int i = 0; i < 2; i++) {
        (void)ledc_set_fade_time_and_start(CONN_LED_LEDC_MODE, s_conn_led_channels[i], duty_on_for_port(i), up_ms, LEDC_FADE_NO_WAIT);
    }
    vTaskDelay(pdMS_TO_TICKS(up_ms + hold_ms));

    /* Fade-out both LEDs */
    for (int i = 0; i < 2; i++) {
        (void)ledc_set_fade_time_and_start(CONN_LED_LEDC_MODE, s_conn_led_channels[i], duty_off_for_port(i), down_ms, LEDC_FADE_NO_WAIT);
    }
    vTaskDelay(pdMS_TO_TICKS(down_ms));
}

void conn_led_set(uint8_t port, bool on) {
    if (port > 1) {
        return;
    }
    const uint32_t duty = on ? duty_on_for_port(port) : duty_off_for_port(port);
    (void)ledc_set_duty(CONN_LED_LEDC_MODE, s_conn_led_channels[port], duty);
    (void)ledc_update_duty(CONN_LED_LEDC_MODE, s_conn_led_channels[port]);
}
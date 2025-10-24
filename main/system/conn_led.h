/*
 * Connection LEDs for P1 and P2 (ESP32 DevKitV1)
 * User-selected pins:
 *  - P1 LED on D2  -> GPIO2
 *  - P2 LED on D4  -> GPIO4
 *
 * Note: GPIO2 and GPIO4 are strapping-capable pins on ESP32. Using them
 * for output after boot is fine on typical DevKitV1 boards.
 */
#ifndef _CONN_LED_H_
#define _CONN_LED_H_

#include <stdint.h>
#include <stdbool.h>

/* Mapping from board labels to ESP32 GPIO numbers */
#ifndef CONN_LED_P1_GPIO
#define CONN_LED_P1_GPIO 4   /* D4 */
#endif

#ifndef CONN_LED_P2_GPIO
#define CONN_LED_P2_GPIO 13   /* D13 */
#endif

/* Per-port polarity (default tuned for ESP32 DevKitV1)
 * - GPIO2 (D2, onboard LED) is usually ACTIVE LOW -> 0
 * - GPIO4 (D4) is ACTIVE HIGH -> 1
 */
#ifndef CONN_LED_P1_ACTIVE_HIGH
#define CONN_LED_P1_ACTIVE_HIGH 1
#endif
#ifndef CONN_LED_P2_ACTIVE_HIGH
#define CONN_LED_P2_ACTIVE_HIGH 1
#endif

/* Initialize both LEDs (as outputs/PWM, default OFF) */
void conn_leds_init(void);

/* Startup animation: fade-in then fade-out both LEDs */
void conn_leds_boot_fade(uint32_t up_ms, uint32_t down_ms, uint32_t hold_ms);

/* Set LED state for port (0 = P1, 1 = P2), on=true lights LED */
void conn_led_set(uint8_t port, bool on);

#endif /* _CONN_LED_H_ */
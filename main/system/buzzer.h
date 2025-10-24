/*
 * Copyright (c) 2025, Buzzer module for BlueRetro
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _BUZZER_H_
#define _BUZZER_H_

#include <stdint.h>
#include <stdbool.h>

/* Initialize the buzzer on a given GPIO.
 * active_high: true if logic high enables the buzzer (default for most designs).
 */
void buzzer_init(uint32_t gpio, bool active_high);

/* Non-blocking beep: start PWM at freq_hz for duration_ms (50% duty typical).
 * If a beep is already running, it will be restarted with the new parameters.
 */
void buzzer_beep(uint32_t freq_hz, uint32_t duration_ms);

/* Stop the buzzer immediately (set output to idle level). */
void buzzer_stop(void);

#endif /* _BUZZER_H_ */
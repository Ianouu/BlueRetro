/*
 * Copyright (c) 2025, Buzzer module for BlueRetro
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _BUZZER_H_
#define _BUZZER_H_

#include <stdint.h>
#include <stdbool.h>
#define BUZZER_GPIO 18

/* Simple musical note representation for melody playback */
typedef struct {
    uint16_t freq_hz;     /* Frequency in Hz (0 = rest) */
    uint16_t duration_ms; /* Duration in milliseconds */
} Note;

/* Initialize the buzzer on a given GPIO.
 * active_high: true if logic high enables the buzzer (default for most designs).
 */
void buzzer_init(uint32_t gpio, bool active_high);

/* Optional: set buzzer type at runtime.
 * is_passive = true  -> passive buzzer (PWM tone)
 * is_passive = false -> active buzzer (DC level)
 */
void buzzer_set_type(bool is_passive);

/* Non-blocking beep: start PWM at freq_hz for duration_ms (50% duty typical).
 * If a beep is already running, it will be restarted with the new parameters.
 */
void buzzer_beep(uint32_t freq_hz, uint32_t duration_ms);

/* Stop the buzzer immediately (set output to idle level). */
void buzzer_stop(void);

/* Play a blocking melody composed of notes.
 * pause_ms: extra pause inserted between notes when legato == false (staccato).
 * legato: when true, no extra pause is inserted between notes.
 */
void playMelody(const Note* melody, int numNotes, int pause_ms, bool legato);

/* Built-in melodies provided by the driver (length provided as separate symbol) */
extern const Note buzzer_melody_startup[];
extern const int buzzer_melody_startup_len;

#endif /* _BUZZER_H_ */
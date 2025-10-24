/*
 * Buzzer melodies (const data in flash/rodata)
 * Place all shared melodies here as const arrays so they are linked once.
 */
#ifndef _BUZZER_MELODIES_H_
#define _BUZZER_MELODIES_H_

#include "buzzer.h"

/* Built-in melodies (keep in a single TU as const so they live in rodata/flash) */
extern const Note buzzer_melody_startup[];
extern const int  buzzer_melody_startup_len;

extern const Note buzzer_melody_shutdown[];
extern const int  buzzer_melody_shutdown_len;

extern const Note buzzer_melody_connected_p1[];
extern const int  buzzer_melody_connected_p1_len;

extern const Note buzzer_melody_deconnected_p1[];
extern const int  buzzer_melody_deconnected_p1_len;

extern const Note buzzer_melody_connected_p2[];
extern const int  buzzer_melody_connected_p2_len;

extern const Note buzzer_melody_deconnected_p2[];
extern const int  buzzer_melody_deconnected_p2_len;

#endif /* _BUZZER_MELODIES_H_ */
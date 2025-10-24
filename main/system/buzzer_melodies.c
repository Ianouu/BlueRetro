/*
 * Buzzer melodies definitions (kept as const so they live in .rodata/flash)
 * Centralize all shared melodies here.
 */
#include "buzzer_melodies.h"

const Note buzzer_melody_startup[] = {
    {1047, 75}, {1319, 75}, {1568, 175}
};
const int buzzer_melody_startup_len = (int)(sizeof(buzzer_melody_startup) / sizeof(buzzer_melody_startup[0]));

const Note buzzer_melody_shutdown[] = {
    {1568, 75}, {1319, 75}, {1047, 175}
};
const int buzzer_melody_shutdown_len = (int)(sizeof(buzzer_melody_shutdown) / sizeof(buzzer_melody_shutdown[0]));

const Note buzzer_melody_connected_p1[] = {
    {1047, 75}, {0, 5}, {1568, 75}
};
const int buzzer_melody_connected_p1_len = (int)(sizeof(buzzer_melody_connected_p1) / sizeof(buzzer_melody_connected_p1[0]));

const Note buzzer_melody_deconnected_p1[] = {
    {1568, 75}, {0, 5}, {1047, 75}
};
const int buzzer_melody_deconnected_p1_len = (int)(sizeof(buzzer_melody_deconnected_p1) / sizeof(buzzer_melody_deconnected_p1[0]));

const Note buzzer_melody_connected_p2[] = {
    {523, 75}, {0, 5}, {784, 75}
};
const int buzzer_melody_connected_p2_len = (int)(sizeof(buzzer_melody_connected_p2) / sizeof(buzzer_melody_connected_p2[0]));

const Note buzzer_melody_deconnected_p2[] = {
    {784, 75}, {0, 5}, {523, 75}
};
const int buzzer_melody_deconnected_p2_len = (int)(sizeof(buzzer_melody_deconnected_p2) / sizeof(buzzer_melody_deconnected_p2[0]));
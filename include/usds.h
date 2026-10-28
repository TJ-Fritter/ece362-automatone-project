/**
 * Ultrasonic distance sensor (USDS) library for Automatone.
 *
 * @author Asmi Rudra (PUID:037573746) @anaglyph2
 */

#ifndef USDS_5829104736
#define USDS_5829104736

#include <stdbool.h>
#include <stdint.h>
#include "pico/types.h"

#define USDS_MIN_MM 50
#define USDS_MAX_MM 500

typedef enum {
    USDS_LEFT, USDS_RIGHT
} usds_sensor;

void usds_init(uint left_trig, uint left_echo, uint right_trig, uint right_echo); // hardcode pins?
void usds_start(); // alternates pinging left and right sensors
void usds_stop();

bool usds_hand_detected(usds_sensor s);
uint16_t usds_get_mm(usds_sensor s); // between USDS_MIN_MM and USDS_MAX_MM
float usds_get_normalized(usds_sensor s); // 0 (closest) to 1 (farthest)

#endif
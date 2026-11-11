/**
 * Ultrasonic distance sensor (USDS) library for Automatone.
 *
 * @author Asmi Rudra (PUID:037573746) @anaglyph2
 */

#include "usds.h"

#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "usds.pio.h" // generated from usds.pio by pioasm at build time

#define USDS_PIO pio0
#define USDS_PIO_CLOCK_HZ 2000000 // 2 MHz means one PIO loop = 1 us
#define USDS_PING_PERIOD_MS 20 // time between pings in ms
#define USDS_PING_BOTH 0 // 1 = fire both sensors together, 0 = alternate
#define USDS_NO_ECHO 0xFFFFFFFFu  // What the PIO sends back on a timeout

#define USDS_TIMEOUT_US (((USDS_MAX_MM + 50) * 58) / 10)
#define USDS_ALPHA 0.5f

static uint usds_sm[2]; // state machine number for each sensor
static uint usds_offset; // program location in PIO memory
static repeating_timer_t usds_timer;
static usds_sensor usds_next = USDS_LEFT;

static volatile uint16_t usds_mm[2];
static volatile bool usds_detected[2];
static bool usds_busy[2];
static float usds_filtered[2];
static bool usds_timer_running = false;

// private functions

static void usds_pio_setup(usds_sensor s, uint trig_pin, uint echo_pin) {
    uint sm = pio_claim_unused_sm(USDS_PIO, true); // true = stop with an error if none free
    usds_sm[s] = sm;

    pio_gpio_init(USDS_PIO, trig_pin);
    pio_gpio_init(USDS_PIO, echo_pin);
    pio_sm_set_consecutive_pindirs(USDS_PIO, sm, trig_pin, 1, true); // TRIG = output
    pio_sm_set_consecutive_pindirs(USDS_PIO, sm, echo_pin, 1, false); // ECHO = input

    pio_sm_config c = usds_program_get_default_config(usds_offset);
    sm_config_set_set_pins(&c, trig_pin, 1); // "set pins" -> TRIG
    sm_config_set_in_pins(&c, echo_pin); // "wait 0 pin 0" -> ECHO
    sm_config_set_jmp_pin(&c, echo_pin); // "jmp pin" -> ECHO
    sm_config_set_clkdiv(&c, (float)clock_get_hz(clk_sys) / USDS_PIO_CLOCK_HZ); // set tick speed to 0.5 us

    pio_sm_init(USDS_PIO, sm, usds_offset, &c);
    pio_sm_set_enabled(USDS_PIO, sm, true);
}


static bool usds_x_to_mm(uint32_t x, uint16_t *mm) {
    if (x == USDS_NO_ECHO) return false;
    uint32_t echo_time = USDS_TIMEOUT_US - x; // time in us from ping to echo
    *mm = (uint16_t)((echo_time * 10) / 58);
    return true;
}

// TODO: returns the smoothed distance for one sensor
static uint16_t usds_filter(usds_sensor s, uint16_t new_mm) {
    if (!usds_detected[s]) {
        usds_filtered[s] = new_mm;
    } else {
        usds_filtered[s] = USDS_ALPHA * new_mm + (1 - USDS_ALPHA) * usds_filtered[s];
    }
    return (uint16_t)(usds_filtered[s]+0.5f); // round to nearest integer
}

static void usds_update(usds_sensor s, uint32_t x) {
    uint16_t dist;
    if (usds_x_to_mm(x, &dist)) {
        usds_mm[s] = usds_filter(s, dist);
        usds_detected[s] = true;
    } else {
        usds_detected[s] = false;
    }
}

static bool usds_read_result(usds_sensor s, uint32_t *x) {
    if (pio_sm_is_rx_fifo_empty(USDS_PIO, usds_sm[s])) return false;
    *x = pio_sm_get(USDS_PIO, usds_sm[s]);
    usds_busy[s] = false;
    return true;
}

static void usds_ping(usds_sensor s) {
    if (usds_busy[s]) return;
    usds_busy[s] = true;
    pio_sm_put(USDS_PIO, usds_sm[s], USDS_TIMEOUT_US);
}

static bool usds_timer_callback(repeating_timer_t *rt) {
    (void)rt; // unused

    uint32_t l, r;
    if (usds_read_result(USDS_LEFT, &l)) usds_update(USDS_LEFT, l);
    if (usds_read_result(USDS_RIGHT, &r)) usds_update(USDS_RIGHT, r);

    if (USDS_PING_BOTH) {
        usds_ping(USDS_LEFT);
        usds_ping(USDS_RIGHT);
    } else {
        usds_ping(usds_next);
        usds_next = (usds_next == USDS_LEFT) ? USDS_RIGHT : USDS_LEFT;
    }
    return true; // keep repeating
}

// public functions

void usds_init(uint left_trig, uint left_echo, uint right_trig, uint right_echo) {
    usds_offset = pio_add_program(USDS_PIO, &usds_program);
    usds_pio_setup(USDS_LEFT, left_trig, left_echo);
    usds_pio_setup(USDS_RIGHT, right_trig, right_echo);
}

void usds_start() {
    if (!usds_timer_running) {
        usds_timer_running = add_repeating_timer_ms(-USDS_PING_PERIOD_MS, usds_timer_callback, NULL, &usds_timer);
    }
}

void usds_stop() {
    if (usds_timer_running) {
        cancel_repeating_timer(&usds_timer);
        usds_timer_running = false;
    }
}

bool usds_hand_detected(usds_sensor s) {
    if (s != USDS_LEFT && s != USDS_RIGHT) return false;
    return usds_detected[s];
}

uint16_t usds_get_mm(usds_sensor s) {
    if (s != USDS_LEFT && s != USDS_RIGHT) return 0;
    return usds_mm[s];
}

float usds_get_normalized(usds_sensor s) {
    if (s != USDS_LEFT && s != USDS_RIGHT) return 0.0f;
    if (usds_detected[s]) {
        float normalized = ((float)usds_mm[s] - USDS_MIN_MM) / (float)(USDS_MAX_MM - USDS_MIN_MM);
        if (normalized < 0.0f) normalized = 0.0f;
        if (normalized > 1.0f) normalized = 1.0f;
        return normalized;
    }
    return 0.0f;
}
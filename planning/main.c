/**
 * 
 * This was the original plan for main, may fix in the future
 * 
 * @brief Theremin like instrument project by the Automatone ECE362 team.
 * 
 * This project uses an RP2350 and ultrasonic distance sensors to play a musical
 * tone. This tone can have different voices. This project also integrates an
 * optional microSD card which can be used to store and recall user-generated
 * music.
 * 
 * Project Objectives:
 * 
 * An ability to use SPI to
 * communicate with the SD card reader attached to the TFT LCD display to store and recall songs.
 * 
 * An ability to use SPI to
 * communicate with the TFT LCD display with information on the current note, such as note name, frequency, current volume, and/or the visual shape of the waveform.
 * 
 * An ability to use PWM to
 * synthesize an audio waveform to play a specific note (primary) frequency and timbre (overtones and waveforms).
 * 
 * An ability to use PIO to
 * trigger and read the response from an ultrasonic sensor used to play the device.
 * 
 * @authors
 * Sunny Chung      (PUID:0034590482) @SunnyChung291
 * TJ Fritter       (PUID: 037526310) @TJ-Fritter
 * Ashley Rashidian (PUID: 038094146) @ashleyyrene
 * Asmi Rudra       (PUID: 037573746) @anaglyph2
 */

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "pico/stdlib.h"
#include "main.h"
#include "settings.h"
#include "audio.h"
#include "files.h"
#include "gui.h"
// #include "lcd.h"
#include "usds.h"

DeviceMode g_mode = MODE_INSTRUMENT;

/* ==================== \/ QUICK ACTIONS \/ ==================== */


static void quick_action_none() {}

static void quick_action_toggle_autotune() {}
static void quick_action_start_recording() {}
static void quick_action_stop_recording() {}
static void quick_action_cycle_waveform() {}


/* ==================== /\ QUICK ACTIONS /\ ==================== */

/* ==================== \/ INSTRUMENT MODE \/ ==================== */

static double NOTE_BASE; // C0
static double NOTE_STEP;
float autotune(float freq) {

    int note = (log2f(freq) - NOTE_BASE) / NOTE_STEP;

    return exp2f(note * NOTE_STEP + NOTE_BASE);
}


void instrument_main() {
    /*
    
    TODO:
    Song recording

    */
    bool running = true;
    float norm_dist_l, norm_dist_r;
    float freq;

    audio_start();

    // Draw
    gui_instrument_draw_screen(440, 0, GUI_SINE_WAVE, g_settings.autotune, g_settings.recording, g_settings.accompaniment_name);

    while(running) {

        norm_dist_l = usds_get_normalized(USDS_LEFT);
        norm_dist_r = usds_get_normalized(USDS_RIGHT);

        if(usds_hand_detected(USDS_RIGHT)) {

            freq = norm_dist_r * (MAX_FREQ - MIN_FREQ) + MIN_FREQ;
            if(g_settings.autotune) freq = autotune(freq);
            audio_set_tone(freq);
            gui_instrument_draw_freq(freq);

            if(usds_hand_detected(USDS_LEFT)) {
                audio_set_volume(norm_dist_l);
                gui_instrument_draw_vol(norm_dist_l);
            }

            audio_play();
        }
        else {
            audio_pause();
            //TODO pause ind
        }

        if(g_mode != MODE_INSTRUMENT) running = false;
    }

    audio_stop();
}


/* ==================== /\ INSTRUMENT MODE /\ ==================== */

/* ==================== \/ SETTINGS MODE \/ ==================== */

void settings_main() {
    bool running = true;
    bool selected = false;

    g_settings.menu = &main_menu;

    // lcd_display_menu();

    while(running) {

        if(g_settings.menu->list_len > 0 && usds_hand_detected(USDS_RIGHT)) {

            g_settings.hover_i =
                usds_get_normalized(USDS_RIGHT) * g_settings.menu->list_len;
            if(g_settings.hover_i == g_settings.menu->list_len)
                g_settings.hover_i--;
        }

        if(
            usds_hand_detected(USDS_LEFT) &&
            usds_get_normalized(USDS_LEFT) <= USDS_NORM_SELECT_THRESH
        ) {
            if(!selected) {
                selected = true;
                g_settings.menu->items[g_settings.hover_i]->action();
            }
        }
        else selected = false;

        if(g_mode != MODE_SETTINGS) running = false;
    }
}


/* ==================== /\ SETTINGS MODE /\ ==================== */


void pb_mode_pin_callback(uint gpio, uint32_t events) {

    if(gpio == PB_MODE_PIN) {

        switch(g_mode) {
            case MODE_INSTRUMENT: g_mode = MODE_SETTINGS; break;
            case MODE_SETTINGS: g_mode = MODE_INSTRUMENT; break;
        }
    }

    else if(gpio == PB_QUICK_PIN) g_settings.quick_action();
}

void init_pbs() {

    gpio_init(PB_MODE_PIN);
    gpio_init(PB_QUICK_PIN);
    gpio_set_irq_enabled_with_callback(PB_MODE_PIN, GPIO_IRQ_EDGE_RISE, true, pb_mode_pin_callback);
    gpio_set_irq_enabled_with_callback(PB_QUICK_PIN, GPIO_IRQ_EDGE_RISE, true, pb_mode_pin_callback);
}


void main_init() {

    g_settings.quick_action = quick_action_none;
    g_settings.autotune = DEFAULT_AUTOTUNE_STATE;
    g_settings.recording = false;
    g_settings.accompaniment_name = NULL;
    g_settings.recording_names = NULL;
    g_settings.num_recording_names = 0;

    NOTE_STEP = (log2(440) - log2(220)) / 12;
    NOTE_BASE = log2(440) - 57 * NOTE_STEP;

    settings_init();
}


int main() {
    stdio_init_all();

    main_init();
    init_pbs();
    audio_init(SPEAKER_PIN);
    files_init();
    // lcd_init(&((lcd_pins_t) {
    //     .cs = LCD_CSn_PIN,
    //     .dc = LCD_DC_PIN,
    //     .reset = LCD_nRESET_PIN,
    //     .sck = LCD_SCK_PIN,
    //     .tx = LCD_TX_PIN
    // }));
    gui_init();
    usds_init(USDS_TRIGL_PIN, USDS_ECHOL_PIN, USDS_TRIGR_PIN, USDS_ECHOR_PIN);

    usds_start();

    while(true) {

        switch(g_mode) {
            case MODE_INSTRUMENT: instrument_main(); break;
            case MODE_SETTINGS: settings_main(); break;
        }
    }

    while(true); // Just in case
}

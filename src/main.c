/**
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
 * Sunny Chung (PUID:0034590482) @SunnyChung291
 * TJ Fritter (PUID:037526310) @TJ-Fritter
 * Ashley Rashidian (PUID:) @ashleyyrene
 * Asmi Rudra (PUID:037573746) @anaglyph2
 */

#include "pico/stdlib.h"


int main() {
    stdio_init_all();

    while(true) {
        printf("Hello world!\n");
        sleep_ms(1000);
    }
}

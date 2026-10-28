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
#include "audio.h"
#include "files.h"
#include "usds.h"

#define QFN80

#define PB_MODE_PIN 21
#define PB_QUICK_PIN 26
#define LCD_nRESET_PIN 3
#define LCD_DC_PIN 4
#define LCD_CSn_PIN 5
#define LCD_SCK_PIN 6
#define LCD_TX_PIN 7
#define SDC_RX_PIN 8
#define SDC_CSn_PIN 9
#define SDC_SCK_PIN 10
#define SDC_TX_PIN 11
#define SPEAKER_PIN 12
#define USDS_TRIGL_PIN 13
#define USDS_ECHOL_PIN 14
#define USDS_TRIGR_PIN 15
#define USDS_ECHOR_PIN 16

#ifdef QFN60
#define POT_OCT_PIN 27
#define POT_RANGE_PIN 28
#else ifdefined(QFN80)
#define POT_OCT_PIN 40
#define POT_RANGE_PIN 41
#endif


void instrument_main() {}


void settings_main() {}


int main() {
    stdio_init_all();

    audio_init(SPEAKER_PIN);
    files_init();
    usds_init(USDS_TRIGL_PIN, USDS_ECHOL_PIN, USDS_TRIGR_PIN, USDS_ECHOR_PIN);

    while(true) {
        
        
    }
}

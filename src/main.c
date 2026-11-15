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
 * Sunny Chung      (PUID:0034590482) @SunnyChung291
 * TJ Fritter       (PUID:037526310)  @TJ-Fritter
 * Ashley Rashidian (PUID:)  @ashleyyrene DONT EDIT THIS, ASHLEY  WE CAN ADD IT NEXT MEETING, GIT IS A NIGHTMARE
 * Asmi Rudra       (PUID:037573746)  @anaglyph2
 */

#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "audio.h"
#include "files.h"
#include "lcd.h"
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
#define SPEAKER_PIN 32//12
#define USDS_TRIGL_PIN 13
#define USDS_ECHOL_PIN 14
#define USDS_TRIGR_PIN 15
#define USDS_ECHOR_PIN 16

#if defined(QFN60)
#define POT_OCT_PIN 27
#define POT_RANGE_PIN 28
#elif defined(QFN80)
#define POT_OCT_PIN 41
#define POT_RANGE_PIN 42
#endif

#define MINF 261.63 // C4
#define MAXF 1046.5 // C6
#define MIND 10 // cm
#define MAXD 90 // cm


void instrument_main() {}


void settings_main() {}


int main() {
    stdio_init_all();

    audio_init(SPEAKER_PIN);
    // files_init();

    //sleep_ms(3000);   // TEMP for the SD demo: time to open the serial monitor
    //files_demo();     // TEMP: replace with files_init(); after the demo
    
    // lcd_init();
    // usds_init(USDS_TRIGL_PIN, USDS_ECHOL_PIN, USDS_TRIGR_PIN, USDS_ECHOR_PIN);

    audio_set_wave(AUDIO_SINE);

    gpio_init(USDS_TRIGL_PIN);
    gpio_init(USDS_ECHOL_PIN);
    gpio_set_dir(USDS_TRIGL_PIN, GPIO_OUT);
    gpio_put(USDS_TRIGL_PIN, 0);

    float r = log2f(MAXF) - log2f(MINF);
    float b = log2f(MINF);
    float d, n, f;
    int echo0, echo1;
    audio_play();
    while(true) {
        
        gpio_put(USDS_TRIGL_PIN, 1);
        sleep_us(10);
        gpio_put(USDS_TRIGL_PIN, 0);

        while(!gpio_get(USDS_ECHOL_PIN));
        echo0 = timer0_hw->timerawl;

        while(gpio_get(USDS_ECHOL_PIN));
        echo1 = timer0_hw->timerawl;

        d = (echo1 - echo0) / 54.f;
        printf("\nDistance: %7.2f\n", d);

        if(d >= MIND && d <= MAXD) {
            n = (d - MIND) / (MAXD - MIND) * r + b;
            f = exp2f(n);
            printf("Tone:     %7.2f\n", f);
            audio_set_tone(f);
        }

        else {
            printf("Tone:     %7.2f\n", 0.f);
            audio_set_tone(0);
        }

        sleep_ms(60);
    }

    while(true);
}

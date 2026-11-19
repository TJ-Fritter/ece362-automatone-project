
#include <stdio.h>
#include "pico/stdio.h"
#include "pico/stdlib.h"
#include "audio.h"
#include "files.h"
#include "lcd.h"
#include "usds.h"

#define MIN_FREQ 261.63f
#define MAX_FREQ 1046.5f


int main() {
    stdio_init_all();

    lcd_pins_t lcd_pins = {
        .reset = 3,
        .dc = 4,
        .cs = 5,
        .sck = 6,
        .tx = 7
    };

    usds_init(13, 14, 15, 16);
    audio_init(12);
    lcd_init(&lcd_pins);

    audio_set_wave(AUDIO_SINE);
    audio_set_tone(440);
    // audio_set_volume(1);

    files_demo();

    usds_start();
    audio_play();

    lcd_display_main_screen();

    while(true) {

        if(usds_hand_detected(USDS_LEFT)) printf("Left: %d\n", usds_get_mm(USDS_LEFT));
        if(usds_hand_detected(USDS_RIGHT)) printf("Right: %d\n", usds_get_mm(USDS_RIGHT));

        audio_set_tone((MAX_FREQ - MIN_FREQ) * usds_get_normalized(USDS_RIGHT) + MIN_FREQ);

        printf("Hello, World!\n");
        sleep_ms(30);
    }
}

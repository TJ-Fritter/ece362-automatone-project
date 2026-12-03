
#include <stdio.h>
#include <stdlib.h>
#include "pico/stdio.h"
// #include "pico/stdlib.h"
#include "automatoneconsts.h"
#include "audio.h"
#include "files.h"
#include "gui.h"
#include "usds.h"
#include <math.h>


bool files_en = false;
bool isrecording = false;
audio_song_t *song = NULL;


void pb_callback(__unused uint gpio, __unused uint32_t eventmask) {

    if(!files_en) {
        printf("File features are disabled.\n");
        return;
    }

    switch(gpio) {

        case PIN_PB_MODE:

            if(!song) {
                printf("Beginning Playback:\n");
                printf("ready: %s\n", files_ready() ? "true" : "false");
                uint8_t song_data[144000];
                size_t song_data_size;
                files_status_t status = files_read_song_bytes("demosong.ats", song_data, 144000, &song_data_size);
                printf("status: %s\n", files_status_str(status));
                if(status != FILES_OK) return;
                song = audio_load_song(song_data, song_data_size);
                audio_song_start(song);
                audio_song_play();
                gui_set_song_prog(0);
            }
            else {
                audio_song_stop();
                audio_free_song(song);
                song = NULL;
                gui_reset_song();
            }

            break;

        case PIN_PB_QUICK:

            isrecording = !isrecording;

            if(isrecording) {
                audio_record_start();
                audio_record_play();
            }

            else {
                audio_song_t *recording = audio_record_stop();
                size_t recording_data_size;
                uint8_t *recording_data = audio_save_song(&recording_data_size, recording);
                audio_free_song(recording);
                printf("Ending Recording\n");
                printf("ready: %s\n", files_ready() ? "true" : "false");
                files_status_t status = files_write_song_bytes("demosong.ats", recording_data, recording_data_size);
                free(recording_data);
                printf("status: %s\n", files_status_str(status));
            }

            gui_set_recording(isrecording);

        break;
    }
}

int main() {
    stdio_init_all();

    gpio_init(PIN_PB_QUICK);
    gpio_set_irq_enabled_with_callback(PIN_PB_QUICK, GPIO_IRQ_EDGE_RISE, true, pb_callback);

    gpio_init(PIN_PB_MODE);
    gpio_set_irq_enabled(PIN_PB_MODE, GPIO_IRQ_EDGE_RISE, true);

    audio_init();
    files_status_t status = files_init();
    if(status == FILES_OK) files_en = true;
    else printf("Files could not be initialized: %s\n", files_status_str(status));
    gui_init();
    usds_init(PIN_USDS_TRIGL, PIN_USDS_ECHOL, PIN_USDS_TRIGR, PIN_USDS_ECHOR);

    // files_demo();

    // printf("Files Test:\n");
    // printf("ready: %s\n", files_ready() ? "true" : "false");
    // files_status_t status = files_write_song("testsong.ast", "pretendthisisasong");
    // printf("status: %s\n", files_status_str(status));

    // gui_test();

    gui_set_autotune(false);
    gui_set_screen(GUI_INSTRUMENT_SCREEN);

    gui_set_freq(450);
    gui_set_freq(440);

    audio_set_wave(AUDIO_SINE);
    audio_start();

    usds_start();

    float freq = 0, vol = 0;
    while(true) {

        if(usds_hand_detected(USDS_LEFT)) {
            gui_set_inactive(false);
            vol = usds_get_normalized(USDS_LEFT);
            audio_set_volume(vol);
            if(isrecording) audio_record_append(freq, vol);
            audio_play();
            gui_set_vol(vol);
        }
        else {
            audio_pause();
            gui_set_inactive(true);
        }

        if(usds_hand_detected(USDS_RIGHT)) {
            freq = exp2f(/*(int)*/ (usds_get_normalized(USDS_RIGHT) * (NOTE_MAX - NOTE_MIN) + NOTE_MIN) * NOTE_STEP + NOTE_BASE);
            audio_set_tone(freq);
            gui_set_freq(freq);
        }

        if(song) {
            float prog = (float) audio_get_song_time() / audio_get_song_dur(song);
            if(!audio_song_is_playing()) {
                audio_free_song(song);
                song = NULL;
                gui_reset_song();
            }
            else gui_set_song_prog(prog);
        }

        // printf("Hello, World!\n");
        sleep_ms(10);
    }
}


#ifndef GUI_4765628291
#define GUI_4765628291

#include "pico/stdlib.h"

typedef enum { GUI_INSTRUMENT_SCREEN, GUI_SETTINGS_SCREEN } gui_screen;

typedef enum {
    GUI_SINE_WAVE, GUI_SQUARE_WAVE, GUI_TRIANGLE_WAVE, GUI_SAWTOOTH_WAVE
} gui_wave;

void gui_init();

void gui_set_screen(gui_screen screen);

void gui_set_freq(float freq);
void gui_set_vol(float vol);
void gui_set_inactive(bool inactive);
void gui_set_wave(gui_wave wave);
void gui_set_autotune(bool autotune);
void gui_set_recording(bool recording);
void gui_set_song_prog(float prog);
void gui_reset_song();

void gui_set_menu_title(const char *title);
void gui_set_menu_items(size_t len, const char **items);
void gui_set_selected(size_t selected);

#endif

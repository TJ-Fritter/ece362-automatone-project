
#include <stdio.h>
#include "automatoneconsts.h"
#include "lcd.h"
#include "wavebmpimg.h"
#include "gui.h"
#include <math.h>

#define _GUI_BLACK      0x0000 //   0,   0,   0
#define _GUI_WHITE      0xFFFF // 255, 255, 255
#define _GUI_GRAY       0x7BEF // 127, 127, 127
#define _GUI_DARK_GRAY  0x39E7 //  63,  63,  63
#define _GUI_RED        0xF800 // 255,   0,   0
#define _GUI_DARK_RED   0x7800 // 127,   0,   0
#define _GUI_GREEN      0x07E0 //   0, 255,   0
#define _GUI_LIGHT_BLUE 0x39FF //  63,  63, 255

static const char *_GUI_NOTE_TEXT[] = {
    "C 0", "C#0", "D 0", "D#0", "E 0", "F 0", "F#0", "G 0", "G#0", "A 0", "A#0", "B 0",
    "C 1", "C#1", "D 1", "D#1", "E 1", "F 1", "F#1", "G 1", "G#1", "A 1", "A#1", "B 1",
    "C 2", "C#2", "D 2", "D#2", "E 2", "F 2", "F#2", "G 2", "G#2", "A 2", "A#2", "B 2",
    "C 3", "C#3", "D 3", "D#3", "E 3", "F 3", "F#3", "G 3", "G#3", "A 3", "A#3", "B 3",
    "C 4", "C#4", "D 4", "D#4", "E 4", "F 4", "F#4", "G 4", "G#4", "A 4", "A#4", "B 4",
    "C 5", "C#5", "D 5", "D#5", "E 5", "F 5", "F#5", "G 5", "G#5", "A 5", "A#5", "B 5",
    "C 6", "C#6", "D 6", "D#6", "E 6", "F 6", "F#6", "G 6", "G#6", "A 6", "A#6", "B 6",
    "C 7", "C#7", "D 7", "D#7", "E 7", "F 7", "F#7", "G 7", "G#7", "A 7", "A#7", "B 7",
    "C 8", "C#8", "D 8", "D#8", "E 8", "F 8", "F#8", "G 8", "G#8", "A 8", "A#8", "B 8",
    "C 9", "C#9", "D 9", "D#9", "E 9", "F 9", "F#9", "G 9", "G#9", "A 9", "A#9", "B 9"
};


static struct {
    gui_screen screen;
    uint8_t note;
    float notef;
    bool inactive;
    float vol;
    bool autotune;
    gui_wave wave;
    bool recording;
    bool song;
    float song_prog;
    uint16_t note_y;
    uint16_t tuner_text_x, tuner_text_w, tuner_bar_x, tuner_y;
    uint16_t vol_h;
    bool song_drawn;
    uint16_t song_y;
} _gui_gs;


void gui_init() {
    _gui_gs.screen = GUI_INSTRUMENT_SCREEN;
    _gui_gs.note = 0;
    _gui_gs.notef = 0;
    _gui_gs.inactive = true;
    _gui_gs.vol = 0;
    _gui_gs.autotune = AUTOTUNE_DEFAULT_STATE;
    _gui_gs.wave = GUI_SINE_WAVE;
    _gui_gs.recording = false;
    _gui_gs.song = false;
    _gui_gs.song_prog = 0;
    _gui_gs.note_y = 0;
    _gui_gs.tuner_text_x = 0;
    _gui_gs.tuner_text_w = 0;
    _gui_gs.tuner_bar_x = 0;
    _gui_gs.tuner_y = 0;
    _gui_gs.vol_h = 0;
    _gui_gs.song_drawn = false;
    _gui_gs.song_y = 0;

    lcd_init();
}


static inline void _gui_clear_screen() { lcd_plot_fill(_GUI_WHITE); }


static void _gui_clear_note() {
    lcd_plot_fill_rect(10, _gui_gs.note_y,
        lcd_text_large_width("GGG"), lcd_text_large_height("GGG"), _GUI_WHITE);
}
static void _gui_draw_note() {

    uint16_t y = 224;
    if(_gui_gs.recording) y -= 32;
    if(_gui_gs.song) y -= 32;
    y = 32 + (y>>1) - (lcd_text_large_height("GGG")>>1);
    _gui_gs.note_y = y;

    lcd_color_t clr = _gui_gs.inactive ?
        _GUI_GRAY :
        lcd_color_hsv(_gui_gs.note % 12 * 30, 1, 1);

    lcd_plot_text_large(10, y, _GUI_NOTE_TEXT[_gui_gs.note], clr, _GUI_WHITE);
}

static void _gui_clear_tuner() {
    // printf("DEBUG: Clear y: %u\n", _gui_gs.tuner_y);
    lcd_plot_fill_rect(4, _gui_gs.tuner_y, 200, 64, _GUI_WHITE);
}
static void _gui_draw_tuner() {

    // printf("DEBUG: Pre  y: %u\n", _gui_gs.tuner_y);
    uint16_t y = 256;
    if(_gui_gs.recording) y -= 32;
    if(_gui_gs.song) y -= 32;
    _gui_gs.tuner_y = y;
    // printf("DEBUG: Post y: %u\n", _gui_gs.tuner_y);

    int8_t cents = (_gui_gs.notef - _gui_gs.note) * 100;

    lcd_plot_fill_rect(_gui_gs.tuner_text_x, y+2, _gui_gs.tuner_text_w, lcd_text_height("0"), _GUI_WHITE);
    
    char text[4];
    sprintf(text, "%+d", cents);
    _gui_gs.tuner_text_w = lcd_text_width(text);
    
    uint16_t x = 104 - (lcd_text_width(text)>>1);
    _gui_gs.tuner_text_x = x;

    lcd_plot_text(x, y+2, text, _GUI_BLACK, _GUI_WHITE); // Text

    lcd_plot_fill_rect(_gui_gs.tuner_bar_x-1, y+35, 3, 23, _GUI_WHITE); // Clear Ghost Bar
    
    lcd_plot_vert_line(104, y+35, y+58, _GUI_DARK_GRAY); // Center Bar

    x = 104 + cents * 1.96f;
    _gui_gs.tuner_bar_x = x;

    int h = cents * 2.4f;
    if(h < 0) h = -h;
    h = 120 - h;

    lcd_plot_fill_rect(x-1, y+35, 3, 23, lcd_color_hsv(h, 1, 1)); // Colored Outline
    lcd_plot_vert_line(x, y+35, y+58, _GUI_BLACK); // Bar

    lcd_plot_rect(5, y+34, 198, 25, _GUI_BLACK); // Border
    lcd_plot_rect(4, y+33, 200, 27, _GUI_BLACK); // Thick Border
}

static void _gui_clear_vol() {
    lcd_plot_fill_rect(210, 34, 28, _gui_gs.vol_h, _GUI_WHITE);
}
static void _gui_draw_vol() {

    uint16_t h = 288;
    if(_gui_gs.recording) h -= 32;
    if(_gui_gs.song) h -= 32;
    _gui_gs.vol_h = h - 6;

    uint16_t y = 36 + (h - 10) * (1 - _gui_gs.vol);

    // lcd_plot_fill_rect(212, 36, 24, h-10, _GUI_WHITE); // Clear Bar

    uint16_t bh = h - y + 26; // (h - 10) - (y - 36);

    lcd_color_t buf[22*(h-10)];
    // float hue;
    // for(int _y = 0; _y < bh; _y++) {
    //     hue = 120 - (bh - _y) * 120 / (h - 10);
    //     for(int _x = 0; _x < 22; _x++) buf[22*_y+_x] = lcd_color_hsv(hue, 1, 1);
    // }

    lcd_color_t clr;
    for(int _y = 0; _y < h-10; _y++) {
        clr = _y > h - 10 - bh ?
            lcd_color_hsv((120 - (bh - (_y - (h - 10 - bh))) * 120 / (h - 10)), 1, 1) :
            _GUI_WHITE;
        for(int _x = 0; _x < 22; _x++) buf[22*_y+_x] = clr;
    }

    lcd_plot_buf(212, 37, 22, h-10, buf); // Bar

    lcd_plot_rect(211, 35, 24, h-8, _GUI_BLACK); // Border
    lcd_plot_rect(210, 34, 26, h-6, _GUI_BLACK); // Thick Border
}

// static void _gui_clear_autotune() {}
static void _gui_draw_autotune() {

    lcd_color_t fg = _gui_gs.autotune ?
        _GUI_BLACK :
        _GUI_WHITE;

    lcd_color_t bg = _gui_gs.autotune ?
        _GUI_GREEN :
        _GUI_DARK_RED;

    lcd_plot_fill_rect(0, 0, 208, 32, bg); // Bar

    const char *text = _gui_gs.autotune ?
        "AUTOTUNE: ON" :
        "AUTOTUNE: OFF";
    
    lcd_plot_text_bold(2, 2, text, fg, bg); // Text
}

// static void _gui_clear_wave() {}
static void _gui_draw_wave() {
    lcd_plot_bmp_img(208, 0, wavebmpimg_waves[_gui_gs.wave], _GUI_WHITE, _GUI_LIGHT_BLUE); // Wave
}

static void _gui_clear_recording() {
    lcd_plot_fill_rect(0, 288, 240, 32, _GUI_WHITE);
}
static void _gui_draw_recording() {

    lcd_plot_fill_rect(0, 288, 240, 32, _GUI_RED); // Box

    lcd_plot_fill_circle(16, 304, 12, _GUI_WHITE); // Outer Circle
    lcd_plot_fill_circle(16, 304, 10, _GUI_RED); // Red Circle
    lcd_plot_fill_circle(16, 304, 8, _GUI_WHITE); // Inner Circle

    lcd_plot_text_bold(34, 290, "RECORDING", _GUI_WHITE, _GUI_RED); // Text
}

static void _gui_clear_song() {
    lcd_plot_fill_rect(0, _gui_gs.song_y, 240, 32, _GUI_WHITE);
    _gui_gs.song_drawn = false;
}
static void _gui_draw_song() {

    uint16_t y = 288;
    if(_gui_gs.recording) y -= 32;
    _gui_gs.song_y = y;

    if(!_gui_gs.song_drawn) {
        lcd_plot_fill_rect(0, y, 240, 32, _GUI_LIGHT_BLUE); // Box

        lcd_plot_fill_rect(4, y+12, 2, 8, _GUI_WHITE);  // Icon
        lcd_plot_fill_rect(8, y+8, 2, 16, _GUI_WHITE);  // Icon
        lcd_plot_fill_rect(12, y+4, 2, 24, _GUI_WHITE); // Icon
        lcd_plot_fill_rect(16, y+8, 2, 16, _GUI_WHITE); // Icon
        lcd_plot_fill_rect(20, y+12, 2, 8, _GUI_WHITE); // Icon

        lcd_plot_fill_rect(26, y+4, 210, 24, _GUI_WHITE); // Outer Bar

        _gui_gs.song_drawn = true;
    }

    uint16_t w = _gui_gs.song_prog * 206;

    lcd_plot_fill_rect(28, y+6, w, 20, _GUI_LIGHT_BLUE); // Inner Bar
}


void gui_set_screen(gui_screen screen) {
    _gui_gs.screen = screen;
    _gui_clear_screen();
    switch(screen) {

        case GUI_INSTRUMENT_SCREEN:
            _gui_draw_note();
            _gui_draw_tuner();
            _gui_draw_vol();
            _gui_draw_autotune();
            _gui_draw_wave();
            if(_gui_gs.recording) _gui_draw_recording();
            if(_gui_gs.song) _gui_draw_song();
            break;

        case GUI_SETTINGS_SCREEN:
            //TODO
            break;
    }
}


void gui_set_freq(float freq) {
    // (log2(freq) - log2(C0)) / NOTESTEP;
    _gui_gs.notef = (log2f(freq) - 4.031359714f) / 0.083333333f; // - (log2f(440) - (log2f(440) - log2f(22)) / 12)) / ((log2f(440) - log2f(22)) / 12);
    _gui_gs.note = _gui_gs.notef;
    if(_gui_gs.notef - _gui_gs.note > 0.5) _gui_gs.note++;
    if(_gui_gs.screen == GUI_INSTRUMENT_SCREEN) {
        _gui_draw_note();
        _gui_draw_tuner();
    }
}

void gui_set_vol(float vol) {
    if(vol == _gui_gs.vol) return;
    _gui_gs.vol = vol;
    if(_gui_gs.screen == GUI_INSTRUMENT_SCREEN) _gui_draw_vol();
}

void gui_set_inactive(bool inactive) {
    if(inactive == _gui_gs.inactive) return;
    _gui_gs.inactive = inactive;
    if(_gui_gs.screen == GUI_INSTRUMENT_SCREEN) _gui_draw_note();
}

void gui_set_wave(gui_wave wave) {
    if(wave == _gui_gs.wave) return;
    _gui_gs.wave = wave;
    if(_gui_gs.screen == GUI_INSTRUMENT_SCREEN) _gui_draw_wave();
}

void gui_set_autotune(bool autotune) {
    if(autotune == _gui_gs.autotune) return;
    _gui_gs.autotune = autotune;
    if(_gui_gs.screen == GUI_INSTRUMENT_SCREEN) _gui_draw_autotune();
}

void gui_set_recording(bool recording) {
    if(recording == _gui_gs.recording) return;
    _gui_gs.recording = recording;
    if(_gui_gs.screen == GUI_INSTRUMENT_SCREEN) {
        // _gui_clear_note();
        _gui_clear_tuner();
        // _gui_clear_vol();
        if(_gui_gs.song) _gui_clear_song();
        recording ? _gui_draw_recording() : _gui_clear_recording();
        _gui_draw_note();
        _gui_draw_tuner();
        _gui_draw_vol();
        if(_gui_gs.song) _gui_draw_song();
    }
}

void gui_set_song_prog(float prog) {
    _gui_gs.song = true;
    _gui_gs.song_prog = prog;
    if(_gui_gs.screen == GUI_INSTRUMENT_SCREEN) {
        if(!_gui_gs.song_drawn) {
            _gui_clear_note();
            _gui_clear_tuner();
            _gui_clear_vol();
            _gui_draw_note();
            _gui_draw_tuner();
            _gui_draw_vol();
        }
        _gui_draw_song();
    }
}

void gui_reset_song() {
    if(!_gui_gs.song) return;
    _gui_gs.song = false;
    if(_gui_gs.screen == GUI_INSTRUMENT_SCREEN) {
        _gui_clear_note();
        _gui_clear_tuner();
        _gui_clear_vol();
        _gui_clear_song();
        _gui_draw_note();
        _gui_draw_tuner();
        _gui_draw_vol();
    }
}

void gui_set_menu_title(const char *title) {} //TODO
void gui_set_menu_items(size_t len, const char **items) {} //TODO
void gui_set_selected(size_t selected) {} //TODO


void gui_test() {
    _gui_gs.note = 3;
    _gui_gs.notef = 2.8f;
    _gui_gs.inactive = false;
    _gui_gs.vol = 1;
    _gui_gs.autotune = true;
    _gui_gs.wave = GUI_SINE_WAVE;
    _gui_gs.recording = true;
    _gui_gs.song = true;
    _gui_gs.song_prog = 0.5;
    _gui_clear_screen();
    _gui_draw_note();
    _gui_draw_tuner();
    _gui_draw_vol();
    _gui_draw_autotune();
    _gui_draw_wave();
    if(_gui_gs.recording) _gui_draw_recording();
    if(_gui_gs.song) _gui_draw_song();
    // _gui_clear_note();
    // _gui_clear_tuner();
    // _gui_clear_vol();
    // if(_gui_gs.recording) _gui_clear_recording();
    // if(_gui_gs.song) _gui_clear_song();
    printf("GUI test finsihed!\n");
}

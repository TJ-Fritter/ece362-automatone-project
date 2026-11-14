#ifndef AUTOMATONE_LCD_H
#define AUTOMATONE_LCD_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "hardware/spi.h"

#define LCD_WIDTH 240
#define LCD_HEIGHT 320

#define LCD_MODE_PIN 21
#define LCD_SELECT_PIN 22
#define LCD_SCROLL_POT_PIN 26
#define LCD_SCROLL_ADC_CHANNEL 0

typedef struct {
    unsigned reset, dc, cs, sck, tx;
} lcd_pins_t;

typedef enum { 
    LCD_MAIN, 
    LCD_MENU 
} lcd_screen_t;

typedef enum { 
    LCD_SINE, LCD_SQUARE, 
    LCD_TRIANGLE 
} lcd_wave_t;

typedef enum { 
    LCD_VOLUME_CHANGED, 
    LCD_AUTOTUNE_CHANGED, 
    LCD_RECORD_CHANGED, 
    LCD_PLAY_CHANGED, 
    LCD_WAVE_CHANGED, 
    LCD_SONG_SELECTED 
} lcd_event_t;

typedef struct {
    uint8_t volume;
    bool autotune, recording, playing;
    lcd_wave_t waveform;
    size_t song_index;
} lcd_settings_t;

typedef void (*lcd_event_callback_t)(lcd_event_t event, const lcd_settings_t *settings);

void lcd_init(const lcd_pins_t *pins);
void lcd_update(void);
void lcd_set_callback(lcd_event_callback_t callback);
const lcd_settings_t *lcd_get_settings(void);
void lcd_set_screen(lcd_screen_t screen);
void lcd_set_autotune(bool enabled);
void lcd_set_recording(bool enabled);
void lcd_set_playing(bool enabled);
void lcd_set_waveform(lcd_wave_t waveform);
void lcd_set_cents(float cents);
void lcd_set_level(uint8_t percent);
void lcd_send_spi_cmd(spi_inst_t *spi, uint16_t value);
void lcd_send_spi_data(spi_inst_t *spi, uint16_t value);
void lcd_clear(void);

void lcd_display_text(uint16_t x, uint16_t y, const char *string);
void lcd_display_menu(void);
void lcd_display_main_screen(void);
void lcd_display_note(const char *note);
void lcd_display_frequency(float frequency_hz);
void lcd_display_volume(uint8_t percent);
void lcd_display_waveform(const uint16_t *samples, size_t count);
void lcd_display_song_list(const char *const *song_names, size_t count, size_t selected_index);
void lcd_display_status(const char *message);

#endif

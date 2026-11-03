/**
 * LCD display functions
 *
 * @author: Ashley Rashidian PUID: 038094146
 */

#ifndef AUTOMATONE_LCD_H
#define AUTOMATONE_LCD_H

#include <stddef.h>
#include <stdint.h>
#include "hardware/spi.h"

extern const int SPI_DISP_SCK;
extern const int SPI_DISP_CSn;
extern const int SPI_DISP_TX;

void lcd_init_pins(void);
void lcd_send_spi_cmd(spi_inst_t *spi, uint16_t value);
void lcd_send_spi_data(spi_inst_t *spi, uint16_t value);
void lcd_init(void);
void lcd_clear(void);

void lcd_display_text(uint16_t x, uint16_t y, const char *string);
void lcd_display_menu(const char *const *options, size_t count, size_t selected_index);
void lcd_display_main_screen(void);
void lcd_display_note(const char *note);
void lcd_display_frequency(float frequency_hz);
void lcd_display_volume(uint8_t percent);
void lcd_display_waveform(const uint16_t *samples, size_t count);
void lcd_display_song_list(const char *const *song_names, size_t count, size_t selected_index);
void lcd_display_status(const char *message);

#endif

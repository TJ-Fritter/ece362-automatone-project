/**
 * SD card SPI combiner for  the five lab functions that diskio.c calls
 * @author Sunny Chung (PUID:0034590482) @SunnyChung291
 */

#include "sdcard.h"
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "ff.h"

// diskio.c does all its SPI transfers through this global (it defaults to spi0).
extern spi_inst_t *sd;

void init_spi_sdcard(void) {
    sd = SD_SPI;                              // point diskio.c at our SPI instance
    gpio_set_function(SD_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(SD_MOSI, GPIO_FUNC_SPI);
    gpio_set_function(SD_MISO, GPIO_FUNC_SPI);
    gpio_init(SD_CS);
    gpio_set_dir(SD_CS, GPIO_OUT);
    gpio_put(SD_CS, 1);
    spi_init(SD_SPI, 400 * 1000);
    spi_set_format(SD_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
}

void disable_sdcard(void) {
    gpio_put(SD_CS, 1);
    uint8_t ff = 0xFF;
    spi_write_blocking(SD_SPI, &ff, 1);
    gpio_set_function(SD_MOSI, GPIO_FUNC_SIO);
    gpio_set_dir(SD_MOSI, GPIO_OUT);
    gpio_put(SD_MOSI, 1);
}

void enable_sdcard(void) {
    gpio_set_function(SD_MOSI, GPIO_FUNC_SPI);
    gpio_put(SD_CS, 0);
}

void sdcard_io_high_speed(void) {
    spi_set_baudrate(SD_SPI, SD_FAST_BAUD);
}

void init_sdcard_io(void) {
    init_spi_sdcard();
    disable_sdcard();
}

// FatFs stamps new files with this (fixed date;  no clock prompt).
DWORD get_fattime(void) {
    return ((DWORD)(2026 - 1980) << 25) | ((DWORD)11 << 21) | ((DWORD)11 << 16)
         | ((DWORD)12 << 11);
}


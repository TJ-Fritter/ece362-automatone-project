/** 
 *
 * @author Sunny Chung PUID: 00345 90482 Github: @SunnyChung291
 */

#ifndef SDCARD_H
#define SDCARD_H

#include "hardware/spi.h"

// To do: Match the SDC_* pins in main.c.
#define SD_SPI  spi1
#define SD_MISO 8    // SPI1 RX
#define SD_CS   9    // plain GPIO (SIO), driven by hand
#define SD_SCK  10   // SPI1 SCK
#define SD_MOSI 11   // SPI1 TX
#define SD_FAST_BAUD (12 * 1000 * 1000)  // try lowering this if mount fails

void init_spi_sdcard(void);
void disable_sdcard(void);
void enable_sdcard(void);
void sdcard_io_high_speed(void);
void init_sdcard_io(void);

#endif

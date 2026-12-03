
// #include <stddef.h>
#include <string.h>
#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "lcd.h"
#include "lcd_cmds.h"
#include "font.h"
#include <math.h>


#define _LCD_WIDTH 240
#define _LCD_HEIGHT 320

#define _LCD_RESET_PUT(x) gpio_put(_lcd_gs.reset_pin, x);
#define _LCD_DATA_PUT(x) gpio_put(_lcd_gs.dc_pin, x)

#define _LCD_nRESET_PIN 3
#define _LCD_DC_PIN 4
#define _LCD_CSn_PIN 5
#define _LCD_SCK_PIN 6
#define _LCD_TX_PIN 7


inline lcd_color_t lcd_color(uint8_t red, uint8_t green, uint8_t blue) {
    // 0b rrrr_rggg_gggb_bbbb
    return ((uint16_t) (red>>3)) << 11
         | ((uint16_t) (green>>2)) << 5
         | ((uint16_t) (blue>>3));
}

lcd_color_t lcd_color_hsv(float hue, float sat, float val) {

	float f = hue * 0.01666666667 - (int) (hue * 0.01666666667);
	float p = val * (1 - sat);
	float q = val * (1 - f * sat);
	float t = val * (1 - (1 - f) * sat);
	
    float r, g, b;
	switch ((int) (hue * 0.01666666667) % 6) {
		case 0: r = val, g = t, b = p; break;
		case 1: r = q, g = val, b = p; break;
		case 2: r = p, g = val, b = t; break;
		case 3: r = p, g = q, b = val; break;
		case 4: r = t, g = p, b = val; break;
		case 5: r = val, g = p, b = q; break;
	}
	
	return lcd_color(r*255, g*255, b*255);
}


// inline lcd_image_t lcd_load_image(uint16_t image_arr[]) {
//     return (lcd_image_t) {
//         .width=image_arr[0],
//         .height=image_arr[1],
//         .pixel_data=&image_arr[2]
//     };
// }


static struct {
    uint16_t width, height;
    // lcd_dir_t dir;
    uint cs_pin, reset_pin, dc_pin, sdo_pin, sck_pin;
    spi_inst_t *spi;
} _lcd_gs;


uint16_t lcd_get_width() { return _lcd_gs.width; }
uint16_t lcd_get_height() { return _lcd_gs.height; }

// void lcd_set_dir(lcd_dir_t dir) { //FIXME
//     if(dir == LCD_DIR_NORMAL) {
//         _lcd_gs.dir = dir;
//         _lcd_gs.width = _LCD_WIDTH;
//         _lcd_gs.height = _LCD_HEIGHT;
//     }
//     else if(dir == LCD_DIR_LEFT) {
//         _lcd_gs.dir = dir;
//         _lcd_gs.width = _LCD_HEIGHT;
//         _lcd_gs.height = _LCD_WIDTH;
//     }
//     else if(dir == LCD_DIR_UPSIDEDOWN) {
//         _lcd_gs.dir = dir;
//         _lcd_gs.width = _LCD_WIDTH;
//         _lcd_gs.height = _LCD_HEIGHT;
//     }
//     else if(dir == LCD_DIR_RIGHT) {
//         _lcd_gs.dir = dir;
//         _lcd_gs.width = _LCD_HEIGHT;
//         _lcd_gs.height = _LCD_WIDTH;
//     }
// }


/* ========== SPI COMMUNICATION ========== */


void lcd_send_cmd(uint8_t cmd) {
    while(spi_is_busy(_lcd_gs.spi));
    _LCD_DATA_PUT(0);
    spi_write_blocking(_lcd_gs.spi, &cmd, 1);
}

void lcd_send_cmd_params(uint8_t cmd,
        size_t num_params, uint8_t params[num_params]) {
    lcd_send_cmd(cmd);
    lcd_send_data(num_params, params);
}

void lcd_send_data(size_t data_len, uint8_t data[data_len]) {
    while(spi_is_busy(_lcd_gs.spi));
    _LCD_DATA_PUT(1);
    spi_write_blocking(_lcd_gs.spi, data, data_len);
    _LCD_DATA_PUT(0);
}

inline void lcd_send_data_single(uint8_t data) { lcd_send_data(1, &data); }

void lcd_send_data16(size_t data_len, uint16_t data[data_len]) {
    while(spi_is_busy(_lcd_gs.spi));
    spi_set_format(_lcd_gs.spi, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    _LCD_DATA_PUT(1);
    spi_write16_blocking(_lcd_gs.spi, data, data_len);
    _LCD_DATA_PUT(0);
    spi_set_format(_lcd_gs.spi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
}


/* ========== INITIALIZATION ========== */

//TODO Remove other init methods after custom is flushed out
// Others are mostly just for cross-reference

#define _LCD_ILI9341_INIT_METHOD_CUSTOM // CUSTOM ECE362 POSTMODERN BODMER1 BODMER2

#ifdef _LCD_ILI9341_INIT_METHOD_CUSTOM
static inline void _lcd_ili9341_init_custom() {

    // Power B //FIXME
    lcd_send_cmd_params(0xcf, 3, (uint8_t[]) { 0x00, 0xd9, 0x30 });

    // Power on sequence
    lcd_send_cmd_params(0xed, 4, (uint8_t[]) { 0x64, 0x03, 0x12, 0x81 });

    // Driver timing A
    lcd_send_cmd_params(0xe8, 3, (uint8_t[]) { 0x85, 0x10, 0x7a });

    // Power A
    lcd_send_cmd_params(0xcb, 5, (uint8_t[]) { 0x39, 0x2c, 0x00, 0x34, 0x02 });

    // Pump ratio
    lcd_send_cmd_params(0xf7, 1, (uint8_t[]) { 0x20 });

    // Driver timing B
    lcd_send_cmd_params(0xea, 2, (uint8_t[]) { 0x00, 0x00 });

    // Power Control 1
    lcd_send_cmd_params(0xc0, 1, (uint8_t[]) { 0x21 });

    // Power Control 2 //FIXME
    lcd_send_cmd_params(0xc1, 1, (uint8_t[]) { 0x12 });

    // VCOM Control 1
    lcd_send_cmd_params(0xc5, 2, (uint8_t[]) { 0x39, 0x37 });

    // VCOM Control 2
    lcd_send_cmd_params(0xc7, 1, (uint8_t[]) { 0xab });

    // Memory Access
    // lcd_send_cmd_params(0x36, 1, (uint8_t[]) { 0x48 });
    // 0b0100_1000
    // MX BGR
    lcd_send_cmd_params(LCD_CMD_MADCTL, 1, (uint8_t[]) { LCD_CMD_MADCTL_BGR });

    // COLMOD: Pixel Format Set
    lcd_send_cmd_params(0x3a, 1, (uint8_t[]) { 0x55 });

    // Frame Rate
    lcd_send_cmd_params(0xb1, 2, (uint8_t[]) { 0x00, 0x1b });

    // Display Function //FIXME
    lcd_send_cmd_params(0xb6, 2, (uint8_t[]) { 0x0a, 0xa2 });

    // Enable 3G //FIXME
    lcd_send_cmd_params(0xf2, 1, (uint8_t[]) { 0x00 });

    // Gamma Set
    lcd_send_cmd_params(0x26, 1, (uint8_t[]) { 0x01 });

    // Positive Gamma Correction
    lcd_send_cmd_params(0xe0, 15, (uint8_t[]) {
        0x0f, 0x23, 0x1f, 0x0b, 0x0e,
        0x08, 0x4b, 0xa8, 0x3b, 0x0a,
        0x14, 0x06, 0x10, 0x09, 0x00
    });

    // Negative Gamma Correction
    lcd_send_cmd_params(0xe1, 15, (uint8_t[]) {
        0x00, 0x1c, 0x20, 0x04, 0x10,
        0x08, 0x34, 0x47, 0x44, 0x05,
        0x0b, 0x09, 0x2f, 0x36, 0x0f
    });

    // Page Address Set
    lcd_send_cmd_params(0x2b, 4, (uint8_t[]) { 0x00, 0x00, 0x01, 0x3f });

    // Column Address Set
    lcd_send_cmd_params(0x2a, 4, (uint8_t[]) { 0x00, 0x00, 0x00, 0xef });

    lcd_send_cmd(0x11); // Sleep Out

    sleep_ms(120); // FIXME

    lcd_send_cmd(0x29); // Display ON
}
#endif

#ifdef _LCD_ILI9341_INIT_METHOD_ECE362
#define LCD_WR_REG(cmd) lcd_send_cmd(cmd)
#define LCD_WR_DATA(data) lcd_send_data_single(data)
static inline void _lcd_ili9341_init_ece362() {
    // Initialization sequence for 2.2inch ILI9341
    LCD_WR_REG(0xCF);  // Power B
    LCD_WR_DATA(0x00); //     ?
    LCD_WR_DATA(0xD9); // C1 // Not correct? Should be 0x99?    //     Power control VGH=6*VCI VGL=3*-VCI
    LCD_WR_DATA(0X30); //     Discharge path enable
    LCD_WR_REG(0xED);  // Power on sequence
    LCD_WR_DATA(0x64); //     Soft start CP1=disable CP23=keep1frame
    LCD_WR_DATA(0x03); //     En_vcl=1stframe En_ddvdh=4thframe
    LCD_WR_DATA(0X12); //     En_vgh=1stframe En_vgl=3rdframe
    LCD_WR_DATA(0X81); //     DDVDH enhance enable
    LCD_WR_REG(0xE8);  // Driver timing A
    LCD_WR_DATA(0x85); //     Gate driver non-overlap (default + 1)
    LCD_WR_DATA(0x10); //     EQ=defaultEQ CR=1
    LCD_WR_DATA(0x7A); //     Pre-charge timing default pre-charge
    LCD_WR_REG(0xCB);  // Power A
    LCD_WR_DATA(0x39); //     ?
    LCD_WR_DATA(0x2C); //     ?
    LCD_WR_DATA(0x00); //     ?
    LCD_WR_DATA(0x34); //     vcore Vcore=1V6
    LCD_WR_DATA(0x02); //     ddvdh DDVDH=5V6
    LCD_WR_REG(0xF7);  // Pump ratio
    LCD_WR_DATA(0x20); //     DDVDH=2*VCI
    LCD_WR_REG(0xEA);  // Driver timing B
    LCD_WR_DATA(0x00); //     VG_SW_T1=0 VG_SW_T2=0 VG_SW_T3=0 VG_SW_T4=0
    LCD_WR_DATA(0x00); //     ?
    LCD_WR_REG(0xC0);    // Power control     // Power Control 1
    LCD_WR_DATA(0x21);   // VRH[5:0]  //1B    //     GVDD=4V50
    LCD_WR_REG(0xC1);    // Power control                                            // Power Control 2
    LCD_WR_DATA(0x12);   // SAP[2:0];BT[3:0] //01 // Not correct? Should be 0x02?    //     DDVDH=2*VCI VGH=6*VCI VGL=4*-VCI
    LCD_WR_REG(0xC5);    // VCM control    // VCOM Control 1
    LCD_WR_DATA(0x39);   // 3F             //     VCOMH=4V125
    LCD_WR_DATA(0x37);   // 3C             //     VCOML=-1V125
    LCD_WR_REG(0xC7);    // VCM control2    // VCOM Control 2
    LCD_WR_DATA(0XAB);   // B0              //     nVM=1 offset=-21
    LCD_WR_REG(0x36);    // Memory Access Control    // Memory Access
    LCD_WR_DATA(0x48); //     rowaddrord=0 coladdrord=1 rowcolexch=0 vertrefrord=0 bgr=bgr horzrefrord=0
    LCD_WR_REG(0x3A);  // COLMOD: Pixel Format Set
    LCD_WR_DATA(0x55); //     dpi=16b/p dbi=16b/p
    LCD_WR_REG(0xB1);  // Frame Rate
    LCD_WR_DATA(0x00); //     Division Ratio 1
    LCD_WR_DATA(0x1B);   // 1A    //     Frame rate 70Hz 27clk/ln
    LCD_WR_REG(0xB6);    // Display Function Control    // Display Function
    LCD_WR_DATA(0x0A);    //     gateoutputs=intervalscan sourceoutput=AGND
    LCD_WR_DATA(0xA2);    //     normblack gatescandir=norm sourceoutputscandir=rev gatescandir=norm scancycle=5frames
    // LCD_WR_DATA(0x27); //     numlines=320lines
    // LCD_WR_DATA(0xXX); //     PCDIV [5:0]
    LCD_WR_REG(0xF2);    // 3Gamma Function Disable      // Enable 3G
    LCD_WR_DATA(0x00); // Not correct? Should be 0x02    //     Disable
    LCD_WR_REG(0x26);    // Gamma curve selected    // Gamma Set
    LCD_WR_DATA(0x01); //     Gamma curve 1

    LCD_WR_REG(0xE0);     // Set Gamma    // Positive Gamma Correction
    LCD_WR_DATA(0x0F); //     VP63=    0b1111 15
    LCD_WR_DATA(0x23); //     VP62= 0b10_0011 35
    LCD_WR_DATA(0x1F); //     VP61= 0b01_1111 31
    LCD_WR_DATA(0x0B); //     VP59=    0b1011 11
    LCD_WR_DATA(0x0E); //     VP57=  0b0_1110 14
    LCD_WR_DATA(0x08); //     VP50=    0b1000  8
    LCD_WR_DATA(0x4B); //     VP43=0b100_1011 75
    LCD_WR_DATA(0XA8); //     VP27=    0b1010 10 VP36=0b1000 8
    LCD_WR_DATA(0x3B); //     VP20=0b011_1011 59
    LCD_WR_DATA(0x0A); //     VP13=    0b1010 10
    LCD_WR_DATA(0x14); //     VP6 =  0b1_0100 20
    LCD_WR_DATA(0x06); //     VP4 =    0b0110  6
    LCD_WR_DATA(0x10); //     VP2 = 0b01_0000 16
    LCD_WR_DATA(0x09); //     VP1 = 0b00_1001  9
    LCD_WR_DATA(0x00); //     VP0 =    0b0000  0
    LCD_WR_REG(0XE1);      // Set Gamma    // Negative Gamma Correction
    LCD_WR_DATA(0x00); //     VN63=    0b0000  0 ~
    LCD_WR_DATA(0x1C); //     VN62= 0b01_1100 28 ~
    LCD_WR_DATA(0x20); //     VN61= 0b10_0000 64 ~
    LCD_WR_DATA(0x04); //     VN59=    0b0100  4 ~
    LCD_WR_DATA(0x10); //     VN57=  0b1_0000 16
    LCD_WR_DATA(0x08); //     VN50=    0b1000  8 =
    LCD_WR_DATA(0x34); //     VN43=0b011_0100 52 ~
    LCD_WR_DATA(0x47); //     VN36=    0b0100  4   VN27=0b0111 7 ~36
    LCD_WR_DATA(0x44); //     VN20=0b100_0100 68 ~
    LCD_WR_DATA(0x05); //     VN13=    0b0101  5 ~
    LCD_WR_DATA(0x0B); //     VN6 =  0b0_1011 11 ~
    LCD_WR_DATA(0x09); //     VN4 =    0b1001  9 ~
    LCD_WR_DATA(0x2F); //     VN2 = 0b10_1111 47 ~
    LCD_WR_DATA(0x36); //     VP1 = 0b11_0110 54 ~
    LCD_WR_DATA(0x0F); //     VP0 =    0b1111 15 ~
    LCD_WR_REG(0x2B);  // Page Address Set
    LCD_WR_DATA(0x00); //     Start Page [15:8] 0x0000 0
    LCD_WR_DATA(0x00); //     Start Page [7:0]
    LCD_WR_DATA(0x01); //     End Page [15:8] 0x013f 319
    LCD_WR_DATA(0x3f); //     End Page [7:0]
    LCD_WR_REG(0x2A);  // Column Address Set
    LCD_WR_DATA(0x00); //     Start Column [15:8] 0x0000 0
    LCD_WR_DATA(0x00); //     Start Column [7:0]
    LCD_WR_DATA(0x00); //     End Column [15:8] 0x00ef 239
    LCD_WR_DATA(0xef); //     End Column [7:0]
    LCD_WR_REG(0x11);     // Exit Sleep    // Sleep Out
    sleep_ms(120); // Wait 120 ms // Only needs to be 5ms?
    LCD_WR_REG(0x29);     // Display on    // Display ON
}
#endif

#ifdef _LCD_ILI9341_INIT_METHOD_POSTMODERN
#define ili9341_writecommand8(cmd) lcd_send_cmd(cmd)
#define ili9341_writedata8(data) lcd_send_data_single(data)
static inline void _lcd_ili9341_init_postmodern() {
    //power control A
	ili9341_writecommand8(0xCB);
	ili9341_writedata8(0x39);
	ili9341_writedata8(0x2C);
	ili9341_writedata8(0x00);
	ili9341_writedata8(0x34);
	ili9341_writedata8(0x02);

	//power control B
	ili9341_writecommand8(0xCF);
	ili9341_writedata8(0x00);
	ili9341_writedata8(0xC1);
	ili9341_writedata8(0x30);

	//driver timing control A
	ili9341_writecommand8(0xE8);
	ili9341_writedata8(0x85);
	ili9341_writedata8(0x00);
	ili9341_writedata8(0x78);

	//driver timing control B
	ili9341_writecommand8(0xEA);
	ili9341_writedata8(0x00);
	ili9341_writedata8(0x00);

	//power on sequence control
	ili9341_writecommand8(0xED);
	ili9341_writedata8(0x64);
	ili9341_writedata8(0x03);
	ili9341_writedata8(0x12);
	ili9341_writedata8(0x81);

	//pump ratio control
	ili9341_writecommand8(0xF7);
	ili9341_writedata8(0x20);

	//power control,VRH[5:0]
	ili9341_writecommand8(0xC0);
	ili9341_writedata8(0x23);

	//Power control,SAP[2:0];BT[3:0]
	ili9341_writecommand8(0xC1);
	ili9341_writedata8(0x10);

	//vcm control
	ili9341_writecommand8(0xC5);
	ili9341_writedata8(0x3E);
	ili9341_writedata8(0x28);

	//vcm control 2
	ili9341_writecommand8(0xC7);
	ili9341_writedata8(0x86);

	//memory access control
	ili9341_writecommand8(0x36);
	ili9341_writedata8(0x48);

	//pixel format
	ili9341_writecommand8(0x3A);
	ili9341_writedata8(0x55);

	//frameration control,normal mode full colours
	ili9341_writecommand8(0xB1);
	ili9341_writedata8(0x00);
	ili9341_writedata8(0x18);

	//display function control
	ili9341_writecommand8(0xB6);
	ili9341_writedata8(0x08);
	ili9341_writedata8(0x82);
	ili9341_writedata8(0x27);

	//3gamma function disable
	ili9341_writecommand8(0xF2);
	ili9341_writedata8(0x00);

	//gamma curve selected
	ili9341_writecommand8(0x26);
	ili9341_writedata8(0x01);

	//set positive gamma correction
	ili9341_writecommand8(0xE0);
	ili9341_writedata8(0x0F);
	ili9341_writedata8(0x31);
	ili9341_writedata8(0x2B);
	ili9341_writedata8(0x0C);
	ili9341_writedata8(0x0E);
	ili9341_writedata8(0x08);
	ili9341_writedata8(0x4E);
	ili9341_writedata8(0xF1);
	ili9341_writedata8(0x37);
	ili9341_writedata8(0x07);
	ili9341_writedata8(0x10);
	ili9341_writedata8(0x03);
	ili9341_writedata8(0x0E);
	ili9341_writedata8(0x09);
	ili9341_writedata8(0x00);

	//set negative gamma correction
	ili9341_writecommand8(0xE1);
	ili9341_writedata8(0x00);
	ili9341_writedata8(0x0E);
	ili9341_writedata8(0x14);
	ili9341_writedata8(0x03);
	ili9341_writedata8(0x11);
	ili9341_writedata8(0x07);
	ili9341_writedata8(0x31);
	ili9341_writedata8(0xC1);
	ili9341_writedata8(0x48);
	ili9341_writedata8(0x08);
	ili9341_writedata8(0x0F);
	ili9341_writedata8(0x0C);
	ili9341_writedata8(0x31);
	ili9341_writedata8(0x36);
	ili9341_writedata8(0x0F);

	//exit sleep
	ili9341_writecommand8(0x11);
	sleep_ms(120); // _delay_ms(120);
	//display on
	ili9341_writecommand8(0x29);
}
#endif

#if defined(_LCD_ILI9341_INIT_METHOD_BODMER1) || defined(_LCD_ILI9341_INIT_METHOD_BODMER2) 
#define writecommand(cmd) lcd_send_cmd(cmd)
#define writedata(data) lcd_send_data_single(data)
#endif

#ifdef _LCD_ILI9341_INIT_METHOD_BODMER1
// #define M5STACK
static inline void _lcd_ili9341_init_bodmer1() {
    writecommand(0xEF);
    writedata(0x03);
    writedata(0x80);
    writedata(0x02);

    writecommand(0xCF);
    writedata(0x00);
    writedata(0XC1);
    writedata(0X30);

    writecommand(0xED);
    writedata(0x64);
    writedata(0x03);
    writedata(0X12);
    writedata(0X81);

    writecommand(0xE8);
    writedata(0x85);
    writedata(0x00);
    writedata(0x78);

    writecommand(0xCB);
    writedata(0x39);
    writedata(0x2C);
    writedata(0x00);
    writedata(0x34);
    writedata(0x02);

    writecommand(0xF7);
    writedata(0x20);

    writecommand(0xEA);
    writedata(0x00);
    writedata(0x00);

    writecommand(0xc0);    //Power control
    writedata(0x23);   //VRH[5:0]

    writecommand(0xc1);    //Power control
    writedata(0x10);   //SAP[2:0];BT[3:0]

    writecommand(0xc5);    //VCM control
    writedata(0x3e);
    writedata(0x28);

    writecommand(0xc7);    //VCM control2
    writedata(0x86);  //--

    writecommand(0x36);    // Memory Access Control
#ifdef M5STACK
    writedata(0x80 | 0x20 | 0x08); // Rotation 0 (portrait mode) // MY MV BGR
#else
    writedata(0x40 | 0x08); // Rotation 0 (portrait mode) // MX BGR
#endif

    writecommand(0x3a); // PIXFMT
    writedata(0x55);

    writecommand(0xb1); // FRMCTR1
    writedata(0x00);
    writedata(0x13); // 0x18 79Hz, 0x1B default 70Hz, 0x13 100Hz

    writecommand(0xb6);    // Display Function Control
    writedata(0x08);
    writedata(0x82);
    writedata(0x27);

    writecommand(0xF2);    // 3Gamma Function Disable
    writedata(0x00);

    writecommand(0x26);    //Gamma curve selected
    writedata(0x01);

    writecommand(0xe0);    //Set Gamma // Positive
    writedata(0x0F);
    writedata(0x31);
    writedata(0x2B);
    writedata(0x0C);
    writedata(0x0E);
    writedata(0x08);
    writedata(0x4E);
    writedata(0xF1);
    writedata(0x37);
    writedata(0x07);
    writedata(0x10);
    writedata(0x03);
    writedata(0x0E);
    writedata(0x09);
    writedata(0x00);

    writecommand(0xe1);    //Set Gamma // Negative
    writedata(0x00);
    writedata(0x0E);
    writedata(0x14);
    writedata(0x03);
    writedata(0x11);
    writedata(0x07);
    writedata(0x31);
    writedata(0xC1);
    writedata(0x48);
    writedata(0x08);
    writedata(0x0F);
    writedata(0x0C);
    writedata(0x31);
    writedata(0x36);
    writedata(0x0F);

    writecommand(0x11);    //Exit Sleep
    
    // end_tft_write();
    sleep_ms(120); // delay(120);
    // begin_tft_write();
    
    writecommand(0x29);    //Display on
}
#endif

#ifdef _LCD_ILI9341_INIT_METHOD_BODMER2
static inline void _lcd_ili9341_init_bodmer2() {
    writecommand(0xCF);
    writedata(0x00);
    writedata(0XC1);
    writedata(0X30);

    writecommand(0xED);
    writedata(0x64);
    writedata(0x03);
    writedata(0X12);
    writedata(0X81);

    writecommand(0xE8);
    writedata(0x85);
    writedata(0x00);
    writedata(0x78);

    writecommand(0xCB);
    writedata(0x39);
    writedata(0x2C);
    writedata(0x00);
    writedata(0x34);
    writedata(0x02);

    writecommand(0xF7);
    writedata(0x20);

    writecommand(0xEA);
    writedata(0x00);
    writedata(0x00);

    writecommand(0xc0); //Power control
    writedata(0x10); //VRH[5:0]

    writecommand(0xc1); //Power control
    writedata(0x00); //SAP[2:0];BT[3:0]

    writecommand(0xc5); //VCM control
    writedata(0x30);
    writedata(0x30);

    writecommand(0xc7); //VCM control2
    writedata(0xB7); //--

    writecommand(0x3a); // PIXFMT
    writedata(0x55);

    writecommand(0x36); // Memory Access Control
    writedata(0x08); // Rotation 0 (portrait mode)

    writecommand(0xb1); // FRMCTR1
    writedata(0x00);
    writedata(0x1A);

    writecommand(0xb6); // Display Function Control
    writedata(0x08);
    writedata(0x82);
    writedata(0x27);

    writecommand(0xF2); // 3Gamma Function Disable
    writedata(0x00);

    writecommand(0x26); //Gamma curve selected
    writedata(0x01);

    writecommand(0xE0); //Set Gamma
    writedata(0x0F);
    writedata(0x2A);
    writedata(0x28);
    writedata(0x08);
    writedata(0x0E);
    writedata(0x08);
    writedata(0x54);
    writedata(0xA9);
    writedata(0x43);
    writedata(0x0A);
    writedata(0x0F);
    writedata(0x00);
    writedata(0x00);
    writedata(0x00);
    writedata(0x00);

    writecommand(0XE1); //Set Gamma
    writedata(0x00);
    writedata(0x15);
    writedata(0x17);
    writedata(0x07);
    writedata(0x11);
    writedata(0x06);
    writedata(0x2B);
    writedata(0x56);
    writedata(0x3C);
    writedata(0x05);
    writedata(0x10);
    writedata(0x0F);
    writedata(0x3F);
    writedata(0x3F);
    writedata(0x0F);

    writecommand(0x2B);
    writedata(0x00);
    writedata(0x00);
    writedata(0x01);
    writedata(0x3f);

    writecommand(0x2A);
    writedata(0x00);
    writedata(0x00);
    writedata(0x00);
    writedata(0xef);

    writecommand(0x11); //Exit Sleep

    // end_tft_write();
    sleep_ms(120); // delay(120);
    // begin_tft_write();

    writecommand(0x29); //Display on
}
#endif

static void _lcd_ili9341_init() {

#if defined(_LCD_ILI9341_INIT_METHOD_CUSTOM)
    _lcd_ili9341_init_custom();
#elif defined(_LCD_ILI9341_INIT_METHOD_ECE362)
    _lcd_ili9341_init_ece362();
#elif defined(_LCD_ILI9341_INIT_METHOD_POSTMODERN)
    _lcd_ili9341_init_postmodern();
#elif defined(_LCD_ILI9341_INIT_METHOD_BODMER1)
    _lcd_ili9341_init_bodmer1();
#elif defined(_LCD_ILI9341_INIT_METHOD_BODMER2)
    _lcd_ili9341_init_bodmer2();
#endif
}

void lcd_init() {

    // Initialize globals
    _lcd_gs.cs_pin = _LCD_CSn_PIN;
    _lcd_gs.sck_pin = _LCD_SCK_PIN;
    _lcd_gs.sdo_pin = _LCD_TX_PIN;
    _lcd_gs.dc_pin = _LCD_DC_PIN;
    _lcd_gs.reset_pin = _LCD_nRESET_PIN;
    _lcd_gs.spi = SPI_INSTANCE(_LCD_TX_PIN>>3);
    // lcd_set_dir(LCD_DIR_NORMAL);
    _lcd_gs.width = 240;
    _lcd_gs.height = 320;

    // Initialize GPIO SIO pins
    gpio_init_mask(1<<_LCD_nRESET_PIN | 1<<_LCD_DC_PIN);
    gpio_set_dir_out_masked64(1<<_LCD_nRESET_PIN | 1<<_LCD_DC_PIN);
    _LCD_RESET_PUT(1);
    _LCD_DATA_PUT(0);

    // Initialize SDI and GPIO SDI pins
    uint64_t mask = ((uint64_t) 1)<<_LCD_CSn_PIN
                  | ((uint64_t) 1)<<_LCD_TX_PIN
                  | ((uint64_t) 1)<<_LCD_SCK_PIN;
    gpio_set_function_masked64(mask, GPIO_FUNC_SPI);
    spi_init(_lcd_gs.spi, 100000000);
    spi_set_format(_lcd_gs.spi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    // Initialize LCD display hardware
    lcd_hard_reset();
    _lcd_ili9341_init();
}

void lcd_deinit() {

    lcd_hard_reset();
    uint64_t mask = ((uint64_t) 1)<<_lcd_gs.cs_pin
                  | ((uint64_t) 1)<<_lcd_gs.sdo_pin
                  | ((uint64_t) 1)<<_lcd_gs.sck_pin
                  | ((uint64_t) 1)<<_lcd_gs.dc_pin
                  | ((uint64_t) 1)<<_lcd_gs.reset_pin;
    gpio_set_function_masked64(mask, GPIO_FUNC_NULL);

    spi_deinit(0);
}


/* ========== PLOTTING ========== */


void lcd_plot_buf(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
        uint16_t *buf) {
    // printf("DEBUG: Fill rect: x=%u, y=%u, w=%u, h=%u\n", x, y, w, h);
    lcd_addr_set(x, y, (x + w - 1), (y + h - 1));
    lcd_send_cmd(LCD_CMD_RAMWR);
    lcd_send_data16(w*h, buf);
    lcd_send_cmd(LCD_CMD_NOP);
}

void lcd_plot_gen(uint16_t x, uint16_t y, uint16_t w, uint16_t h, lcd_gen_t gen) {
    lcd_addr_set(x, y, (x + w - 1), (y + h - 1));
    lcd_send_cmd(LCD_CMD_RAMWR);
    while(spi_is_busy(_lcd_gs.spi));
    spi_set_format(_lcd_gs.spi, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    _LCD_DATA_PUT(1);
    // spi_write16_blocking(_lcd_gs.spi, data, data_len);
    uint16_t clr;
    for(uint16_t _y = 0; _y < h; _y++) for(uint16_t _x = 0; _x < w; _x++) {
        clr = gen(_x, _y);
        spi_write16_blocking(_lcd_gs.spi, &clr, 1);
    }
    _LCD_DATA_PUT(0);
    spi_set_format(_lcd_gs.spi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    lcd_send_cmd(LCD_CMD_NOP);
}

inline void lcd_plot_fill_buf(uint16_t *buf) {
    lcd_plot_buf(0, 0, lcd_get_width(), lcd_get_height(), buf);
}


void lcd_plot_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
        lcd_color_t rgb) {
    if(w == 0) w = 1;
    if(h == 0) h = 1;
    size_t area = w * h;
    uint16_t buf[area];
    for(size_t i = 0; i < area; i++) buf[i] = rgb;
    lcd_plot_buf(x, y, w, h, buf);
}

inline void lcd_plot_fill(lcd_color_t rgb) {
    lcd_plot_fill_rect(0, 0, lcd_get_width(), lcd_get_height(), rgb);
}

inline void lcd_plot_point(uint16_t x, uint16_t y, lcd_color_t rgb) {
    lcd_plot_fill_rect(x, y, 1, 1, rgb);
}


// void lcd_plot_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
//         lcd_color_t rgb) {
        
//     if(x1 < x0) {
//         uint16_t swp = x0;
//         x0 = x1;
//         x1 = swp;
//     }
//     if(y1 < y0) {
//         uint16_t swp = y0;
//         y0 = y1;
//         y1 = swp;
//     }
    
//     uint16_t dx = x1 - x0;
//     uint16_t dy = y1 - y0;

//     uint16_t dp = dy + dy - dx;

//     if(dx > dy) {
//         for(uint16_t x = x0; x < x1; x++) {

//         }
//     } else {

//     }
// }

void lcd_plot_horz_line(uint16_t x0, uint16_t x1, uint16_t y, lcd_color_t clr) {
    lcd_plot_fill_rect(x0, y, x1-x0, 1, clr);
}

void lcd_plot_vert_line(uint16_t x, uint16_t y0, uint16_t y1, lcd_color_t clr) {
    lcd_plot_fill_rect(x, y0, 1, y1-y0, clr);
}


// void lcd_plot_poly(size_t num_verts, uint16_t *verts,
//         lcd_color_t rgb) {
//     if(num_verts == 0) return;
//     if(num_verts == 1) {
//         lcd_plot_point(verts[0], verts[1], rgb);
//         return;
//     }

//     for(size_t i = 1; i < num_verts; i++)
//         lcd_plot_line(verts[2*i-2], verts[2*i-1], verts[2*i], verts[2*i+1], rgb);
//     lcd_plot_line(verts[0], verts[1], verts[2*num_verts-2], verts[2*num_verts-1], rgb);
// }

inline void lcd_plot_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
        lcd_color_t rgb) {
    // lcd_plot_poly(4, (uint16_t[]) {
    //     x, y,
    //     (x + w), y,
    //     (x + w), (y + h),
    //     x, (y + h)
    // }, rgb);
    lcd_plot_horz_line(x, x+w, y, rgb);
    lcd_plot_horz_line(x, x+w, y+h-1, rgb);
    lcd_plot_vert_line(x, y, y+h, rgb);
    lcd_plot_vert_line(x+w-1, y, y+h, rgb);
}


void lcd_plot_circle(uint16_t x, uint16_t y, uint16_t r, lcd_color_t clr) {
    
    int xnc = 0, ync = r, d;
    d = 3 - 2 * r;

    while (xnc <= ync) {
        lcd_plot_point(x + xnc, y + ync, clr);
        lcd_plot_point(x - xnc, y + ync, clr);
        lcd_plot_point(x + xnc, y - ync, clr);
        lcd_plot_point(x - xnc, y - ync, clr);
        lcd_plot_point(x + ync, y + xnc, clr);
        lcd_plot_point(x - ync, y + xnc, clr);
        lcd_plot_point(x + ync, y - xnc, clr);
        lcd_plot_point(x - ync, y - xnc, clr);
        if (d < 0) {
            d = d + 4 * xnc + 6;
        } else {
            d = d + 4 * (xnc - ync) + 10;
            ync--;
        }
        xnc++;
    }
}

void lcd_plot_fill_circle(uint16_t x, uint16_t y, uint16_t r, lcd_color_t clr) {
    
    int xnc = 0, ync = r, yi, d;
    d = 3 - 2 * r;
    
    while (xnc <= ync) {
        for (yi = xnc; yi <= ync; yi++) {
            lcd_plot_point(x + xnc, y + yi, clr);
            lcd_plot_point(x - xnc, y + yi, clr);
            lcd_plot_point(x + xnc, y - yi, clr);
            lcd_plot_point(x - xnc, y - yi, clr);
            lcd_plot_point(x + yi, y + xnc, clr);
            lcd_plot_point(x - yi, y + xnc, clr);
            lcd_plot_point(x + yi, y - xnc, clr);
            lcd_plot_point(x - yi, y - xnc, clr);
        }

        if (d < 0) {
            d = d + 4 * xnc + 6;
        } else {
            d = d + 4 * (xnc - ync) + 10;
            ync--;
        }
        xnc++;
    }
}


// void lcd_plot_fill_poly(size_t num_verts, uint16_t verts[2*num_verts], lcd_color_t rgb) {}


void lcd_plot_bmp_img(uint16_t x, uint16_t y, lcd_bmp_img_t *img, lcd_color_t fg, lcd_color_t bg) {

    lcd_color_t buf[img->w*img->h];
    size_t i;
    for(uint y = 0; y < img->h; y++) for(uint x = 0; x < img->w; x++) {
        i = img->w * y + x;
        buf[i] = img->arr[i>>3]>>(i&0x7) & 0x1 ? fg : bg;
    }
    lcd_plot_buf(x, y, img->w, img->h, buf);
}


// void lcd_plot_image(uint16_t x, uint16_t y, lcd_image_t image) {
//     lcd_plot_buf(x, y, image.width, image.height, image.pixel_data);
// }


/* ========== TEXT ========== */

static void _lcd_plot_char(uint16_t x, uint16_t y, char c, lcd_color_t fg, lcd_color_t bg) {
    lcd_color_t buf[FONT_HEIGHT*FONT_WIDTHS[c-' ']];
    int i0 = 0;
    for(int i = 0; i < c - ' '; i++) i0 += FONT_HEIGHT*FONT_WIDTHS[i];
    for(int i = 0; i < FONT_HEIGHT*FONT_WIDTHS[c-' ']; i++) {
        if((FONT[(i+i0)>>3]>>((i+i0) & 0x7)) & 1) buf[i] = fg;
        else buf[i] = bg;
    }
    lcd_plot_buf(x, y, FONT_WIDTHS[c-' '], FONT_HEIGHT, buf);
}

void lcd_plot_text(uint16_t x, uint16_t y, const char *text, lcd_color_t fg, lcd_color_t bg) {
    for(int i = 0; i < strlen(text); i++) {
        _lcd_plot_char(x, y, text[i], fg, bg);
        x += FONT_WIDTHS[text[i]-' '];
    }
}
uint16_t lcd_text_width(const char *text) {
    uint16_t w = 0;
    for(int i = 0 ; i < strlen(text); i++) w += FONT_WIDTHS[text[i] - ' '];
    return w;
}
inline uint16_t lcd_text_height(__unused const char *text) { return FONT_HEIGHT; }

static void _lcd_plot_char_bold(uint16_t x, uint16_t y, char c, lcd_color_t fg, lcd_color_t bg) {
    lcd_color_t buf[FONT_BOLD_HEIGHT*FONT_BOLD_WIDTHS[c-' ']];
    int i0 = 0;
    for(int i = 0; i < c - ' '; i++) i0 += FONT_BOLD_HEIGHT*FONT_BOLD_WIDTHS[i];
    for(int i = 0; i < FONT_BOLD_HEIGHT*FONT_BOLD_WIDTHS[c-' ']; i++) {
        if((FONT_BOLD[(i+i0)>>3]>>((i+i0) & 0x7)) & 1) buf[i] = fg;
        else buf[i] = bg;
    }
    lcd_plot_buf(x, y, FONT_BOLD_WIDTHS[c-' '], FONT_BOLD_HEIGHT, buf);
}
inline uint16_t lcd_text_bold_height(__unused const char *text) { return FONT_BOLD_HEIGHT; }

void lcd_plot_text_bold(uint16_t x, uint16_t y, const char *text, lcd_color_t fg, lcd_color_t bg) {
    for(int i = 0; i < strlen(text); i++) {
        _lcd_plot_char_bold(x, y, text[i], fg, bg);
        x += FONT_BOLD_WIDTHS[text[i]-' '];
    }
}
uint16_t lcd_text_bold_width(const char *text) {
    uint16_t w = 0;
    for(int i = 0 ; i < strlen(text); i++) w += FONT_BOLD_WIDTHS[text[i] - ' '];
    return w;
}

static void _lcd_plot_char_large(uint16_t x, uint16_t y, char c, lcd_color_t fg, lcd_color_t bg) {
    lcd_color_t buf[FONT_LARGE_HEIGHT*FONT_LARGE_WIDTH];
    int i0 = FONT_LARGE_HEIGHT * FONT_LARGE_WIDTH;
    switch(c) {
        case ' ': i0 *= 0; break;
        case '#': i0 *= 1; break;
        case '0': i0 *= 2; break;
        case '1': i0 *= 3; break;
        case '2': i0 *= 4; break;
        case '3': i0 *= 5; break;
        case '4': i0 *= 6; break;
        case '5': i0 *= 7; break;
        case '6': i0 *= 8; break;
        case '7': i0 *= 9; break;
        case '8': i0 *= 10; break;
        case '9': i0 *= 11; break;
        case 'A': i0 *= 12; break;
        case 'B': i0 *= 13; break;
        case 'C': i0 *= 14; break;
        case 'D': i0 *= 15; break;
        case 'E': i0 *= 16; break;
        case 'F': i0 *= 17; break;
        case 'G': i0 *= 18; break;
        case 'b': i0 *= 19; break;
    }
    for(int i = 0; i < FONT_LARGE_HEIGHT*FONT_LARGE_WIDTH; i++) {
        uint8_t p = (FONT_LARGE[(i+i+i0+i0)>>3]>>((i+i+i0+i0) & 0x7)) & 0x3;
        if(p & 0x1) buf[i] = fg;
        else if(p & 0x2) buf[i] = lcd_color(0, 0, 0);
        else buf[i] = bg;
    }
    lcd_plot_buf(x, y, FONT_LARGE_WIDTH, FONT_LARGE_HEIGHT, buf);
}
void lcd_plot_text_large(uint16_t x, uint16_t y, const char *text, lcd_color_t fg, lcd_color_t bg) {
    for(int i = 0; i < strlen(text); i++) {
        _lcd_plot_char_large(x, y, text[i], fg, bg);
        x += FONT_LARGE_WIDTH;
    }
}
uint16_t lcd_text_large_width(const char *text) {
    return strlen(text) * FONT_LARGE_WIDTH;
}
inline uint16_t lcd_text_large_height(__unused const char *text) { return FONT_LARGE_HEIGHT; }

/* ========== LCD COMMANDS ========== */


void lcd_hard_reset() {
    _LCD_RESET_PUT(0);
    sleep_ms(200); //TODO adjust delay
    _LCD_RESET_PUT(1);
    sleep_ms(200);
}

inline void lcd_soft_reset() { lcd_send_cmd(LCD_CMD_SWRESET); }


inline void lcd_sleep(bool enable) {
    lcd_send_cmd(enable ? LCD_CMD_SLPIN : LCD_CMD_SLPOUT);
}

inline void lcd_invert(bool enable) {
    lcd_send_cmd(enable ? LCD_CMD_DINVON : LCD_CMD_DINVOFF);
}

inline void lcd_display_enable(bool enable) {
    lcd_send_cmd(enable ? LCD_CMD_DISPON : LCD_CMD_DISPOFF);
}

inline void lcd_col_addr_set(uint16_t start_col, uint16_t end_col) {
    lcd_send_cmd_params(LCD_CMD_CASET, 4,
            (uint8_t[]) { start_col>>8, start_col, end_col>>8, end_col });
}
inline void lcd_row_addr_set(uint16_t start_row, uint16_t end_row) {
    lcd_send_cmd_params(LCD_CMD_PASET, 4,
            (uint8_t[]) { start_row>>8, start_row, end_row>>8, end_row });
}
inline void lcd_addr_set(uint16_t start_col, uint16_t start_row, uint16_t end_col, uint16_t end_row) {
    lcd_col_addr_set(start_col, end_col);
    lcd_row_addr_set(start_row, end_row);
}

inline void lcd_partial_mode(bool enable) {
    lcd_send_cmd(enable ? LCD_CMD_PTLON : LCD_CMD_NORON);
}
inline void lcd_partial_area(uint16_t start_row, uint16_t end_row, bool enable) {
    lcd_send_cmd_params(LCD_CMD_PTLAR, 4,
            (uint8_t[]) { start_row>>8, start_row, end_row>>8, end_row });
    lcd_partial_mode(enable);
}

inline void lcd_idle(bool enable) {
    lcd_send_cmd(enable ? LCD_CMD_IDMON : LCD_CMD_IDMOFF);
}

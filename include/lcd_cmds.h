
#ifndef LCD_CMDS_1038572913
#define LCD_CMDS_1038572913

#include <stdint.h>

#define LCD_CMD_NOP ((uint8_t) 0x00) // No Operation
#define LCD_CMD_SWRESET ((uint8_t) 0x01) // Software Reset
// Read Display Identification Information
// ...
// Read Display Self-Diagnostic Result
#define LCD_CMD_SLPIN ((uint8_t) 0x10) // Enter Sleep Mode
#define LCD_CMD_SLPOUT ((uint8_t) 0x11) // Sleep Out
#define LCD_CMD_PTLON ((uint8_t) 0x12) // Partial Mode On
#define LCD_CMD_NORON ((uint8_t) 0x13) // Normal Mode On (Partial Mode Off)
#define LCD_CMD_DINVOFF ((uint8_t) 0x20) // Display Inversion Off
#define LCD_CMD_DINVON ((uint8_t) 0x21) // Display Inversion On
// Gamma Set
#define LCD_CMD_DISPOFF ((uint8_t) 0x28) // Display Off
#define LCD_CMD_DISPON ((uint8_t) 0x29) // Display On
#define LCD_CMD_CASET ((uint8_t) 0x2a) // Column Address Set
#define LCD_CMD_PASET ((uint8_t) 0x2b) // Page Address Set
#define LCD_CMD_RAMWR ((uint8_t) 0x2c) // Memory Write
// Color SET
// Memory Read
#define LCD_CMD_PTLAR ((uint8_t) 0x30) // Partial Area
#define LCD_CMD_VSCRDEF ((uint8_t) 0x33) // Vertical Scrolling Definition
// Tearing Effect Line Off
// Tearing Effect Line On

#define LCD_CMD_MADCTL ((uint8_t) 0x36) // Memory Access Control
#define LCD_CMD_MADCTL_MY ((uint8_t) 0x80) // Row Address Order
#define LCD_CMD_MADCTL_MX ((uint8_t) 0x40) // Column Address Order
#define LCD_CMD_MADCTL_MV ((uint8_t) 0x20) // Row / Column Exchange
#define LCD_CMD_MADCTL_ML ((uint8_t) 0x10) // Vertical Refresh Order
#define LCD_CMD_MADCTL_BGR ((uint8_t) 0x08) // RGB-BGR Order
#define LCD_CMD_MADCTL_MH ((uint8_t) 0x04) // Horizontal Refresh Order

#define LCD_CMD_VSCRSADD ((uint8_t) 0x37) // Vertical Scrolling Start Address
#define LCD_CMD_IDMOFF ((uint8_t) 0x38) // Idle Mode Off
#define LCD_CMD_IDMON ((uint8_t) 0x39) // Idle Mode On

#define LCD_CMD_PIXSET ((uint8_t) 0x3a) // Pixel Format Set
#define LCD_CMD_PIXSET_16BITS ((uint8_t) 0x55)
// #define LCD_CMD_PIXSET_18BITS ((uint8_t) 0x66)

#define LCD_CMD_RAMWRCONT ((uint8_t) 0x3c) // Write Memory Continue
// Read Memory Continue
// ...
// Get Scanline
// #define LCD_CMD_WRDISBV ((uint8_t) 0x51) // Write Display Brightness
// Read Display Brightness

// #define LCD_CMD_WRCTRLD ((uint8_t) 0x53) // Write CTRL Display
// #define LCD_CMD_WRCTRLD_BCTRL ((uint8_t) 0x20) // Brightness Control Block
// #define LCD_CMD_WRCTRLD_DD ((uint8_t) 0x08) // Display Dimming
// #define LCD_CMD_WRCTRLD_BL ((uint8_t) 0x04) // Backlight Control
// Read CTRL Display

#define LCD_CMD_WRCABC ((uint8_t) 0x55) // Write Content Adaptive Brightness Control
#define LCD_CMD_WRCABC_OFF ((uint8_t) 0x00) // Off
#define LCD_CMD_WRCABC_UIIMG ((uint8_t) 0x01) // User Interface Image
#define LCD_CMD_WRCABC_SPIC ((uint8_t) 0x02) // Still Picture
#define LCD_CMD_WRCABC_MIMG ((uint8_t) 0x03) // Moving Image
// Read Content Adaptive Brightness Control

#define LCD_CMD_WRCABCMB ((uint8_t) 0x5e) // Write CABC Minimum Brightness
// Read CABC Minimum Brightness
// ...
// Read ID3

// Extended Command Set

#endif

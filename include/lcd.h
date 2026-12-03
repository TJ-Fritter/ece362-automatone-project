
#ifndef LCD_1947362648
#define LCD_1947362648

#include <pico/stdlib.h>

// typedef enum { LCD_DIR_NORMAL, LCD_DIR_LEFT, LCD_DIR_UPSIDEDOWN, LCD_DIR_RIGHT } lcd_dir_t;
typedef uint16_t lcd_color_t;
// typedef struct {
//     size_t width, height;
//     uint16_t *pixel_data;
// } lcd_image_t;

/**
 * Create a 16-bit representation of a color.
 *
 * @param red
 * Red value [0, 256)
 * 
 * @param green
 * Green value [0, 256)
 * 
 * @param blue
 * Blue value [0, 256)
 * 
 * @return 16-bit color
 */
lcd_color_t lcd_color(uint8_t red, uint8_t green, uint8_t blue);

/**
 * Create a 16-bit representation of a color from the hsv colorspace.
 * 
 * @param hue
 * Hue value [0, 360)
 * 
 * @param sat
 * Saturation value [0, 1]
 * 
 * @param val
 * Value value [0, 1]
 * 
 * @return 16-bit color
 */
lcd_color_t lcd_color_hsv(float hue, float sat, float val);

/**
 * Load image array as an LCD image structure.
 * 
 * @param image_arr[]
 * Array representing an image
 * 
 * @return LCD image structure representing the image array
 */
// lcd_image_t lcd_load_image(uint16_t image_arr[]);

/**
 * Get width of LCD space. Dependent on partial area and orientation.
 * 
 * @return width
 */
uint16_t lcd_get_width();

/**
 * Get height of LCD space. Dependent on partial area and orientation.
 * 
 * @return height
 */
uint16_t lcd_get_height();

/**
 * Set the orientation of the LCD display.
 * 
 * @param dir
 * Orientation of display
 */
// void lcd_set_dir(lcd_dir_t dir);


/**
 * Initialize SPI hardware and LCD display hardware
 * 
 * @param cs_pin
 * SPI Chip Select GPIO (CS/CSn) pin number
 * 
 * @param sck_pin
 * SPI Synchronization Clock (SCK) GPIO pin number
 * 
 * @param sdo_pin
 * SPI Serial Data Out (SDO/TX/MOSI) GPIO pin number
 * 
 * @param dc_pin
 * Data / Control (D/C) GPIO pin number
 * 
 * @param reset_pin
 * Reset (nRESET) GPIO pin number
 */
void lcd_init();

/**
 * Deinitialize SPI hardware and LCD display;
 */
void lcd_deinit();


/**
 * Send a command to the LCD display via SPI. (See lcd_cmd.h for a list of
 * commands.)
 * 
 * @param cmd
 * The command to send to the LCD display
 */
void lcd_send_cmd(uint8_t cmd);

/**
 * Send a command and parameters to the LCD display via SPI.
 * 
 * @param cmd
 * The command to send to the LCD display
 * 
 * @param num_params
 * The number of parameters to send after the command
 * 
 * @param params[num_params]
 * An array of parameters to send after the command
 */
void lcd_send_cmd_params(uint8_t cmd, size_t num_params, uint8_t *params);

/**
 * Send 8-bit data to the LCD display via SPI.
 * 
 * @param data_len
 * Number of bytes to send
 * 
 * @param data[data_len]
 * Array of data to send
 */
void lcd_send_data(size_t data_len, uint8_t *data);

/**
 * Send a single byte of data to the LCD display via SPI.
 * 
 * @param data
 * The byte of data to send
 */
void lcd_send_data_single(uint8_t data);

/**
 * Send 16-bit data to the LCD display via SPI.
 * 
 * @param data_len
 * Number of half-words to send
 * 
 * @param data[data_len]
 * Array of data to send
 */
void lcd_send_data16(size_t data_len, uint16_t *data);


/**
 * Draw a rectangular buffer of color data to the LCD display.
 * 
 * @param x
 * Horizontal starting position
 * 
 * @param y
 * Vertical starting position
 * 
 * @param w
 * Width of rectangular buffer
 * 
 * @param h
 * Height of rectangular buffer
 * 
 * @param buf[w*h]
 * Rectangular buffer of color data
 */
void lcd_plot_buf(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t *buf);

typedef lcd_color_t (*lcd_gen_t)(uint16_t x, uint16_t y);
void lcd_plot_gen(uint16_t x, uint16_t y, uint16_t w, uint16_t h, lcd_gen_t gen);

/**
 * Fill the LCD display from a buffer of color data.
 * 
 * @param buf[lcd_get_width()*lcd_get_height()]
 * Buffer of color data
 */
void lcd_plot_fill_buf(uint16_t *buf);

/**
 * Draw and fill a rectangle to the LCD display.
 * 
 * @param x
 * Horizontal starting position
 * 
 * @param y
 * Vertical starting position
 * 
 * @param w
 * Width of rectangle
 * 
 * @param h
 * Height of rectangle
 * 
 * @param clr
 * Color of rectangle
 */
void lcd_plot_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, lcd_color_t clr);

/**
 * Fill the LCD display with a single color.
 * 
 * @param clr
 * Color to fill
 */
void lcd_plot_fill(lcd_color_t clr);

/**
 * Draw a point to the LCD display.
 * 
 * @param x
 * Horizontal position
 * 
 * @param y
 * Vertical position
 * 
 * @param clr
 * Color of point
 */
void lcd_plot_point(uint16_t x, uint16_t y, lcd_color_t clr);

void lcd_plot_circle(uint16_t x, uint16_t y, uint16_t r, lcd_color_t clr);
void lcd_plot_fill_circle(uint16_t x, uint16_t y, uint16_t r, lcd_color_t clr);

/**
 * Draw a line to the LCD display.
 * NOT IMPLEMENTED
 * USED BY
 * lcd_plot_poly
 * 
 * @param x0
 * Horizontal location of starting point
 * 
 * @param y0
 * Vertical location of starting point
 * 
 * @param x1
 * Horizontal location of ending point
 * 
 * @param y1
 * Vertical location of ending point
 * 
 * @param clr
 * Color of line
 */
// void lcd_plot_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, lcd_color_t clr);
void lcd_plot_horz_line(uint16_t x0, uint16_t x1, uint16_t y, lcd_color_t clr);
void lcd_plot_vert_line(uint16_t x, uint16_t y0, uint16_t y1, lcd_color_t clr);

/**
 * Draw a polygon to the LCD display.
 * USES
 * lcd_plot_line
 * NOT IMPLEMENTED
 * USED BY
 * lcd_plot_rect
 * 
 * @param num_verts
 * Number of vertices
 * 
 * @param verts[2*num_verts]
 * Array of vertices represented by x and y pairs
 * 
 * @param clr
 * Color of polygon
 */
// void lcd_plot_poly(size_t num_verts, uint16_t *verts, lcd_color_t clr);

/**
 * Draw a rectangle to the LCD display.
 * USES
 * lcd_plot_poly
 * NOT IMPLEMENTED
 * 
 * @param x
 * Horizontal starting position
 * 
 * @param y
 * Vertical starting position
 * 
 * @param w
 * Width of rectangle
 * 
 * @param h
 * Height of rectangle
 * 
 * @param clr
 * Color of rectangle
 */
void lcd_plot_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, lcd_color_t clr);

/**
 * Draw and fill a polygon to the LCD display.
 * NOT IMPLEMENTED
 * 
 * @param num_verts
 * Number of vertices
 * 
 * @param verts[2*num_verts]
 * Array of vertices represented by x and y pairs
 * 
 * @param clr
 * Color of polygon
 */
// void lcd_plot_fill_poly(size_t num_verts, uint16_t *verts, lcd_color_t clr);

void lcd_plot_text(uint16_t x, uint16_t y, const char *text, lcd_color_t fg, lcd_color_t bg);
uint16_t lcd_text_width(const char *text);
uint16_t lcd_text_height();
void lcd_plot_text_bold(uint16_t x, uint16_t y, const char *text, lcd_color_t fg, lcd_color_t bg);
uint16_t lcd_text_bold_width(const char *text);
uint16_t lcd_text_bold_height();
void lcd_plot_text_large(uint16_t x, uint16_t y, const char *text, lcd_color_t fg, lcd_color_t bg);
uint16_t lcd_text_large_width(const char *text);
uint16_t lcd_text_large_height();


typedef struct {
    uint16_t w, h;
    uint8_t *arr;
} lcd_bmp_img_t;

void lcd_plot_bmp_img(uint16_t x, uint16_t y, lcd_bmp_img_t *img, lcd_color_t fg, lcd_color_t bg);


#ifdef LCD_IMG_ENABLE
/**
 * Draw image to the LCD display.
 * NOT IMPLEMENTED
 * 
 * @param x
 * Horizontal starting position
 * 
 * @param y
 * Vertical starting position
 * 
 * @param image
 * Image to draw
 */
void lcd_plot_image(uint16_t x, uint16_t, y, lcd_image_t *image);
#endif


// Perform a hardware reset of the LCD display. This function is time-expensive.
void lcd_hard_reset();
void lcd_soft_reset(); // Perform a software reset of the LCD display.

/**
 * Enable/Disable LCD display sleep mode.
 * @todo add desc of sleep mode
 * 
 * @param enable
 * Wake if 0, sleep otherwise
 */
void lcd_sleep(bool enable);

/**
 * Enable/Disable LCD display inversion. Inversion inverts the colors displayed
 * by the LCD display.
 * 
 * @param enable
 * Turn inversion off if 0, turn inversion on otherwise
 */
void lcd_invert(bool enable);

/**
 * Enable/Disable LCD display.
 * 
 * @param enable
 * Turn display off if 0, otherwise turn display on
 */
void lcd_display_enable(bool enable);

/**
 * Set the column address range for writing memory.
 * 
 * @param start_col
 * Start column [0, lcd_get_width()]
 * 
 * @param end_col
 * End column [start_col lcd_get_width()]
 */
void lcd_col_addr_set(uint16_t start_col, uint16_t end_col);

/**
 * Set the row address range for writing memory.
 * 
 * @param start_row
 * Start row [0, lcd_get_height()]
 * 
 * @param end_row
 * End row [start_row lcd_get_height()]
 */
void lcd_row_addr_set(uint16_t start_row, uint16_t end_row);

/**
 * Set the column and row address range for writing memory.
 * 
 * @param start_col
 * Start column [0, lcd_get_width()]
 * 
 * @param start_row
 * Start row [0, lcd_get_height()]
 * 
 * @param end_col
 * End column [start_col lcd_get_width()]
 * 
 * @param end_row
 * End row [start_row lcd_get_height()]
 */
void lcd_addr_set(uint16_t start_col, uint16_t start_row, uint16_t end_col, uint16_t end_row);

/**
 * Enable/Disable partial mode.
 * @todo add desc of partial mode
 * 
 * @param enable
 * Turn on normal mode if 0, otherwise turn on partial mode
 */
void lcd_partial_mode(bool enable);

/**
 * Set area for partial mode.
 * 
 * @param start_row
 * Start row [0, lcd_get_height()]
 * 
 * @param end_row
 * End row [start_row, lcd_get_height()];
 * 
 * @param enable
 * Turn on normal mode if 0, otherwise turn on partial mode
 */
void lcd_partial_area(uint16_t start_row, uint16_t end_row, bool enable);

/**
 * Enable/Disable idle mode. Idle mode reduces the color representation of the
 * LCD display.
 * 
 * @param enable
 * Turn off idle mode if 0, otherwise turn on idle mode.
 */
void lcd_idle(bool enable);

#endif

#include "lcd.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include <math.h>
#include <stdio.h>

#define WHITE 0xffff
#define BLACK 0x0000
#define BLUE 0x4c5f
#define RED 0xf800
#define GRAY 0xc618

static lcd_pins_t pins;
static bool pins_configured;
static lcd_settings_t settings = { .volume = 50, .waveform = LCD_SINE };
static lcd_screen_t screen = LCD_MAIN;
static lcd_event_callback_t callback;
static bool ready, update_screen = true;
static size_t selected;
static bool pot_synced;
static char note[8] = "--", status[32] = "READY";
static float frequency, cents;
static uint8_t level;
static const char *const *songs;
static size_t song_count;
static uint16_t wave_samples[80];
static size_t wave_count;
static const char *const waves[] = {"SINE", "SQUARE", "TRIANGLE"};

//store pixels for each character drawn
static const uint8_t font[][5] = {
    {0x3e,0x51,0x49,0x45,0x3e},{0,0x42,0x7f,0x40,0},{0x42,0x61,0x51,0x49,0x46},
    {0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},
    {0x3c,0x4a,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1e},
    {0x7e,0x11,0x11,0x11,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},
    {0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,9,9,9,1},
    {0x3e,0x41,0x49,0x49,0x7a},{0x7f,8,8,8,0x7f},{0,0x41,0x7f,0x41,0},
    {0x20,0x40,0x41,0x3f,1},{0x7f,8,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},
    {0x7f,2,0xc,2,0x7f},{0x7f,4,8,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},
    {0x7f,9,9,9,6},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,9,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31},{1,1,0x7f,1,1},{0x3f,0x40,0x40,0x40,0x3f},
    {0x1f,0x20,0x40,0x20,0x1f},{0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,8,0x14,0x63},
    {7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}
};

static void lcd_spi_write_byte(spi_inst_t *spi, uint16_t value) {
    while (spi_is_busy(spi)) {
        tight_loop_contents();
    }
    while (!spi_is_writable(spi)) {
        tight_loop_contents();
    }
    spi_get_hw(spi)->dr = (uint8_t)value;
    while (spi_is_busy(spi)) {
        tight_loop_contents();
    }
    while (spi_is_readable(spi)) {
        (void)spi_get_hw(spi)->dr;
    }
}

void lcd_send_spi_cmd(spi_inst_t *spi, uint16_t value) {
    if (!pins_configured) {
        return;
    }
    gpio_put(pins.dc, 0);
    gpio_put(pins.cs, 0);
    lcd_spi_write_byte(spi, value);
    gpio_put(pins.cs, 1);
}

void lcd_send_spi_data(spi_inst_t *spi, uint16_t value) {
    if (!pins_configured) {
        return;
    }
    gpio_put(pins.dc, 1);
    gpio_put(pins.cs, 0);
    lcd_spi_write_byte(spi, value);
    gpio_put(pins.cs, 1);
}

static void command(uint8_t cmd, const uint8_t *data, size_t n) {
    lcd_send_spi_cmd(spi0, cmd);
    if (n) {
        gpio_put(pins.dc, 1);
        gpio_put(pins.cs, 0);
        spi_write_blocking(spi0, data, n);
        gpio_put(pins.cs, 1);
    }
}

static void rect(int x, int y, int w, int h, uint16_t color) {
    if (!ready || x < 0 || y < 0 || x >= LCD_WIDTH || y >= LCD_HEIGHT || w <= 0 || h <= 0)
        return;
    if (x+w > LCD_WIDTH)
        w = LCD_WIDTH-x;
    if (y+h > LCD_HEIGHT)
        h = LCD_HEIGHT-y;
        
    uint8_t a[] = {x >> 8, x, (x+w-1) >> 8, x+w-1};
    uint8_t b[] = {y >> 8, y, (y+h-1) >> 8, y+h-1};
    command(0x2a, a, 4);
    command(0x2b, b, 4);
    command(0x2c, NULL, 0);

    uint8_t pixels[128];
    for (size_t i = 0; i<sizeof pixels; i += 2) {
        pixels[i] = color >> 8;
        pixels[i+1] = color;
    }
    gpio_put(pins.dc, 1);
    gpio_put(pins.cs, 0);
    size_t remaining = (size_t)w*h*2;

    while (remaining) {
        size_t n = remaining > sizeof pixels ? sizeof pixels : remaining;
        spi_write_blocking(spi0, pixels, n);
        remaining -= n;
    }
    gpio_put(pins.cs, 1);
}

static void text(int x, int y, const char *s, int scale, uint16_t color) {
    if (!s)
        return;
    for (; *s && x+5*scale <= LCD_WIDTH; s++, x += 6*scale) {
        unsigned char c = (unsigned char)*s;
        if (c >= 'a' && c <= 'z')
            c -= 32;
        const uint8_t *g = NULL;
        if (c >= '0' && c <= '9')
            g = font[c-'0'];
        if (c >= 'A' && c<='Z')
            g = font[10+c-'A'];
        for (int col = 0; col < 5; col++) {
            uint8_t bits = g ? g[col] : 0;
            if (c == '-')
                bits = 8;
            if (c == ':')
                bits = 0x14;
            if (c == '.')
                bits = 0x40;
            if (c == '+')
                bits = col == 2 ? 0x3e : 8;
            if (c=='#')
                bits = (col == 1 || col == 3) ? 0x7f : 0x14;
            if (c=='%')
                bits = col==0 ? 0x63 : col == 4 ? 0x63 : (1 << (5-col));
            for (int row = 0; row<7; row++)
                if (bits&(1 << row))
                    rect(x+col*scale,y+row*scale,scale,scale,color);
        }
    }
}

static void bar(int x,int y,int w,int h,unsigned percent,uint16_t color) {
    rect(x,y,w,h,BLACK);
    rect(x+2, y+2,w-4,h-4,WHITE);
    rect(x+2,y+2,(w-4)*(int)percent/100,h-4,color);
}

static void wave_icon(int x,int y) {
    for (int i = 0; i<32; i++) {
        int v;
        if (wave_count)
            v = 14-(int)((uint32_t)wave_samples[(size_t)i*(wave_count-1)/31]*14/65535);
        else if (settings.waveform == LCD_SQUARE)
            v = i < 16 ? 1 : 13;
        else if (settings.waveform == LCD_TRIANGLE)
            v = i < 16 ? 14-i*14/16 : (i-16)*14/16;
        else
            v = 7-(int)(6*sinf(i*6.2831853f/32));
        rect(x+i,y+v,1,2,WHITE);
    }
}

static void draw_main(void) {
    char buf[40];
    rect(0,0,240,30,settings.autotune ? BLUE : RED);
    text(6,8,settings.autotune ? "AUTOTUNE: ON" : "AUTOTUNE: OFF",2,WHITE);
    rect(200,0,40,30,BLUE);
    wave_icon(204,7);
    text(8,42,waves[settings.waveform],1,BLACK);
    text(18,76,note,5,BLACK);
    snprintf(buf,sizeof buf,"%.1f HZ",(double)frequency);
    text(18,124,buf,2,BLACK);

    if (song_count && songs[settings.song_index])
        text(8,153,songs[settings.song_index],1,BLACK);
    snprintf(buf,sizeof buf,"%+.0f CENTS",(double)cents);
    text(40,177,buf,2,BLACK);
    bar(8,202,192,16,0,BLUE);
    rect(103,202,2,16,GRAY);
    int pos = 104+(int)(cents*90/50);
    rect(pos-2,204,4,12,BLUE);

    rect(216,40,18,180,BLACK);
    rect(218,42,14,176,WHITE);
    int meter_height = (int)level*174/100;
    rect(218,217-meter_height,14,meter_height,BLUE);
    rect(0,232,240,36,BLUE);
    text(6,244,"VOL",1,WHITE);
    bar(32,240,150,20,settings.volume,BLUE);
    snprintf(buf,sizeof buf,"%u",settings.volume);
    text(188,244,buf,1,WHITE);
    rect(0,274,240,26,settings.recording ? RED : settings.playing ? BLUE : GRAY);
    text(6,280,settings.recording ? "RECORDING" : settings.playing ? "PLAYING" : status,2,BLACK);
}

#define MENU_COUNT 6

static void draw_menu(void) {
    char buf[40];
    rect(0,0,240,32,BLUE);
    text(8,9,"MENU",2,WHITE);
    size_t count = MENU_COUNT;
    size_t first = selected/5*5;

    for (size_t row = 0; row < 5 && first+row < count; row++) {
        size_t i = first+row;
        int y = 38+(int)row*46;
        uint16_t fg = i==selected ? WHITE : BLACK;
        rect(0,y,226,44,i==selected ? BLUE : WHITE);
        switch (i) {
        case 0:
            snprintf(buf,sizeof buf,"VOLUME: %u",settings.volume);
            break;
        case 1:
            snprintf(buf,sizeof buf,"AUTOTUNE: %s",settings.autotune ? "ON" : "OFF");
            break;
        case 2:
            snprintf(buf,sizeof buf,"%s RECORDING",settings.recording ? "STOP" : "START");
            break;
        case 3:
            snprintf(buf,sizeof buf,"%s SONG",settings.playing ? "STOP" : "PLAY");
            break;
        case 4:
            snprintf(buf,sizeof buf,"WAVE: %s",waves[settings.waveform]);
            break;
        default:
            snprintf(buf,sizeof buf,"SONG: %.12s",song_count && songs[settings.song_index] ? songs[settings.song_index] : "NONE");
            break;
        }
        text(5,y+8,buf,1,fg);
        if (i==0)
            bar(6,y+23,208,13,settings.volume,fg);
        rect(0,y+44,226,1,GRAY);
    }
    rect(230,38,8,230,GRAY);
    if (count) {
        int thumb = count<=5?230:230*5/count;
        int offset = count<=5?0:(230-thumb)*(int)selected/(int)(count-1);
        rect(230,38+offset,8,thumb,BLUE);
    }
    text(4,270,status,1,BLACK);
    text(4,281,"POT: SCROLL OPTIONS",1,BLACK);
    text(4,294,"SELECT: CHANGE VALUE",1,BLACK);
    text(4,307,"TAP MODE: MAIN",1,BLACK);
}

static void render(void) {
    if (!ready || !update_screen)
        return;
    spi_set_baudrate(spi0,16000000);
    spi_set_format(spi0,8,SPI_CPOL_0,SPI_CPHA_0,SPI_MSB_FIRST);
    rect(0,0,240,320,WHITE);

    if (screen==LCD_MAIN)
        draw_main();
    else
        draw_menu();
    update_screen = false;
}

static void lcd_init_pins(void) {
    spi_init(spi0,16000000);
    spi_set_format(spi0,8,SPI_CPOL_0,SPI_CPHA_0,SPI_MSB_FIRST);
    gpio_set_function(pins.sck,GPIO_FUNC_SPI);
    gpio_set_function(pins.tx,GPIO_FUNC_SPI);
    const unsigned outputs[] = {pins.cs,pins.dc,pins.reset};

    for (size_t i = 0; i < 3; i++) {
        gpio_init(outputs[i]);
        gpio_set_dir(outputs[i],GPIO_OUT);
        gpio_put(outputs[i],1);
    }

    gpio_init(LCD_MODE_PIN);
    gpio_set_dir(LCD_MODE_PIN,GPIO_IN);
    gpio_pull_up(LCD_MODE_PIN);
    adc_init();
    adc_gpio_init(LCD_SCROLL_POT_PIN);
    gpio_init(LCD_SELECT_PIN);
    gpio_set_dir(LCD_SELECT_PIN,GPIO_IN);
    gpio_pull_up(LCD_SELECT_PIN);
}

void lcd_init(const lcd_pins_t *configuration) {
    if (configuration == NULL) {
        return;
    }

    pins = *configuration;
    pins_configured = true;
    lcd_init_pins();
    gpio_put(pins.reset,0);
    sleep_ms(20);
    gpio_put(pins.reset,1);
    sleep_ms(120);
    command(0x01,NULL,0);
    sleep_ms(150);
    const uint8_t power[] = {0x23}, vcom[] = {0x3e,0x28}, format[] = {0x55}, orientation[] = {0x48};
    command(0xc0,power,1);
    command(0xc5,vcom,2);
    command(0x3a,format,1);
    command(0x36,orientation,1);
    command(0x11,NULL,0);
    sleep_ms(120);
    command(0x29,NULL,0);
    ready = true;
    update_screen = true;
    render();
}

static void emit(lcd_event_t event) {
    update_screen = true;
    if(callback)
        callback(event,&settings);
}

static void change_value(void) {
    switch(selected) {
    case 0:
        settings.volume = settings.volume >= 100 ? 0 : settings.volume+5;
        if(settings.volume > 100)
            settings.volume = 100;
        emit(LCD_VOLUME_CHANGED);
        break;
    case 1:
        settings.autotune = !settings.autotune;
        emit(LCD_AUTOTUNE_CHANGED);
        break;
    case 2:
        settings.recording = !settings.recording;
        if(settings.recording && settings.playing) {
            settings.playing = false;
            emit(LCD_PLAY_CHANGED);
        }
        emit(LCD_RECORD_CHANGED);
        break;
    case 3:
        if(!song_count && !settings.playing) {
            snprintf(status,sizeof status,"NO SONGS");
            update_screen = true;
            break;
        }
        settings.playing = !settings.playing;
        if(settings.playing && settings.recording) {
            settings.recording = false;
            emit(LCD_RECORD_CHANGED);
        }
        emit(LCD_PLAY_CHANGED);
        break;
    case 4:
        settings.waveform = (settings.waveform+1)%3;
        emit(LCD_WAVE_CHANGED);
        break;
    case 5:
        if(song_count) {
            settings.song_index = (settings.song_index+1)%song_count;
            emit(LCD_SONG_SELECTED);
        }
        break;
    }
}

typedef struct {
    bool raw, down;
    uint32_t changed;
} button_t;

static button_t mode_button, select_button;

static bool button_pressed(button_t *button, unsigned pin, uint32_t now) {
    bool down = !gpio_get(pin);
    if (down != button->raw) {
        button->raw = down;
        button->changed = now;
    }
    if (down != button->down && (uint32_t)(now-button->changed) >= 30) {
        button->down = down;
        return down;
    }
    return false;
}

static void scroll_menu(void) {
    unsigned previous_channel = adc_get_selected_input();
    adc_select_input(LCD_SCROLL_ADC_CHANNEL);
    uint32_t total = 0;
    for (unsigned i = 0; i < 8; i++) {
        total += adc_read();
    }
    adc_select_input(previous_channel);
    int value = (int)(total/8);
    size_t next = (size_t)value*MENU_COUNT/4096;
    int lower = (int)selected*4096/MENU_COUNT;
    int upper = (int)(selected+1)*4096/MENU_COUNT;

    if (!pot_synced || value < lower-40 || value > upper+40) {
        if (selected != next) {
            selected = next;
            update_screen = true;
        }
        pot_synced = true;
    }
}

void lcd_update(void) {
    if (!ready) {
        return;
    }
    uint32_t now = to_ms_since_boot(get_absolute_time());
    bool mode = button_pressed(&mode_button, LCD_MODE_PIN, now);
    bool select = button_pressed(&select_button, LCD_SELECT_PIN, now);

    if (mode) {
        lcd_set_screen(screen == LCD_MAIN ? LCD_MENU : LCD_MAIN);
    } else if (screen == LCD_MENU) {
        scroll_menu();
        if (select) {
            change_value();
        }
    }
    render();
}

void lcd_set_callback(lcd_event_callback_t cb) {
    callback = cb;
}

const lcd_settings_t *lcd_get_settings(void) {
    return &settings;
}

void lcd_set_screen(lcd_screen_t s) {
    if(s==LCD_MAIN || s==LCD_MENU) {
        screen = s;
        pot_synced = false;
        update_screen = true;
    }
}

void lcd_clear(void) {
    rect(0,0,240,320,WHITE);
    update_screen = true;
}

void lcd_display_text(uint16_t x,uint16_t y,const char *s) {
    text(x,y,s,1,BLACK);
}

void lcd_display_main_screen(void) {
    lcd_set_screen(LCD_MAIN);
    render();
}

void lcd_display_menu(void) {
    lcd_set_screen(LCD_MENU);
    render();
}

void lcd_display_note(const char *s) {
    snprintf(note,sizeof note,"%s",s?s:"--");
    update_screen = true;
}

void lcd_display_frequency(float f) {
    frequency = isfinite(f)&&f>0?f:0;
    update_screen = true;
}

void lcd_display_volume(uint8_t v) {
    settings.volume = v>100?100:v;
    update_screen = true;
}

void lcd_set_cents(float c) {
    cents = !isfinite(c)?0:c>50?50:c< -50?-50:c;
    update_screen = true;
}

void lcd_set_level(uint8_t v) {
    level = v>100?100:v;
    update_screen = true;
}

void lcd_set_autotune(bool v) {
    settings.autotune = v;
    update_screen = true;
}

void lcd_set_recording(bool v) {
    settings.recording = v;
    if(v)
        settings.playing = false;
    update_screen = true;
}

void lcd_set_playing(bool v) {
    settings.playing = v;
    if(v)
        settings.recording = false;
    update_screen = true;
}

void lcd_set_waveform(lcd_wave_t w) {
    if(w >= LCD_SINE && w <= LCD_TRIANGLE) {
        settings.waveform = w;
        update_screen = true;
    }
}

void lcd_display_waveform(const uint16_t *samples,size_t n) {
    wave_count = samples ? (n < 80 ? n : 80) : 0;
    for(size_t i = 0; i < wave_count; i++)
        wave_samples[i] = samples[i];
    update_screen = true;
}

void lcd_display_song_list(const char *const *names,size_t n,size_t index) {
    songs = names;
    song_count = names?n:0;
    settings.song_index = song_count ? (index<song_count ? index : 0) : 0;
    selected = 5;
    lcd_set_screen(LCD_MENU);
    update_screen = true;
}

void lcd_display_status(const char *s) {
    snprintf(status,sizeof status,"%s",s ? s : "READY");
    update_screen = true;
}


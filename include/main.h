
#ifndef MAIN_9375682873
#define MAIN_9375682873

#include <stdlib.h>

#define MCU_RP2350B

#define PB_MODE_PIN 21
#define PB_QUICK_PIN 26
#define LCD_nRESET_PIN 3
#define LCD_DC_PIN 4
#define LCD_CSn_PIN 5
#define LCD_SCK_PIN 6
#define LCD_TX_PIN 7
#define SDC_RX_PIN 8
#define SDC_CSn_PIN 9
#define SDC_SCK_PIN 10
#define SDC_TX_PIN 11
#define SPEAKER_PIN 12
#define USDS_TRIGL_PIN 13
#define USDS_ECHOL_PIN 14
#define USDS_TRIGR_PIN 15
#define USDS_ECHOR_PIN 16

#if defined(MCU_RP2350A) || defined(MCU_RP2354A)
#define POT_OCT_PIN 27
#define POT_RANGE_PIN 28
#elif defined(MCU_RP2350B) || defined(MCU_RP2354B)
#define POT_OCT_PIN 41
#define POT_RANGE_PIN 42
#endif

#define MIN_FREQ 261.63f // C4
#define MAX_FREQ 1046.5f // C6
#define USDS_NORM_SELECT_THRESH 0.1f
#define DEFAULT_AUTOTUNE_STATE true

typedef enum { MODE_INSTRUMENT, MODE_SETTINGS } DeviceMode;
DeviceMode g_mode = MODE_INSTRUMENT;

typedef struct {
    char *text;
    void (*action)();
} SettingsItem;

typedef struct {
    char *title;
    int list_len;
    SettingsItem **items;
} SettingsMenu;

struct {

    void (*quick_action)();

    // Instrument settings
    bool autotune;
    bool recording;
    char *accompaniment_name;

    // Settings settings
    SettingsMenu *menu;
    int hover_i;
    char **recording_names;
    size_t num_recording_names;
} g_settings;

#endif

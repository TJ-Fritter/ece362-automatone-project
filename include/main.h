
#ifndef MAIN_9375682873
#define MAIN_9375682873

#include <stdlib.h>

typedef enum { MODE_INSTRUMENT, MODE_SETTINGS } DeviceMode;
DeviceMode g_mode;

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

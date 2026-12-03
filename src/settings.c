
#include <string.h>
#include "pico/stdlib.h"
#include "settings.h"
#include "files.h"
// #include "lcd.h"


void stop_recording_action() {
    g_settings.recording = false;
    populate_main_menu();
    // redraw
}

void stop_accompaniment_action() {
    // audio_set_song(NULL);
    
}
void restart_accompaniment_action() {}
void toggle_autotune_action() {}
void select_waveform_action() {}
void start_recording_action() {}
void select_quick_action_action() {}
void recordings_menu_action() {}
void back_to_main_menu_action() {}
void select_waveform_sine_action() {}
void select_waveform_square_action() {}
void select_waveform_triangle_action() {}
void select_waveform_sawtooth_action() {}
void select_quick_action_none_action() {}
void select_quick_action_toggle_autotune_action() {}
void select_quick_action_toggle_recording_action() {}
void select_quick_action_cycle_waveform_action() {}
void select_quick_action_toggle_accompaniment_action() {}
void select_recording_action() {}
void play_recording_action() {}
void use_recording_as_accompaniment_action() {}
void delete_recording_action() {}
void back_to_recordings_menu_action() {}


void populate_main_menu() {
    size_t i = 0;

    if(g_settings.recording) main_menu.items[i++] = &stop_recording_item;
    if(g_settings.accompaniment_name) {
        main_menu.items[i++] = &stop_accompaniment_item;
        main_menu.items[i++] = &restart_accompaniment_item;
    }
    main_menu.items[i++] = &toggle_autotune_item;
    main_menu.items[i++] = &select_waveform_item;
    if(!g_settings.recording) main_menu.items[i++] = &start_recording_item;
    main_menu.items[i++] = &select_quick_action_item;
    main_menu.items[i++] = &recordings_item;

    main_menu.list_len = i;
}

void populate_recordings_menu() {
    files_entry_t recordings[128];
    size_t num_recs, i = 0;

    for(int i = 0; i < recordings_menu.list_len-1; i++) free(recordings_menu.items[i]);
    free(recordings_menu.items);

    for(int i = 0; i < g_settings.num_recording_names; i++) free(g_settings.recording_names[i]);
    free(g_settings.recording_names);

    files_list_songs(recordings, 128, &num_recs);

    g_settings.num_recording_names = num_recs;
    g_settings.recording_names = malloc(num_recs*sizeof(char*));
    for(int i = 0; i < num_recs; i++) {
        g_settings.recording_names[i] = malloc(strlen(recordings[i].name)+1);
        strcpy(g_settings.recording_names[i], recordings[i].name);
    }

    recordings_menu.items = malloc((num_recs+1)*sizeof(SettingsItem*));

    SettingsItem *item;
    while(i < num_recs) {
        item = malloc(sizeof(SettingsItem));
        item->text = g_settings.recording_names[i];
        item->action = select_recording_action;
        recordings_menu.items[i++] = item;
    }

    recordings_menu.items[i++] = &back_to_recordings_menu_item;
    recordings_menu.list_len = i;
}


void settings_init() {

    main_menu.items = malloc(7*sizeof(SettingsItem*));
    populate_main_menu();

    waveform_menu.items = malloc(5*sizeof(SettingsItem*));
    waveform_menu.items[0] = &select_waveform_sine_item;
    waveform_menu.items[1] = &select_waveform_square_item;
    waveform_menu.items[2] = &select_waveform_triangle_item;
    waveform_menu.items[3] = &select_waveform_sawtooth_item;
    waveform_menu.items[4] = &back_to_main_menu_item;
    waveform_menu.list_len = 5;

    quick_action_menu.items = malloc(6*sizeof(SettingsItem*));
    quick_action_menu.items[0] = &select_quick_action_none_item;
    quick_action_menu.items[1] = &select_quick_action_toggle_autotune_item;
    quick_action_menu.items[2] = &select_quick_action_toggle_recording_item;
    quick_action_menu.items[3] = &select_quick_action_cycle_waveform_item;
    quick_action_menu.items[4] = &select_quick_action_toggle_accompaniment_item;
    quick_action_menu.items[5] = &back_to_main_menu_item;
    quick_action_menu.list_len = 6;

    recording_menu.items = malloc(4*sizeof(SettingsItem*));
    recording_menu.items[0] = &play_recording_item;
    recording_menu.items[1] = &use_recording_as_accompaniment_item;
    recording_menu.items[2] = &delete_recording_item;
    recording_menu.items[3] = &back_to_recordings_menu_item;
    recording_menu.list_len = 4;
}



SettingsMenu main_menu = {
    .title = "Settings"
};

SettingsItem stop_recording_item = {
    .text = "Stop Recording",
    .action = stop_recording_action
};

SettingsItem stop_accompaniment_item = {
    .text = "Stop Accompaniment",
    .action = stop_accompaniment_action
};

SettingsItem restart_accompaniment_item = {
    .text = "Restart Accompaniment",
    .action = restart_accompaniment_action
};

const char *toggle_autotune_enable_text = "Enable Autotune";
const char *toggle_autotune_disable_text = "Disable Autotune";
SettingsItem toggle_autotune_item;

SettingsItem select_waveform_item = {
    .text = "Select Waveform",
    .action = select_waveform_action
};

SettingsItem start_recording_item = {
    .text = "Start Recording",
    .action = start_recording_action
};

SettingsItem select_quick_action_item = {
    .text = "Select Quick-Action",
    .action = select_quick_action_action
};

SettingsItem recordings_item = {
    .text = "Recordings",
    .action = recordings_menu_action
};

SettingsItem back_to_main_menu_item = {
    .text = "Back",
    .action = back_to_main_menu_action
};

SettingsMenu waveform_menu = {
    .title = "Select Waveform"
};

SettingsItem select_waveform_sine_item = {
    .text = "Sine",
    .action = select_waveform_sine_action
};

SettingsItem select_waveform_square_item = {
    .text = "Square",
    .action = select_waveform_square_action
};

SettingsItem select_waveform_triangle_item = {
    .text = "Triangle",
    .action = select_waveform_triangle_action
};

SettingsItem select_waveform_sawtooth_item = {
    .text = "Sawtooth",
    .action = select_waveform_sawtooth_action
};

SettingsMenu quick_action_menu = {
    .title = "Select Quick-Action"
};

SettingsItem select_quick_action_none_item = {
    .text = "None",
    .action = select_quick_action_none_action
};

SettingsItem select_quick_action_toggle_autotune_item = {
    .text = "Toggle Autotune",
    .action = select_quick_action_toggle_autotune_action
};

SettingsItem select_quick_action_toggle_recording_item = {
    .text = "Start/Stop Recording",
    .action = select_quick_action_toggle_recording_action
};

SettingsItem select_quick_action_cycle_waveform_item = {
    .text = "Cycle Waveform",
    .action = select_quick_action_cycle_waveform_action
};

SettingsItem select_quick_action_toggle_accompaniment_item = {
    .text = "Play/Pause Accompaniment",
    .action = select_quick_action_toggle_accompaniment_action
};

SettingsMenu recordings_menu = {
    .title = "Recordings"
};

SettingsMenu recording_menu;

SettingsItem play_recording_item = {
    .text = "Play",
    .action = play_recording_action
};

SettingsItem use_recording_as_accompaniment_item = {
    .text = "Use as Accompaniment",
    .action = use_recording_as_accompaniment_action
};

SettingsItem delete_recording_item = {
    .text = "Delete",
    .action = delete_recording_action
};

SettingsItem back_to_recordings_menu_item = {
    .text = "Back",
    .action = back_to_recordings_menu_action
};

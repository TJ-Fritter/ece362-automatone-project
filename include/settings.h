
#ifndef SETTINGS_9374628267
#define SETTINGS_9374628267

#include "main.h"

/*
Settings Menus:

Settings
    Stop Recording          (if recording)
    Stop Accompaniment      (if accompanied)
    Restart Accompaniment   (if accompanied)
    Enable Autotune         (if autotune disabled)
    Disable Autotune        (if autotune enabled)
    Select Waveform         (select waveform submenu)
    Start Recording         (if not recording)
    Select Quick-Action     (select quick-action submenu)
    Recordings              (recordings submenu)

Select Waveform
    Sine
    Square
    Triangle
    Sawtooth
    Back        (to settings)

Select Quick-Action
    None
    Toggle Autotune
    Start/Stop Recording
    Cycle Waveform
    Play/Pause Accompaniment
    Back                        (to settings)

Recordings
    exrec1  (example recording)
    exrec2  (example recording)
    ...     (example recordings)
    Back    (to settings)

Recording (name of recording)
    Play
    Use as Accompaniment
    Delete
    Back                    (to recordings)
*/

void settings_init();

void stop_recording_action();
void restart_accompaniment_action();
void stop_accompaniment_action();
void toggle_autotune_action();
void select_waveform_action();
void start_recording_action();
void select_quick_action_action();
void recordings_menu_action();
void back_to_main_menu_action();
void select_waveform_sine_action();
void select_waveform_square_action();
void select_waveform_triangle_action();
void select_waveform_sawtooth_action();
void select_quick_action_none_action();
void select_quick_action_toggle_autotune_action();
void select_quick_action_toggle_recording_action();
void select_quick_action_cycle_waveform_action();
void select_quick_action_toggle_accompaniment_action();
void select_recording_action();
void play_recording_action();
void use_recording_as_accompaniment_action();
void delete_recording_action();
void back_to_recordings_menu_action();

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

void populate_main_menu();
void populate_recordings_menu();

#endif

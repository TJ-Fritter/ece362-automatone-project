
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

SettingsMenu main_menu;
SettingsItem stop_recording_item;
SettingsItem stop_accompaniment_item;
SettingsItem restart_accompaniment_item;
const char *toggle_autotune_enable_text;
const char *toggle_autotune_disable_text;
SettingsItem toggle_autotune_item;
SettingsItem select_waveform_item;
SettingsItem start_recording_item;
SettingsItem select_quick_action_item;
SettingsItem recordings_item;
SettingsItem back_to_main_menu_item;
SettingsMenu waveform_menu;
SettingsItem select_waveform_sine_item;
SettingsItem select_waveform_square_item;
SettingsItem select_waveform_triangle_item;
SettingsItem select_waveform_sawtooth_item;
SettingsMenu quick_action_menu;
SettingsItem select_quick_action_none_item;
SettingsItem select_quick_action_toggle_autotune_item;
SettingsItem select_quick_action_toggle_recording_item;
SettingsItem select_quick_action_cycle_waveform_item;
SettingsItem select_quick_action_toggle_accompaniment_item;
SettingsMenu recordings_menu;
SettingsMenu recording_menu;
SettingsItem play_recording_item;
SettingsItem use_recording_as_accompaniment_item;
SettingsItem delete_recording_item;
SettingsItem back_to_recordings_menu_item;

void populate_main_menu();
void populate_recordings_menu();

#endif

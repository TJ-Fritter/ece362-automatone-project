/**
 * Pulse-width modulation audio generation library for Automatone.
 * 
 * @author TJ Fritter (PUID:037526310) @TJ-Fritter
 */

#ifndef AUDIO_0938572937
#define AUDIO_0938572937

#include <stdint.h>
#include <sys/types.h>

typedef enum {
    AUDIO_FLAT_WAVE, AUDIO_SINE, AUDIO_SQUARE, AUDIO_TRIANGLE, AUDIO_SAWTOOTH
} audio_base_wave;

// Must be free'd with audio_free_wave
typedef struct {
    size_t len;
    uint16_t *table;
} audio_wave_t;

// Must be free'd with audio_free_song
typedef struct {
    size_t len;
    uint16_t *table;
} audio_song_t;

void audio_init(uint audio_pin);

// Get basic waveform
audio_wave_t* audio_get_base_wave(audio_base_wave bwf);

// Make complex waveform from basic waveforms and frequency factors
audio_wave_t* audio_make_wave(size_t nbwfs, const audio_base_wave bwfs[nbwfs], const float facts[nbwfs]);

void audio_free_wave(audio_wave_t *wf);

// Generate string from wave to save to file
char* audio_save_wave(const audio_wave_t *wf);

// Generate wave from string loaded from file
audio_wave_t* audio_load_wave(const char *swf);

// Begin playing audio
void audio_play();

// Stop playing audio
void audio_stop();

// Set
void audio_set_tone(float freq, const audio_wave_t *wf);
void audio_set_song(const audio_song_t *song);

void audio_record_start();
audio_song_t* audio_record_stop();
audio_song_t* audio_combine_songs(const audio_song_t *song1, const audio_song_t *song2);
void audio_free_song(audio_song_t *song);
char* audio_save_song(const audio_song_t *song);
audio_song_t* audio_load_song(const char *ssong);

#endif

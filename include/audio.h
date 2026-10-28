/**
 * Pulse-width modulation audio generation library for Automatone.
 * 
 * @author TJ Fritter (PUID:037526310) @TJ-Fritter
 */

#ifndef AUDIO_0938572937
#define AUDIO_0938572937

typedef enum {
    _AUDIO_NULL_WAVE, AUDIO_FLAT_WAVE, AUDIO_SINE, AUDIO_SQUARE, AUDIO_TRIANGLE, AUDIO_SAWTOOTH
} audio_base_wave;

// Custom waves?

// Must be free'd with audio_free_song
typedef struct {
    size_t len;
    uint16_t *table;
} audio_song_t;

void audio_free_song(audio_song_t *song);

void audio_init(uint audio_pin); // Maybe hardcode pin?

void audio_play();
void audio_stop();

void audio_set_wave(audio_base_wave wf);
void audio_set_tone(float freq);
void audio_set_song(audio_song_t *song);

void audio_record_start();
audio_song_t* audio_record_stop();
// Layer songs?
char* audio_save_song(const audio_song_t *song);
audio_song_t* audio_load_song(const char *songstr);

#endif

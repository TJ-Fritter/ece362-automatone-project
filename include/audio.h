/**
 * Pulse-width modulation audio generation library for Automatone.
 * 
 * @author TJ Fritter (PUID:037526310) @TJ-Fritter
 */

#ifndef AUDIO_0938572937
#define AUDIO_0938572937

const size_t AUDIO_MAX_SONGBYTES_SIZE;

typedef enum {
    AUDIO_SINE, AUDIO_SQUARE, AUDIO_TRIANGLE, AUDIO_SAWTOOTH
} audio_base_wave;

// Custom waves?

// Must be free'd with audio_free_song
typedef struct {
    size_t len;
    struct _audio_song_table_item {
        uint32_t time;
        float tone;
        float vol;
    } *table;
} audio_song_t;
void audio_free_song(audio_song_t *song);

void audio_init();

void audio_start();
void audio_stop();

void audio_play();
void audio_pause();

void audio_set_wave(audio_base_wave wf);
void audio_set_tone(float freq);
void audio_set_volume(float volume); // volume in [0, 1]

void audio_song_start(audio_song_t *song);
void audio_song_stop();
void audio_song_play();
void audio_song_pause();
bool audio_song_is_playing();
uint32_t audio_get_song_time();

uint32_t audio_get_song_dur(const audio_song_t *song);

bool audio_record_start();
bool audio_record_append(float tone, float vol);
audio_song_t* audio_record_stop();
void audio_record_play();
void audio_record_pause();

uint8_t* audio_save_song(size_t *size, const audio_song_t *song);
audio_song_t* audio_load_song(const uint8_t *songbytes, size_t size);

#endif

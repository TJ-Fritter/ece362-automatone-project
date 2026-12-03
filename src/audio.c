
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <math.h>
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/pwm.h"
#include "hardware/timer.h"
#include "audio.h"

#define _AUDIO_RES 11 // PWM wave entry resolution in bits [1, 16]
#define _AUDIO_PWM_DIV 0x01A
#define _AUDIO_BWT_RES 2048 // Base Wave Table length [4, inf.)
#define _AUDIO_PWM_IRQ 8//PWM_IRQ_WRAP
#define _AUDIO_SPEAKER_PIN 12
#define _AUDIO_MIN_FREQ 10.f // 10 Hz (min human hearing ~12 Hz)
#define _AUDIO_MAX_FREQ 20000.f // 30 kHz (max human hearing ~ 28 kHz) (20 is best we get)
#define _AUDIO_INIT_REC_SIZE 512
#define _AUDIO_MAX_SONG_LEN 12000 // (~10 min) theoretical max of 25 min (~10 min for recording & ~10 min for playback)

// Audio Resolution
// Ideal Freq. = 110% * (2 * Max Freq.) = (Max Freq.=20kHz) 44kHz
// Top = Clock / Ideal Freq = (Ideal Freq.=44kHz) 3409.0909...
// Bit Res = log2(Top) = 11.735171357 ~= 11
// Clock Div = Clock / 2^BitRes / Ideal Freq. = 1.66459517 ~= 1.625 (0x00.A)
// Actual Freq = Clock / Clock Div / 2^BitRes = 45.072115384615 kHz

// Song Accomodation
// RAM = 32 * 16 kiB = 524288 B
// Wave Tables = 4 * BWT_RES * 2 = (BWT_RES=2048) 16384 B
// Song RAM = 80% * (RAM - Wave Tables) = 406323 B
// Song RAM / Sample Size = 33860
// Samples / Rate = 1693 s = 28 m 13 s ~= 25 m

const size_t AUDIO_MAX_SONGBYTES_SIZE = 12000 * sizeof(struct _audio_song_table_item);

static struct {
    uint pwm_slice, pwm_channel;
    pwm_config pwm_cfg;
    audio_base_wave wave;
    float wave_i, wave_step;
    float vol;
    bool playing;
    audio_song_t *song;
    size_t song_i;
    uint32_t song_time;
    bool song_playing;
    float song_wave_i, song_wave_step;
    audio_song_t *rec;
    size_t rec_i;
    uint32_t rec_time;
    bool rec_playing;
} _audio_gs;

// static uint16_t _AUDIO_WAVE_TABLE_FLT[_AUDIO_BWT_RES];
static uint16_t _AUDIO_WAVE_TABLE_SIN[_AUDIO_BWT_RES];
static uint16_t _AUDIO_WAVE_TABLE_SQR[_AUDIO_BWT_RES];
static uint16_t _AUDIO_WAVE_TABLE_TRI[_AUDIO_BWT_RES];
static uint16_t _AUDIO_WAVE_TABLE_SAW[_AUDIO_BWT_RES];
static const uint16_t *_AUDIO_WAVE_TABLES[] = {
    // _AUDIO_WAVE_TABLE_FLT,
    _AUDIO_WAVE_TABLE_SIN,
    _AUDIO_WAVE_TABLE_SQR,
    _AUDIO_WAVE_TABLE_TRI,
    _AUDIO_WAVE_TABLE_SAW
};


/* ========================= INITIALIZATION ========================= */

static void _audio_init_base_wave_tables() {

    float sif = 2 * M_PI / _AUDIO_BWT_RES;
    float sof = 0xffff * 0.5;
    float qi = 1. / _AUDIO_BWT_RES * 0xffff;
    float qi2 = 2 * qi;

    ssize_t q1 = _AUDIO_BWT_RES * 0.25;
    ssize_t q2 = _AUDIO_BWT_RES * 0.5;
    ssize_t q3 = _AUDIO_BWT_RES * 0.75;

    // Possibly large loop: optimize for speed
    ssize_t i;
    for(i = 0; i < q1; i++) {
        // _AUDIO_WAVE_TABLE_FLT[i] = 0x7fff;
        _AUDIO_WAVE_TABLE_SIN[i] = (sinf(i*sif)+1)*sof;
        _AUDIO_WAVE_TABLE_SQR[i] = 0xffff;
        _AUDIO_WAVE_TABLE_TRI[i] = (q1+i)*qi2;
        _AUDIO_WAVE_TABLE_SAW[i] = (q2+i)*qi;
    }
    for(; i < q2; i++) {
        //  _AUDIO_WAVE_TABLE_FLT[i] = 0x7fff;
        _AUDIO_WAVE_TABLE_SIN[i] = (sinf(i*sif)+1)*sof;
        _AUDIO_WAVE_TABLE_SQR[i] = 0xffff;
        _AUDIO_WAVE_TABLE_TRI[i] = (_AUDIO_BWT_RES+q1-i)*qi2;
        _AUDIO_WAVE_TABLE_SAW[i] = (q2+i)*qi;
    }
    for(; i < q3; i++) {
        //  _AUDIO_WAVE_TABLE_FLT[i] = 0x7fff;
        _AUDIO_WAVE_TABLE_SIN[i] = (sinf(i*sif)+1)*sof;
        _AUDIO_WAVE_TABLE_SQR[i] = 0;
        _AUDIO_WAVE_TABLE_TRI[i] = (_AUDIO_BWT_RES+q1-i)*qi2;
        _AUDIO_WAVE_TABLE_SAW[i] = (i-q2)*qi;
    }
    for(; i < _AUDIO_BWT_RES; i++) {
        //  _AUDIO_WAVE_TABLE_FLT[i] = 0x7fff;
        _AUDIO_WAVE_TABLE_SIN[i] = (sinf(i*sif)+1)*sof;
        _AUDIO_WAVE_TABLE_SQR[i] = 0;
        _AUDIO_WAVE_TABLE_TRI[i] = (i-q3)*qi2;
        _AUDIO_WAVE_TABLE_SAW[i] = (i-q2)*qi;
    }
}


static void _audio_set_song_tone(float freq) {
    // Continuous playback: optimize for speed & fluency
    // if(freq < _AUDIO_MIN_FREQ || freq > _AUDIO_MAX_FREQ) {
    //     printf("Error: Freq %f not within bounds (audio.c:audio_set_tone)\n",
    //            freq);
    //     return;
    // }
    // fs = 150E6 / (1u<<_AUDIO_RES)
    // Ts = (1u<<_AUDIO_RES) / 150E6
    // f = freq
    // T = 1 / freq
    // s = Ts / T = freq / fs
    _audio_gs.song_wave_step = freq / 45072.f * _AUDIO_BWT_RES;
}

static void _audio_pwm_isr() {
    // ISR: optimize for speed (Maybe accomplished?)
    // No mul or div (too slow on risc-v)
    // Mul exception for 2 volume adjustments
    pwm_clear_irq(_audio_gs.pwm_slice);

    uint16_t level = 0;

    if(_audio_gs.playing) {
        uint16_t wave_samp = 0;
        wave_samp = _AUDIO_WAVE_TABLES[_audio_gs.wave][(int) _audio_gs.wave_i];
        _audio_gs.wave_i += _audio_gs.wave_step;
        if(_audio_gs.wave_i >= _AUDIO_BWT_RES) _audio_gs.wave_i -= _AUDIO_BWT_RES;
        wave_samp *= _audio_gs.vol;
        level += _audio_gs.song_playing ? wave_samp>>1 : wave_samp;
    }

    if(_audio_gs.song_playing) {
        if(timer0_hw->timerawl - _audio_gs.song_time > _audio_gs.song->table[_audio_gs.song_i].time) {
            _audio_gs.song_i++;
            _audio_set_song_tone(_audio_gs.song->table[_audio_gs.song_i].tone);
        }
        if(_audio_gs.song_i >= _audio_gs.song->len) audio_song_stop();
        else {
            uint16_t song_samp = _AUDIO_WAVE_TABLES[_audio_gs.wave][(int) _audio_gs.song_wave_i];
            _audio_gs.song_wave_i += _audio_gs.song_wave_step;
            if(_audio_gs.song_wave_i >= _AUDIO_BWT_RES) _audio_gs.song_wave_i -= _AUDIO_BWT_RES;
            song_samp *= _audio_gs.song->table[_audio_gs.song_i].vol;
            level += _audio_gs.playing ? song_samp>>1 : song_samp;
        }
    }

    level >>= 16 - _AUDIO_RES;
    pwm_set_chan_level(_audio_gs.pwm_slice, _audio_gs.pwm_channel, level);
}


void audio_init() {
    _audio_gs.pwm_slice = pwm_gpio_to_slice_num(_AUDIO_SPEAKER_PIN);
    _audio_gs.pwm_channel = pwm_gpio_to_channel(_AUDIO_SPEAKER_PIN);
    _audio_gs.pwm_cfg = pwm_get_default_config();
    _audio_gs.wave = AUDIO_SINE;
    _audio_gs.wave_i = 0;
    _audio_gs.wave_step = 0;
    _audio_gs.vol = 0;
    _audio_gs.playing = false;
    _audio_gs.song = NULL;
    _audio_gs.song_i = 0;
    _audio_gs.song_time = 0;
    _audio_gs.song_playing = false;
    _audio_gs.song_wave_i = 0;
    _audio_gs.song_wave_step = 0;
    _audio_gs.rec = NULL;
    _audio_gs.rec_i = 0;
    _audio_gs.rec_time = 0;
    _audio_gs.rec_playing = false;

    _audio_init_base_wave_tables();

    gpio_set_function(_AUDIO_SPEAKER_PIN, GPIO_FUNC_PWM);

    // pwm_config_set_clkdiv(&_audio_gs.pwm_cfg, 1);
    _audio_gs.pwm_cfg.div = _AUDIO_PWM_DIV;
    pwm_config_set_wrap(&_audio_gs.pwm_cfg, 0xffff>>(16-_AUDIO_RES));

    irq_set_exclusive_handler(_AUDIO_PWM_IRQ, _audio_pwm_isr);
    irq_set_enabled(_AUDIO_PWM_IRQ, true);
    
    pwm_irqn_set_slice_enabled(0, _audio_gs.pwm_slice, true);

    pwm_init(_audio_gs.pwm_slice, &_audio_gs.pwm_cfg, false);
}


/* ========================= AUDIO CONTROLS ========================= */

void audio_start() {
    pwm_set_enabled(_audio_gs.pwm_slice, true);
    _audio_gs.playing = false;
}

void audio_stop() {
    pwm_set_enabled(_audio_gs.pwm_slice, false);
    _audio_gs.playing = false;
}

void audio_play() {
    // if(!_audio_gs.wave) {
    //     printf("Error: Audio not started (audio.c:audio_play)\n");
    //     return;
    // }
    _audio_gs.playing = true;
}

void audio_pause() { _audio_gs.playing = false; }


void audio_set_wave(audio_base_wave wf) {
    _audio_gs.wave = wf;
    // _audio_gs.wave_i = 0;
}


void audio_set_tone(float freq) {
    // Continuous playback: optimize for speed & fluency
    if(freq < _AUDIO_MIN_FREQ || freq > _AUDIO_MAX_FREQ) {
        printf("Error: Freq %f not within bounds (audio.c:audio_set_tone)\n",
               freq);
        return;
    }
    // fs = 150E6 / (1u<<_AUDIO_RES)
    // Ts = (1u<<_AUDIO_RES) / 150E6
    // f = freq
    // T = 1 / freq
    // s = Ts / T = freq / fs
    _audio_gs.wave_step = freq / 45072.f * _AUDIO_BWT_RES;
}


void audio_set_volume(float vol) {
    // Continuous playback: optimize for speed & fluency
    if(vol < 0 || vol > 1) {
        printf("Error: Volume %f not in [0,1] (audio.c:audio_set_volume)\n",
               vol);
        return;
    }
    _audio_gs.vol = vol;
}


/* ========================= SONGS ========================= */

void audio_song_start(audio_song_t *song) {
    _audio_gs.song = song;
    _audio_gs.song_i = 0;
    _audio_gs.song_time = 0;
    _audio_gs.song_playing = false;
    _audio_set_song_tone(_audio_gs.song->table[_audio_gs.song_i].tone);
}

void audio_song_stop() {
    _audio_gs.song = NULL;
    _audio_gs.song_playing = false;
}

void audio_song_play() {
    if(!_audio_gs.song) {
        printf("Error: Song not started (audio.c:audio_song_play)\n");
        return;
    }
    if(_audio_gs.song_playing) return;
    _audio_gs.song_playing = true;
    _audio_gs.song_time = timer0_hw->timerawl - _audio_gs.song_time;
}

void audio_song_pause() {
    if(!_audio_gs.song_playing) return;
    _audio_gs.song_playing = false;
    _audio_gs.song_time = timer0_hw->timerawl - _audio_gs.song_time;
}

uint32_t audio_get_song_time() {
    if(_audio_gs.song_playing)
        return timer0_hw->timerawl - _audio_gs.song_time;
    else return _audio_gs.song_time;
}


uint32_t audio_get_song_dur(const audio_song_t *song) {
    return song->table[song->len-1].time;
}

bool audio_song_is_playing() {
    return _audio_gs.song_playing;
}


bool audio_record_start() {

    if(_audio_gs.rec) {
        printf("Error: Recording already active (discarding) (audio.c:audio_record_start)\n");
        audio_free_song(_audio_gs.rec);
    }

    _audio_gs.rec_i = 0;
    _audio_gs.rec_time = 0;
    _audio_gs.rec_playing = false;

    _audio_gs.rec = malloc(sizeof(audio_song_t));
    if(!_audio_gs.rec) {
        printf("Error: Out of memory for song (audio.c:audio_record_start)\n");
        return false;
    }

    _audio_gs.rec->len = _AUDIO_INIT_REC_SIZE;
    _audio_gs.rec->table = malloc(
        _audio_gs.rec->len*sizeof(struct _audio_song_table_item)
    );
    if(!_audio_gs.rec->table) {
        printf("Error: Low on memory (reduced efficiency) (audio.c:audio_record_start)\n");
        _audio_gs.rec->len = 1;
        _audio_gs.rec->table = malloc(
            _audio_gs.rec->len*sizeof(struct _audio_song_table_item)
        );
    }
    if(!_audio_gs.rec->table) {
        printf("Error: Out of memory for initial song table (audio.c:audio_record_start)\n");
        free(_audio_gs.rec);
        _audio_gs.rec = NULL;
        return false;
    }

    return true;
}

audio_song_t *audio_record_stop() {
    if(!_audio_gs.rec) {
        printf("Error: No recording active (audio.c:audio_record_stop)\n");
        return NULL;
    }

    audio_song_t *song = _audio_gs.rec;

    _audio_gs.rec = NULL;
    _audio_gs.rec_playing = false;

    if(_audio_gs.rec_i == 0) {
        _audio_gs.rec_i = 1;
        _audio_gs.rec->table[0] = (struct _audio_song_table_item) {
            .time = 0,
            .tone = 0,
            .vol = 0
        };
    }
    struct _audio_song_table_item *smaller_table = realloc(
        song->table,
        _audio_gs.rec_i * sizeof(struct _audio_song_table_item)
    );
    if(smaller_table) {
        song->table = smaller_table;
        song->len = _audio_gs.rec_i;
    }
    else {
        printf("Error: Realloc shrink failed (audio.c:audio_record_stop)\n");
        for(size_t i = _audio_gs.rec_i; i < song->len; i++)
            song->table[i] = (struct _audio_song_table_item) {
                .time = 0,
                .tone = 440,
                .vol = 0
            };
    }

    return song;
}

void audio_record_play() {
    if(!_audio_gs.rec) {
        printf("Error: Recording not started (audio.c:audio_record_play)\n");
        return;
    }
    if(_audio_gs.rec_playing) return;
    _audio_gs.rec_time = timer0_hw->timerawl - _audio_gs.rec_time;
    _audio_gs.rec_playing = true;
}

void audio_record_pause() {
    if(!_audio_gs.rec_playing) return;
    _audio_gs.rec_playing = false;
    _audio_gs.rec_time = timer0_hw->timerawl - _audio_gs.rec_time;
}

bool audio_record_append(float tone, float vol) {
    if(!_audio_gs.rec) {
        printf("Error: No recording active (audio.c:audio_record_append)\n");
        return false;
    }
    if(!_audio_gs.rec_playing) {
        printf("Error: Recording paused (audio.c:audio_record_append)\n");
        return false;
    }

    if(timer0_hw->timerawl - _audio_gs.rec_time < 50000) return true;

    if(_audio_gs.rec_i >= _audio_gs.rec->len) {
        struct _audio_song_table_item *table;
        if(_audio_gs.rec->len * 2 >= _AUDIO_MAX_SONG_LEN)
            table = realloc(
                _audio_gs.rec->table,
                _AUDIO_MAX_SONG_LEN * sizeof(struct _audio_song_table_item)
            );
        else table = realloc(
                _audio_gs.rec->table,
                2*_audio_gs.rec->len * sizeof(struct _audio_song_table_item)
            );
        if(!table && _audio_gs.rec->len + _AUDIO_INIT_REC_SIZE <= _AUDIO_MAX_SONG_LEN) {
            printf("Error: Low on memory (reduced efficiency) (audio.c:audio_record_append)\n");
            table = realloc(
                _audio_gs.rec->table,
                (_audio_gs.rec->len+_AUDIO_INIT_REC_SIZE)*sizeof(struct _audio_song_table_item)
            );
        }
        if(!table) {
            printf("Error: Very low on memory (further reduced efficiency) (audio.c:audio_record_append)\n");
            table = realloc(
                _audio_gs.rec->table,
                (_audio_gs.rec->len + 1) * sizeof(struct _audio_song_table_item)
            );
        }
        if(!table) {
            printf("Error: Out of memory (audio.c:audio_record_append)\n");
            return false;
        }
    }

    // printf("%u\t%f\t%f\n", timer0_hw->timerawl-_audio_gs.rec_time, tone, vol);

    _audio_gs.rec->table[_audio_gs.rec_i++] = (struct _audio_song_table_item) {
        .time = timer0_hw->timerawl - _audio_gs.rec_time,
        .tone = tone,
        .vol = vol
    };

    return true;
}


uint8_t* audio_save_song(size_t *size, const audio_song_t *song) {

    *size = song->len*12;

    uint8_t *songbytes = malloc(*size);
    if(!songbytes) {
        printf("Error: Out of memory (audio.c:audio_save_song)\n");
        return NULL;
    }

    // printf("SAVE\n");
    // float testtone, testvol;
    for(size_t i = 0; i < song->len; i++) {
        *((uint32_t*) (songbytes+i*12)) = song->table[i].time;
        memcpy(songbytes+i*12+4, &song->table[i].tone, 4);
        memcpy(songbytes+i*12+8, &song->table[i].vol, 4);
        // memcpy(&testtone, songbytes+i*12+4, 4);
        // memcpy(&testvol, songbytes+i*12+8, 4);
        // printf("%u\t%f\t%f\n", *((uint32_t*) (songbytes+i*12)), testtone, testvol);
    }



    return (uint8_t*) songbytes;
}


audio_song_t* audio_load_song(const uint8_t *songbytes, size_t size) {

    audio_song_t *song = malloc(sizeof(audio_song_t));
    if(!song) {
        printf("Error: Out of memory for song (audio.c:audio_load_song)\n");
        return NULL;
    }
    song->len = size / sizeof(struct _audio_song_table_item);
    song->table = malloc(size);
    if(!song->table) {
        printf("Error: Out of memory for song table (audio.c:audio_load_song)\n");
        free(song);
        return NULL;
    }
    for(size_t i = 0; i < song->len; i++) {
        song->table[i].time = *((uint32_t*) (songbytes+i*12));
        memcpy(&song->table[i].tone, songbytes+i*12+4, 4);
        memcpy(&song->table[i].vol, songbytes+i*12+8, 4);
    }

    return song;
}


void audio_free_song(audio_song_t *song) {
    free(song->table);
    free(song);
}

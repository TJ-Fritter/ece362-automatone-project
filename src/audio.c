
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <math.h>
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/pwm.h"
#include "audio.h"

#define _AUDIO_RES 10 // PWM wave entry resolution in bits [1, 16]
#define _AUDIO_BWT_RES 2048 // Base Wave Table length [4, inf.)
#define _AUDIO_PWM_IRQ 8//PWM_IRQ_WRAP

static struct {
    uint out_pin;
    uint pwm_slice, pwm_channel;
    pwm_config pwm_cfg;
    audio_base_wave wave;
    float wave_i, wave_step;
    audio_song_t *song;
    size_t song_i;
    audio_song_t *rec;
    size_t rec_i;
} _audio_gs;

static uint16_t _AUDIO_WAVE_TABLE_FLT[_AUDIO_BWT_RES];
static uint16_t _AUDIO_WAVE_TABLE_SIN[_AUDIO_BWT_RES];
static uint16_t _AUDIO_WAVE_TABLE_SQR[_AUDIO_BWT_RES];
static uint16_t _AUDIO_WAVE_TABLE_TRI[_AUDIO_BWT_RES];
static uint16_t _AUDIO_WAVE_TABLE_SAW[_AUDIO_BWT_RES];
static const uint16_t *_AUDIO_WAVE_TABLES[] = {
    _AUDIO_WAVE_TABLE_FLT,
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
        _AUDIO_WAVE_TABLE_FLT[i] = 0x7fff;
        _AUDIO_WAVE_TABLE_SIN[i] = (sinf(i*sif)+1)*sof;
        _AUDIO_WAVE_TABLE_SQR[i] = 0xffff;
        _AUDIO_WAVE_TABLE_TRI[i] = (q1+i)*qi2;
        _AUDIO_WAVE_TABLE_SAW[i] = (q2+i)*qi;
    }
    for(; i < q2; i++) {
         _AUDIO_WAVE_TABLE_FLT[i] = 0x7fff;
        _AUDIO_WAVE_TABLE_SIN[i] = (sinf(i*sif)+1)*sof;
        _AUDIO_WAVE_TABLE_SQR[i] = 0xffff;
        _AUDIO_WAVE_TABLE_TRI[i] = (_AUDIO_BWT_RES+q1-i)*qi2;
        _AUDIO_WAVE_TABLE_SAW[i] = (q2+i)*qi;
    }
    for(; i < q3; i++) {
         _AUDIO_WAVE_TABLE_FLT[i] = 0x7fff;
        _AUDIO_WAVE_TABLE_SIN[i] = (sinf(i*sif)+1)*sof;
        _AUDIO_WAVE_TABLE_SQR[i] = 0;
        _AUDIO_WAVE_TABLE_TRI[i] = (_AUDIO_BWT_RES+q1-i)*qi2;
        _AUDIO_WAVE_TABLE_SAW[i] = (i-q2)*qi;
    }
    for(; i < _AUDIO_BWT_RES; i++) {
         _AUDIO_WAVE_TABLE_FLT[i] = 0x7fff;
        _AUDIO_WAVE_TABLE_SIN[i] = (sinf(i*sif)+1)*sof;
        _AUDIO_WAVE_TABLE_SQR[i] = 0;
        _AUDIO_WAVE_TABLE_TRI[i] = (i-q3)*qi2;
        _AUDIO_WAVE_TABLE_SAW[i] = (i-q2)*qi;
    }
}


static void _audio_pwm_isr() {
    // ISR: optimize for speed (Maybe accomplished?)
    pwm_clear_irq(_audio_gs.pwm_slice);

    uint16_t level = 0;

    if(_audio_gs.wave) {
        uint16_t wave_samp = 0;
        wave_samp = _AUDIO_WAVE_TABLES[_audio_gs.wave-1][(int) _audio_gs.wave_i];
        _audio_gs.wave_i += _audio_gs.wave_step;
        if(_audio_gs.wave_i >= _AUDIO_BWT_RES) _audio_gs.wave_i -= _AUDIO_BWT_RES;
        level += _audio_gs.song ? wave_samp>>1 : wave_samp;
    }

    if(_audio_gs.song) {
        if(_audio_gs.song_i >= _audio_gs.song->len) audio_set_song(NULL);
        else {
            uint16_t song_samp = _audio_gs.song->table[_audio_gs.song_i++];
            level += _audio_gs.wave ? song_samp>>1 : song_samp;
        }
    }

    if(_audio_gs.rec) {
        if(_audio_gs.rec_i >= _audio_gs.rec->len) {
            uint16_t *new_table = realloc(
                _audio_gs.rec->table,
                2*_audio_gs.rec->len*sizeof(uint16_t)
            );
            if(!new_table) {
                printf("Error: Out of memory (audio.c:_audio_pwm_isr)\n");
                audio_record_stop();
            }
            else {
                _audio_gs.rec->len *= 2;
                _audio_gs.rec->table = new_table;
            }
        }
        if(_audio_gs.rec_i < _audio_gs.rec->len) {
            _audio_gs.rec->table[_audio_gs.rec_i++] = level;
        }
    }

    level >>= 16 - _AUDIO_RES;
    pwm_set_chan_level(_audio_gs.pwm_slice, _audio_gs.pwm_channel, level);
}


void audio_init(uint out_pin) {
    _audio_gs.out_pin = out_pin;
    _audio_gs.pwm_slice = pwm_gpio_to_slice_num(out_pin);
    _audio_gs.pwm_channel = pwm_gpio_to_channel(out_pin);
    _audio_gs.pwm_cfg = pwm_get_default_config();
    _audio_gs.wave = _AUDIO_NULL_WAVE;
    _audio_gs.wave_i = 0;
    _audio_gs.wave_step = 0;
    _audio_gs.song = NULL;
    _audio_gs.song_i = 0;
    _audio_gs.rec = NULL;
    _audio_gs.rec_i = 0;

    _audio_init_base_wave_tables();

    gpio_set_function(out_pin, GPIO_FUNC_PWM);

    pwm_config_set_clkdiv(&_audio_gs.pwm_cfg, 1);
    pwm_config_set_wrap(&_audio_gs.pwm_cfg, 0xffff>>(16-_AUDIO_RES));

    irq_set_exclusive_handler(_AUDIO_PWM_IRQ, _audio_pwm_isr);
    irq_set_enabled(_AUDIO_PWM_IRQ, true);
    
    pwm_irqn_set_slice_enabled(0, _audio_gs.pwm_slice, true);

    pwm_init(_audio_gs.pwm_slice, &_audio_gs.pwm_cfg, false);
}


/* ========================= AUDIO CONTROLS ========================= */

void audio_play() { pwm_init(_audio_gs.pwm_slice, &_audio_gs.pwm_cfg, true); }

void audio_stop() { pwm_init(_audio_gs.pwm_slice, &_audio_gs.pwm_cfg, false); }


void audio_set_wave(audio_base_wave wf) {
    _audio_gs.wave = wf;
    _audio_gs.wave_i = 0;
}


void audio_set_tone(float freq) {
    // Continuous playback: optimize for speed & fluency

    // fs = 150E6 / (1u<<_AUDIO_RES)
    // Ts = (1u<<_AUDIO_RES) / 150E6
    // f = freq
    // T = 1 / freq
    // s = Ts / T = freq / fs

    _audio_gs.wave_step = (freq * (1u<<_AUDIO_RES) / 150E6) * _AUDIO_BWT_RES;
}


void audio_set_song(audio_song_t *song) {
    _audio_gs.song = song;
    _audio_gs.song_i = 0;
}


/* ========================= SONGS ========================= */

// void audio_record_start() {

//     if(_audio_gs.rec) audio_free_song(_audio_gs.rec);

//     _audio_gs.rec_i = 0;

//     _audio_gs.rec = malloc(sizeof(audio_song_t));
//     if(!_audio_gs.rec) {
//         printf("Error: Out of memory (audio.c:audio_record_start)\n");
//         return;
//     }

//     _audio_gs.rec->len = 1024;
//     _audio_gs.rec->table = malloc(_audio_gs.rec->len*sizeof(uint16_t));
//     if(!_audio_gs.rec->table) {
//         printf("Error: Out of memory (audio.c:audio_record_start)\n");
//         free(_audio_gs.rec);
//         _audio_gs.rec = NULL;
//         return;
//     }
// }


// audio_song_t *audio_record_stop() {

//     audio_song_t *song = _audio_gs.rec;

//     _audio_gs.rec = NULL;

//     uint16_t *smaller_table = realloc(
//         song->table,
//         _audio_gs.rec_i*sizeof(uint16_t)
//     );
//     if(smaller_table) {
//         song->table = smaller_table;
//         song->len = _audio_gs.rec_i;
//     }
//     else {
//         printf("Error: Realloc shrink failed\n");
//         for(size_t i = _audio_gs.rec_i; i < song->len; i++)
//             song->table[i] = 0x7fff;
//     }

//     return song;
// }


bool audio_song_append(float tone, float vol) {
    static audio_song_t *prev_song = NULL;
    static size_t i = 0;

    if(!song) return false;

    if(song != prev_song) i = 0;

    struct _audio_song_table_item *new_table;
    if(i >= song->len) {
        new_table = realloc(song->table, 2*song->len*sizeof(struct _audio_song_table_item));
        if(!new_table) return false;
        song->table = new_table;
        song->len *= 2;
    }

    prev_song = *song;

    return false;
}


char* audio_save_song(const audio_song_t *song) { //FIXME

    size_t songstr_len = song->len*sizeof(uint16_t) + 1;

    char *songstr = malloc(songstr_len);
    if(!songstr) {
        printf("Error: Out of memory (audio.c:audio_save_song)\n");
        return NULL;
    }

    for(size_t i = 0; i < songstr_len - 1; i++)
        songstr[i] = ((char*) song->table)[i];

    songstr[songstr_len - 1] = '\0';

    return songstr;
}


audio_song_t* audio_load_song(const char *songstr) { //FIXME

    audio_song_t *song = malloc(sizeof(audio_song_t));
    if(!song) {
        printf("Error: Out of memory (audio.c:audio_load_song)\n");
        return NULL;
    }

    song->len = strlen(songstr);

    song->table = malloc(song->len*sizeof(uint16_t));
    if(!song->table) {
        printf("Error: Out of memory (audio.c:audio_load_song)\n");
        free(song);
        return NULL;
    }
    for(size_t i = 0; i < song->len; i++)
        song->table[i] = ((uint16_t*) songstr)[i];

    return song;
}


void audio_free_song(audio_song_t *song) {
    free(song->table);
    free(song);
}

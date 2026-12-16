#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>
#include "raylib.h"

#define AUDIO_VOICES 4

typedef struct audio {
    bool  ready;
    bool  music_on;
    Music music;
    Sound shoot[AUDIO_VOICES];
    Sound explosion[AUDIO_VOICES];
    Sound explosion_big;
    int   next_shoot;
    int   next_explosion;
} audio_t;

bool audio_init(audio_t* audio);
void audio_update(audio_t* audio);
void audio_play_events(audio_t* audio, unsigned int world_events);
void audio_play_ui(audio_t* audio);
void audio_toggle_music(audio_t* audio);
void audio_shutdown(audio_t* audio);

#endif

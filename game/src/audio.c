#include "audio.h"

#include <string.h>
#include "world.h"

#define MUSIC_PATH          "assets/audio/background.mp3"
#define SHOOT_PATH          "assets/audio/shoot.mp3"
#define EXPLOSION_PATH      "assets/audio/snd_explosion1.wav"
#define EXPLOSION_BIG_PATH  "assets/audio/snd_explosion2.wav"

static void load_voices(Sound* voices, const char* path, float volume) {
    voices[0] = LoadSound(path);
    if (!IsSoundValid(voices[0])) {
        TraceLog(LOG_WARNING, "AUDIO: impossibile caricare %s", path);
        return;
    }
    for (int i = 1; i < AUDIO_VOICES; i++) {
        voices[i] = LoadSoundAlias(voices[0]);
    }
    for (int i = 0; i < AUDIO_VOICES; i++) {
        SetSoundVolume(voices[i], volume);
    }
}

static void unload_voices(Sound* voices) {
    if (!IsSoundValid(voices[0])) return;
    for (int i = 1; i < AUDIO_VOICES; i++) {
        UnloadSoundAlias(voices[i]);   // gli alias vanno liberati prima del suono originale
    }
    UnloadSound(voices[0]);
}

static void play_voice(Sound* voices, int* next, float pitch) {
    Sound voice = voices[*next];
    *next = (*next + 1) % AUDIO_VOICES;
    if (!IsSoundValid(voice)) return;

    SetSoundPitch(voice, pitch);
    PlaySound(voice);
}

static void play_big(audio_t* audio, float pitch) {
    if (!IsSoundValid(audio->explosion_big)) return;
    SetSoundPitch(audio->explosion_big, pitch);
    PlaySound(audio->explosion_big);
}

bool audio_init(audio_t* audio) {
    memset(audio, 0, sizeof(*audio));

    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        TraceLog(LOG_WARNING, "AUDIO: nessun dispositivo audio, si gioca senza suoni");
        return false;
    }
    audio->ready = true;

    audio->music = LoadMusicStream(MUSIC_PATH);
    if (IsMusicValid(audio->music)) {
        audio->music.looping = true;
        SetMusicVolume(audio->music, 0.45f);
        PlayMusicStream(audio->music);
        audio->music_on = true;
    }

    load_voices(audio->shoot, SHOOT_PATH, 0.22f);
    load_voices(audio->explosion, EXPLOSION_PATH, 0.7f);
    audio->explosion_big = LoadSound(EXPLOSION_BIG_PATH);
    if (IsSoundValid(audio->explosion_big)) SetSoundVolume(audio->explosion_big, 0.9f);
    return true;
}

void audio_update(audio_t* audio) {
    if (audio->ready && audio->music_on) UpdateMusicStream(audio->music);
}

void audio_play_events(audio_t* audio, unsigned int events) {
    if (!audio->ready) return;

    if (events & EVENT_PLAYER_SHOT)    play_voice(audio->shoot, &audio->next_shoot, 1.0f);
    if (events & EVENT_ENEMY_EXPLODED) play_voice(audio->explosion, &audio->next_explosion, 1.0f);
    if (events & EVENT_POWERUP_TAKEN)  play_voice(audio->shoot, &audio->next_shoot, 1.9f);

    if (events & (EVENT_PLAYER_EXPLODED | EVENT_BOSS_EXPLODED)) {
        play_big(audio, 1.0f);
    } else if (events & EVENT_PLAYER_HIT) {
        play_voice(audio->explosion, &audio->next_explosion, 1.7f);
    }

    if (events & EVENT_BOSS_INCOMING) play_big(audio, 0.5f);
}

void audio_play_ui(audio_t* audio) {
    if (audio->ready) play_voice(audio->shoot, &audio->next_shoot, 1.5f);
}

void audio_toggle_music(audio_t* audio) {
    if (!audio->ready || !IsMusicValid(audio->music)) return;

    audio->music_on = !audio->music_on;
    if (audio->music_on) ResumeMusicStream(audio->music);
    else                 PauseMusicStream(audio->music);
}

void audio_shutdown(audio_t* audio) {
    if (!audio->ready) return;

    unload_voices(audio->shoot);
    unload_voices(audio->explosion);
    if (IsSoundValid(audio->explosion_big)) UnloadSound(audio->explosion_big);
    if (IsMusicValid(audio->music)) UnloadMusicStream(audio->music);
    CloseAudioDevice();
    audio->ready = false;
}

#ifndef CONFIG_H
#define CONFIG_H

#define SCREEN_WIDTH        640
#define SCREEN_HEIGHT       480
#define PANEL_HEIGHT         76                              // altezza di ui/bottom.png
#define PLAY_WIDTH          SCREEN_WIDTH
#define PLAY_HEIGHT         (SCREEN_HEIGHT - PANEL_HEIGHT)   // 404: sotto c'e' il pannello
#define TARGET_FPS           60
#define MAX_FRAME_TIME     (1.0f / 20.0f)   // se un frame dura troppo (es. trascini la finestra) non "teletrasportiamo" tutto

#define SCROLL_SPEED        60.0f   // pixel al secondo: acqua, isole e power-up scendono a questa velocita'
#define WATER_TILE_SIZE      32
#define MAX_ISLANDS           4

#define PLAYER_SPEED            260.0f
#define PLAYER_START_LIVES         3
#define PLAYER_MAX_LIVES           5
#define PLAYER_MAX_ENERGY        100
#define PLAYER_FIRE_COOLDOWN    0.15f   // secondi tra uno sparo e l'altro
#define PLAYER_MAX_WEAPON_LEVEL    3
#define PLAYER_EXPLODE_TIME     1.2f    // secondi di esplosione prima di rientrare
#define PLAYER_RESPAWN_TIME     3.0f    // da consegna: comandi disabilitati per 3 secondi + lampeggio
#define PLAYER_FLY_IN_TIME      1.0f    // durante il respawn l'aereo rientra da solo dal basso
#define PLAYER_BLINK_RATE      10.0f    // lampeggi al secondo

#define PLAYER_BULLET_SPEED    520.0f
#define ENEMY_BULLET_SPEED     200.0f
#define BOSS_BULLET_SPEED      165.0f
#define DAMAGE_ENEMY_BULLET       20    // 5 colpi = una vita
#define DAMAGE_ENEMY_CRASH        40    // scontro con un aereo nemico
#define DAMAGE_BOSS_CRASH        100    // scontro con il boss: vita persa
#define SCORE_BULLET_CANCEL       10    // proiettile nemico distrutto da un tuo proiettile

#define MAX_ENEMIES              40
#define MAX_PLAYER_BULLETS       64
#define MAX_ENEMY_BULLETS       160
#define MAX_EXPLOSIONS           48
#define MAX_POWERUPS              8

#define BOSS_FIRST_TIME        60.0f    // secondi di ondate prima del primo boss
#define BOSS_INTERVAL          75.0f    // secondi di ondate tra un boss e il successivo
#define BOSS_BASE_HP              70
#define BOSS_HP_PER_LEVEL         35
#define BOSS_SCORE              5000
#define BOSS_SCALE              1.6f    // lo sprite del boss viene disegnato ingrandito

#define GET_READY_TIME          2.0f    // scritta "GET READY!" a inizio partita
#define HIGHSCORE_MAX_ENTRIES      5
#define HIGHSCORE_FILE        "highscores.txt"

#endif // CONFIG_H

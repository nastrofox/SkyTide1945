#ifndef RENDER_H
#define RENDER_H

#include "assets.h"
#include "level.h"
#include "world.h"

/// @brief Acqua che scorre + isole, alte `height` pixel (PLAY_HEIGHT in gioco, SCREEN_HEIGHT nel menu)
void render_background(const level_t* level, const assets_t* assets, int height);

/// @brief Tutto il campo di gioco (con il tremolio della telecamera)
void render_world(const world_t* world, const assets_t* assets);

/// @brief Pannello in basso: vite, energia, punteggio + barra del boss
void render_hud(const world_t* world, const assets_t* assets, int best_score, bool music_on);

void draw_text_shadow(const char* text, int x, int y, int size, Color color);
void draw_text_centered(const char* text, int y, int size, Color color);

#endif

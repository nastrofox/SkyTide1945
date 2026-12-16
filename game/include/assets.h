#ifndef ASSETS_H
#define ASSETS_H

#include <stdbool.h>
#include "aiv_dictionary.h"
#include "raylib.h"

typedef struct sprite {
    Texture2D texture;
    Rectangle source;
    int       frame_count;
} sprite_t;

typedef struct assets {
    Texture2D        atlas;
    aiv_dictionary_t sprites;
    Image            icon;
} assets_t;

/// @brief Carica e impacchetta tutte le immagini. false se manca qualche file
bool            assets_load(assets_t* assets);

/// @brief Cerca uno sprite per nome (NULL se non esiste)
const sprite_t* assets_sprite(const assets_t* assets, const char* name);

/// @brief Libera texture, sprite e dizionario
void            assets_unload(assets_t* assets);

/// @brief Rettangolo del frame `frame` dentro l'atlas
Rectangle       sprite_frame(const sprite_t* sprite, int frame);

/// @brief Disegna un frame centrato in `center`, con scala, rotazione (gradi) e colore
void            sprite_draw(const sprite_t* sprite, int frame, Vector2 center, float scale, float rotation, Color tint);

#endif

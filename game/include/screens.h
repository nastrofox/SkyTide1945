#ifndef SCREENS_H
#define SCREENS_H

#include "assets.h"
#include "highscore.h"
#include "level.h"
#include "world.h"

#define MENU_ITEM_COUNT  2
#define PAUSE_ITEM_COUNT 2

void screen_draw_splash(const assets_t* assets, float time);
void screen_draw_menu(const assets_t* assets, const level_t* background, int selected,
                      const highscore_table_t* highscores, float time);
void screen_draw_get_ready(const assets_t* assets, float time);
void screen_draw_boss_warning(const world_t* world);
void screen_draw_pause(int selected);
void screen_draw_game_over(const assets_t* assets, int score, int rank, float time);

#endif

#include "screens.h"

#include <math.h>
#include "config.h"
#include "render.h"

static const char* MENU_ITEMS[MENU_ITEM_COUNT] = { "PLAY", "QUIT" };
static const char* PAUSE_ITEMS[PAUSE_ITEM_COUNT] = { "RESUME", "MAIN MENU" };

static bool blink(float time, float rate) {
    return fmodf(time * rate, 1.0f) < 0.5f;
}

static void draw_menu_items(const char** items, int count, int selected, int first_y, float time) {
    for (int i = 0; i < count; i++) {
        int y = first_y + i * 40;
        if (i == selected) {
            int size = 30;
            int width = MeasureText(items[i], size);
            int x = (SCREEN_WIDTH - width) / 2;
            int arrow_offset = (int)(sinf(time * 8.0f) * 4.0f);
            draw_text_shadow(">", x - 32 + arrow_offset, y, size, GOLD);
            draw_text_shadow(items[i], x, y, size, GOLD);
        } else {
            draw_text_centered(items[i], y + 5, 20, RAYWHITE);
        }
    }
}

static void draw_big_label(const assets_t* assets, const char* sprite_name, float center_y, float scale) {
    Vector2 center = { SCREEN_WIDTH * 0.5f, center_y };
    sprite_draw(assets_sprite(assets, sprite_name), 0, center, scale, 0.0f, WHITE);
}

void screen_draw_splash(const assets_t* assets, float time) {
    const sprite_t* title = assets_sprite(assets, "title");
    float alpha = time < 0.8f ? time / 0.8f : 1.0f;

    if (title) DrawTextureRec(title->texture, title->source, (Vector2){ 0.0f, 0.0f }, Fade(WHITE, alpha));

    if (time > 1.0f && blink(time, 1.2f)) {
        draw_text_centered("PRESS ENTER", 420, 20, RAYWHITE);
    }
    DrawText("AIV - Programmazione 3", 8, SCREEN_HEIGHT - 16, 10, Fade(RAYWHITE, 0.7f));
}

void screen_draw_menu(const assets_t* assets, const level_t* background, int selected,
                      const highscore_table_t* highscores, float time) {
    render_background(background, assets, SCREEN_HEIGHT);
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.25f));

    float logo_y = 100.0f + sinf(time * 1.5f) * 4.0f;
    draw_big_label(assets, "logo", logo_y, 1.0f);

    draw_menu_items(MENU_ITEMS, MENU_ITEM_COUNT, selected, 200, time);

    DrawRectangle(200, 290, 240, 112, Fade(BLACK, 0.5f));
    DrawRectangleLines(200, 290, 240, 112, Fade(GOLD, 0.6f));
    draw_text_centered("HIGH SCORES", 298, 10, GOLD);
    size_t count = highscore_count(highscores);
    if (count == 0) {
        draw_text_centered("--- nessun record ---", 340, 10, LIGHTGRAY);
    }
    for (size_t i = 0; i < count; i++) {
        draw_text_centered(TextFormat("%d.  %07d", (int)i + 1, highscore_get(highscores, i)), 316 + (int)i * 16, 10, RAYWHITE);
    }

    draw_text_centered("FRECCE/WASD: muovi   SPAZIO: spara   P/ESC: pausa   M: musica", 440, 10, RAYWHITE);
    draw_text_centered("su/giu' + INVIO per scegliere", 456, 10, LIGHTGRAY);
}

void screen_draw_get_ready(const assets_t* assets, float time) {
    if (blink(time, 2.5f)) draw_big_label(assets, "text_get_ready", PLAY_HEIGHT * 0.45f, 3.0f);
}

void screen_draw_boss_warning(const world_t* world) {
    if (world->boss.state != BOSS_ENTERING) return;
    if (blink(world->boss.state_timer, 2.0f)) {
        draw_text_centered("WARNING!", 150, 40, RED);
        draw_text_centered("BOMBER IN ARRIVO", 196, 20, RAYWHITE);
    }
}

void screen_draw_pause(int selected) {
    DrawRectangle(0, 0, SCREEN_WIDTH, PLAY_HEIGHT, Fade(BLACK, 0.55f));
    draw_text_centered("PAUSA", 110, 40, RAYWHITE);
    draw_menu_items(PAUSE_ITEMS, PAUSE_ITEM_COUNT, selected, 190, (float)GetTime());
}

void screen_draw_game_over(const assets_t* assets, int score, int rank, float time) {
    float fade = time < 1.0f ? time : 1.0f;
    DrawRectangle(0, 0, SCREEN_WIDTH, PLAY_HEIGHT, Fade(BLACK, 0.6f * fade));

    draw_big_label(assets, "text_game_over", 110.0f, 4.0f);
    draw_text_centered(TextFormat("SCORE  %07d", score), 175, 30, GOLD);

    if (rank >= 0 && blink(time, 2.0f)) {
        draw_text_centered(TextFormat("NUOVO RECORD! %d^ POSTO", rank + 1), 225, 20, YELLOW);
    }
    if (time > 1.5f) {
        draw_text_centered("PREMI INVIO PER TORNARE AL MENU", 300, 20, RAYWHITE);
    }
}

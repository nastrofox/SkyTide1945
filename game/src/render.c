#include "render.h"

#include <math.h>
#include "boss.h"
#include "config.h"
#include "enemy.h"
#include "player.h"

static const char* ENEMY_SPRITES[ENEMY_TYPE_COUNT] = { "enemy_1", "enemy_2", "enemy_3", "enemy_4" };
static const char* ISLAND_SPRITES[3] = { "island_1", "island_2", "island_3" };
static const char* POWERUP_SPRITES[POWERUP_KIND_COUNT] = { "pow_weapon", "pow_energy", "life" };

// enemy4 e il bombardiere del boss sono disegnati con il muso verso l'alto: li giriamo
static const float ENEMY_BASE_ROTATION[ENEMY_TYPE_COUNT] = { 0.0f, 0.0f, 0.0f, 180.0f };
#define BOSS_ROTATION 180.0f

static const Color SHADOW = { 0, 0, 0, 80 };
static const Color HIT_TINT = { 255, 110, 110, 255 };

void draw_text_shadow(const char* text, int x, int y, int size, Color color) {
    int offset = size >= 30 ? 3 : (size >= 20 ? 2 : 1);
    DrawText(text, x + offset, y + offset, size, BLACK);
    DrawText(text, x, y, size, color);
}

void draw_text_centered(const char* text, int y, int size, Color color) {
    int width = MeasureText(text, size);
    draw_text_shadow(text, (SCREEN_WIDTH - width) / 2, y, size, color);
}

void render_background(const level_t* level, const assets_t* assets, int height) {
    const sprite_t* water = assets_sprite(assets, "water");
    if (water) {
        // Piastrelle 32x32 ripetute. Partiamo una riga sopra lo schermo e spostiamo
        // tutto di scroll_offset: quando arriva a 32 torna a 0 e nessuno se ne accorge.
        // Una piastrella in piu' per lato: durante il tremolio non si vedono bordi neri.
        int offset = (int)level->scroll_offset;
        for (int y = -WATER_TILE_SIZE; y < height + WATER_TILE_SIZE; y += WATER_TILE_SIZE) {
            for (int x = -WATER_TILE_SIZE; x < SCREEN_WIDTH + WATER_TILE_SIZE; x += WATER_TILE_SIZE) {
                Vector2 position = { (float)x, (float)(y + offset) };
                DrawTextureRec(water->texture, water->source, position, WHITE);
            }
        }
    }

    for (int i = 0; i < MAX_ISLANDS; i++) {
        const island_t* island = &level->islands[i];
        sprite_draw(assets_sprite(assets, ISLAND_SPRITES[island->kind % 3]), 0, island->position, 1.0f, 0.0f, WHITE);
    }
}

static Vector2 offset_by(Vector2 position, float dx, float dy) {
    Vector2 result = { position.x + dx, position.y + dy };
    return result;
}

static void draw_powerups(const world_t* world, const assets_t* assets) {
    for (size_t i = 0; i < pool_capacity(&world->powerups); i++) {
        if (!pool_is_alive(&world->powerups, i)) continue;
        const powerup_t* powerup = pool_get(&world->powerups, i);

        float pulse = 1.0f + 0.12f * sinf(powerup->life_time * 8.0f);
        sprite_draw(assets_sprite(assets, POWERUP_SPRITES[powerup->kind]), 0, powerup->position, pulse, 0.0f, WHITE);
    }
}

static void draw_enemies(const world_t* world, const assets_t* assets) {
    // Prima tutte le ombre, poi tutti gli aerei: un'ombra non copre mai un aereo
    for (int pass = 0; pass < 2; pass++) {
        for (size_t i = 0; i < pool_capacity(&world->enemies); i++) {
            if (!pool_is_alive(&world->enemies, i)) continue;
            const enemy_t* enemy = pool_get(&world->enemies, i);

            const sprite_t* sprite = assets_sprite(assets, ENEMY_SPRITES[enemy->type]);
            float rotation = ENEMY_BASE_ROTATION[enemy->type] + enemy_heading(enemy);

            if (pass == 0) {
                sprite_draw(sprite, enemy->anim.frame, offset_by(enemy->position, 10.0f, 14.0f), 0.8f, rotation, SHADOW);
            } else {
                Color tint = enemy->hit_flash > 0.0f ? HIT_TINT : WHITE;
                sprite_draw(sprite, enemy->anim.frame, enemy->position, 1.0f, rotation, tint);
            }
        }
    }
}

static void draw_boss(const world_t* world, const assets_t* assets) {
    const boss_t* boss = &world->boss;
    if (!boss_is_active(boss)) return;

    const sprite_t* sprite = assets_sprite(assets, "boss");
    Vector2 position = boss->position;
    Color tint = boss->hit_flash > 0.0f ? HIT_TINT : WHITE;

    if (boss->state == BOSS_DYING) {
        position.x += sinf(world->time * 70.0f) * 3.0f;
        unsigned char gray = (unsigned char)(255.0f * (1.0f - 0.5f * boss->state_timer / BOSS_DYING_TIME));
        tint = (Color){ gray, gray, gray, 255 };
    }

    sprite_draw(sprite, 0, offset_by(position, 22.0f, 34.0f), BOSS_SCALE * 0.8f, BOSS_ROTATION, SHADOW);
    sprite_draw(sprite, 0, position, BOSS_SCALE, BOSS_ROTATION, tint);
}

static void draw_bullets(const pool_t* bullets, const assets_t* assets) {
    const sprite_t* player_bullet = assets_sprite(assets, "player_bullet");
    const sprite_t* enemy_bullet = assets_sprite(assets, "enemy_bullet");
    const sprite_t* boss_bullet = assets_sprite(assets, "boss_bullet");

    for (size_t i = 0; i < pool_capacity(bullets); i++) {
        if (!pool_is_alive(bullets, i)) continue;
        const bullet_t* bullet = pool_get(bullets, i);

        switch (bullet->kind) {
        case BULLET_PLAYER: {
            float rotation = atan2f(bullet->velocity.x, -bullet->velocity.y) * RAD2DEG;
            sprite_draw(player_bullet, 0, bullet->position, 1.0f, rotation, WHITE);
            break;
        }
        case BULLET_ENEMY:
            sprite_draw(enemy_bullet, 0, bullet->position, 1.0f, 0.0f, WHITE);
            break;
        case BULLET_BOSS:
            sprite_draw(boss_bullet, 0, bullet->position, 1.2f, 0.0f, WHITE);
            break;
        }
    }
}

static void draw_player(const world_t* world, const assets_t* assets) {
    const player_t* player = &world->player;
    if (!player_is_visible(player)) return;

    const sprite_t* sprite = assets_sprite(assets, "player");
    sprite_draw(sprite, player->anim.frame, offset_by(player->position, 16.0f, 22.0f), 0.7f, 0.0f, SHADOW);
    sprite_draw(sprite, player->anim.frame, player->position, 1.0f, 0.0f, WHITE);
}

static void draw_explosions(const world_t* world, const assets_t* assets) {
    const sprite_t* small = assets_sprite(assets, "explosion_small");
    const sprite_t* big = assets_sprite(assets, "explosion_big");

    for (size_t i = 0; i < pool_capacity(&world->explosions); i++) {
        if (!pool_is_alive(&world->explosions, i)) continue;
        const explosion_t* explosion = pool_get(&world->explosions, i);
        if (explosion->delay > 0.0f) continue;

        const sprite_t* sprite = explosion->kind == EXPLOSION_SMALL ? small : big;
        sprite_draw(sprite, explosion->anim.frame, explosion->position, explosion->scale, 0.0f, WHITE);
    }
}

void render_world(const world_t* world, const assets_t* assets) {
    Camera2D camera = { 0 };
    camera.zoom = 1.0f;
    if (world->shake > 0.0f) {
        camera.offset.x = sinf(world->time * 90.0f) * world->shake;
        camera.offset.y = cosf(world->time * 70.0f) * world->shake;
    }

    BeginMode2D(camera);
    render_background(&world->level, assets, PLAY_HEIGHT);
    draw_powerups(world, assets);
    draw_enemies(world, assets);
    draw_boss(world, assets);
    draw_bullets(&world->player_bullets, assets);
    draw_player(world, assets);
    draw_explosions(world, assets);
    draw_bullets(&world->enemy_bullets, assets);
    EndMode2D();
}

static void draw_boss_bar(const boss_t* boss) {
    if (boss->state != BOSS_ENTERING && boss->state != BOSS_FIGHTING) return;

    Rectangle frame = { 120.0f, 10.0f, 400.0f, 10.0f };
    float ratio = (float)boss->hp / (float)boss->max_hp;

    DrawRectangleRec(frame, Fade(BLACK, 0.6f));
    DrawRectangle((int)frame.x, (int)frame.y, (int)(frame.width * ratio), (int)frame.height, boss_is_enraged(boss) ? ORANGE : RED);
    DrawRectangleLinesEx(frame, 1.0f, RAYWHITE);
    draw_text_shadow("BOSS", 80, 10, 10, RAYWHITE);
}

void render_hud(const world_t* world, const assets_t* assets, int best_score, bool music_on) {
    const player_t* player = &world->player;
    const int panel_y = PLAY_HEIGHT;

    const sprite_t* panel = assets_sprite(assets, "panel");
    if (panel) DrawTextureRec(panel->texture, panel->source, (Vector2){ 0.0f, (float)panel_y }, WHITE);

    const sprite_t* life = assets_sprite(assets, "life");
    for (int i = 0; i < player->lives; i++) {
        sprite_draw(life, 0, (Vector2){ 22.0f + (float)i * 26.0f, (float)panel_y + 18.0f }, 0.85f, 0.0f, WHITE);
    }

    float energy = (float)player->energy / (float)PLAYER_MAX_ENERGY;
    Color energy_color = energy > 0.6f ? GREEN : (energy > 0.3f ? YELLOW : RED);
    DrawText("ENERGY", 12, panel_y + 33, 10, LIGHTGRAY);
    DrawRectangle(12, panel_y + 45, (int)(126.0f * energy), 10, energy_color);

    draw_text_shadow(TextFormat("%07d", world->score), 232, panel_y + 8, 20, GOLD);
    draw_text_shadow(TextFormat("HI %07d", world->score > best_score ? world->score : best_score), 178, panel_y + 36, 10, LIGHTGRAY);

    draw_text_shadow("POWER", 178, panel_y + 52, 10, LIGHTGRAY);
    for (int i = 0; i < PLAYER_MAX_WEAPON_LEVEL; i++) {
        Color pip = i < player->weapon_level ? ORANGE : DARKGRAY;
        DrawRectangle(222 + i * 14, panel_y + 52, 10, 9, pip);
    }

    if (!music_on) DrawText("MUSIC OFF (M)", 380, panel_y + 52, 10, GRAY);

    draw_boss_bar(&world->boss);
}

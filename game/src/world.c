#include "world.h"

#include <math.h>
#include <string.h>
#include "collision.h"
#include "config.h"
#include "enemy.h"
#include "player.h"

#define ENEMY_SPAWN_Y          -24.0f
#define POWERUP_SIZE            26.0f
#define POWERUP_ENERGY_AMOUNT     50
#define POWERUP_MAX_BONUS_SCORE  300
#define LIFE_MAX_BONUS_SCORE    1000
#define SHAKE_DECAY             25.0f   // pixel al secondo

static Vector2 vec2(float x, float y) {
    Vector2 v = { x, y };
    return v;
}

static Vector2 direction_to(Vector2 from, Vector2 to) {
    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float length = sqrtf(dx * dx + dy * dy);
    if (length < 0.001f) return vec2(0.0f, 1.0f);
    return vec2(dx / length, dy / length);
}

static Vector2 rotate(Vector2 v, float radians) {
    float c = cosf(radians);
    float s = sinf(radians);
    return vec2(v.x * c - v.y * s, v.x * s + v.y * c);
}

static Vector2 scale(Vector2 v, float factor) {
    return vec2(v.x * factor, v.y * factor);
}

static void add_shake(world_t* world, float amount) {
    if (amount > world->shake) world->shake = amount;
}

bool world_has_event(const world_t* world, world_event_t event) {
    return (world->events & (unsigned int)event) != 0;
}

Rectangle bullet_hitbox(const bullet_t* bullet) {
    switch (bullet->kind) {
    case BULLET_PLAYER: return rect_centered(bullet->position, 8.0f, 18.0f);
    case BULLET_ENEMY:  return rect_centered(bullet->position, 6.0f, 6.0f);
    default:            return rect_centered(bullet->position, 8.0f, 8.0f);
    }
}

Rectangle powerup_hitbox(const powerup_t* powerup) {
    return rect_centered(powerup->position, POWERUP_SIZE, POWERUP_SIZE);
}

enemy_t* world_spawn_enemy(world_t* world, enemy_type_t type, move_pattern_t pattern, Vector2 position, float direction) {
    enemy_t* enemy = pool_spawn(&world->enemies);
    if (!enemy) return NULL;

    enemy_init(enemy, type, pattern, position, direction, level_speed_multiplier(&world->level));
    enemy->fire_timer += rng_float(&world->rng, 0.0f, 0.8f);
    return enemy;
}

bullet_t* world_spawn_bullet(world_t* world, bullet_kind_t kind, Vector2 position, Vector2 velocity) {
    pool_t* pool = kind == BULLET_PLAYER ? &world->player_bullets : &world->enemy_bullets;
    bullet_t* bullet = pool_spawn(pool);
    if (!bullet) return NULL;

    bullet->kind = kind;
    bullet->position = position;
    bullet->velocity = velocity;
    bullet->damage = kind == BULLET_PLAYER ? 1 : DAMAGE_ENEMY_BULLET;
    return bullet;
}

explosion_t* world_spawn_explosion(world_t* world, explosion_kind_t kind, Vector2 position, float scale_factor, float delay) {
    explosion_t* explosion = pool_spawn(&world->explosions);
    if (!explosion) return NULL;

    explosion->kind = kind;
    explosion->position = position;
    explosion->scale = scale_factor;
    explosion->delay = delay;
    if (kind == EXPLOSION_SMALL) anim_init(&explosion->anim, 6, 18.0f, false);
    else                         anim_init(&explosion->anim, 7, 14.0f, false);
    return explosion;
}

powerup_t* world_spawn_powerup(world_t* world, powerup_kind_t kind, Vector2 position) {
    powerup_t* powerup = pool_spawn(&world->powerups);
    if (!powerup) return NULL;

    powerup->kind = kind;
    powerup->position = position;
    powerup->life_time = 0.0f;
    return powerup;
}

bool world_init(world_t* world, unsigned int seed) {
    memset(world, 0, sizeof(*world));
    rng_seed(&world->rng, seed);
    level_init(&world->level, &world->rng);

    bool ok = pool_init(&world->enemies, sizeof(enemy_t), MAX_ENEMIES)
           && pool_init(&world->player_bullets, sizeof(bullet_t), MAX_PLAYER_BULLETS)
           && pool_init(&world->enemy_bullets, sizeof(bullet_t), MAX_ENEMY_BULLETS)
           && pool_init(&world->explosions, sizeof(explosion_t), MAX_EXPLOSIONS)
           && pool_init(&world->powerups, sizeof(powerup_t), MAX_POWERUPS);
    if (!ok) {
        world_destroy(world);
        return false;
    }

    world_reset(world);
    return true;
}

void world_reset(world_t* world) {
    pool_clear(&world->enemies);
    pool_clear(&world->player_bullets);
    pool_clear(&world->enemy_bullets);
    pool_clear(&world->explosions);
    pool_clear(&world->powerups);

    player_init(&world->player);
    memset(&world->boss, 0, sizeof(world->boss));
    level_reset(&world->level, &world->rng);

    world->score = 0;
    world->time = 0.0f;
    world->get_ready_timer = GET_READY_TIME;
    world->shake = 0.0f;
    world->events = 0;
    world->game_over = false;
}

void world_destroy(world_t* world) {
    pool_destroy(&world->enemies);
    pool_destroy(&world->player_bullets);
    pool_destroy(&world->enemy_bullets);
    pool_destroy(&world->explosions);
    pool_destroy(&world->powerups);
    level_destroy(&world->level);
}

static void player_shoot(world_t* world) {
    player_t* player = &world->player;
    Vector2 nose = vec2(player->position.x, player->position.y - 26.0f);
    Vector2 up = vec2(0.0f, -PLAYER_BULLET_SPEED);

    switch (player->weapon_level) {
    case 1:
        world_spawn_bullet(world, BULLET_PLAYER, nose, up);
        break;
    case 2:
        world_spawn_bullet(world, BULLET_PLAYER, vec2(nose.x - 10.0f, nose.y), up);
        world_spawn_bullet(world, BULLET_PLAYER, vec2(nose.x + 10.0f, nose.y), up);
        break;
    default:
        world_spawn_bullet(world, BULLET_PLAYER, nose, up);
        world_spawn_bullet(world, BULLET_PLAYER, vec2(nose.x - 8.0f, nose.y + 4.0f), rotate(up, -0.26f));
        world_spawn_bullet(world, BULLET_PLAYER, vec2(nose.x + 8.0f, nose.y + 4.0f), rotate(up, 0.26f));
        break;
    }

    player->fire_cooldown = PLAYER_FIRE_COOLDOWN;
    world->events |= EVENT_PLAYER_SHOT;
}

static void hurt_player(world_t* world, int damage) {
    if (!player_is_vulnerable(&world->player)) return;

    bool exploded = player_damage(&world->player, damage);
    world->events |= EVENT_PLAYER_HIT;
    add_shake(world, 5.0f);

    if (exploded) {
        world_spawn_explosion(world, EXPLOSION_BIG, world->player.position, 1.0f, 0.0f);
        world->events |= EVENT_PLAYER_EXPLODED;
        add_shake(world, 10.0f);
    }
}

static void apply_powerup(world_t* world, powerup_kind_t kind) {
    player_t* player = &world->player;

    switch (kind) {
    case POWERUP_WEAPON:
        if (player->weapon_level < PLAYER_MAX_WEAPON_LEVEL) player->weapon_level++;
        else world->score += POWERUP_MAX_BONUS_SCORE;
        break;
    case POWERUP_ENERGY:
        player->energy += POWERUP_ENERGY_AMOUNT;
        if (player->energy > PLAYER_MAX_ENERGY) player->energy = PLAYER_MAX_ENERGY;
        break;
    case POWERUP_LIFE:
        if (player->lives < PLAYER_MAX_LIVES) {
            player->lives++;
            world->events |= EVENT_EXTRA_LIFE;
        } else {
            world->score += LIFE_MAX_BONUS_SCORE;
        }
        break;
    case POWERUP_KIND_COUNT:
        break;
    }
    world->events |= EVENT_POWERUP_TAKEN;
}

static void maybe_drop_powerup(world_t* world, const enemy_t* enemy) {
    float bonus = enemy->type == ENEMY_GUNNER ? 0.25f : 0.0f;
    float roll = rng_float(&world->rng, 0.0f, 1.0f);

    if      (roll < 0.050f + bonus) world_spawn_powerup(world, POWERUP_WEAPON, enemy->position);
    else if (roll < 0.090f + bonus) world_spawn_powerup(world, POWERUP_ENERGY, enemy->position);
    else if (roll < 0.105f + bonus) world_spawn_powerup(world, POWERUP_LIFE, enemy->position);
}

static void kill_enemy(world_t* world, size_t index, const enemy_t* enemy) {
    world->score += enemy_info(enemy->type)->score;
    world_spawn_explosion(world, EXPLOSION_SMALL, enemy->position, 1.0f, 0.0f);
    world->events |= EVENT_ENEMY_EXPLODED;
    add_shake(world, 1.5f);
    maybe_drop_powerup(world, enemy);
    pool_despawn(&world->enemies, index);
}

static void enemy_fire(world_t* world, enemy_t* enemy) {
    const enemy_info_t* info = enemy_info(enemy->type);
    if (info->fire_interval <= 0.0f || enemy->fire_timer > 0.0f || !enemy_can_fire(enemy)) return;

    enemy->fire_timer = info->fire_interval * rng_float(&world->rng, 0.8f, 1.25f);

    const player_t* player = &world->player;
    if (player->state == PLAYER_EXPLODING || player->state == PLAYER_DEAD) return;

    Vector2 muzzle = vec2(enemy->position.x, enemy->position.y + 12.0f);
    Vector2 aim = direction_to(muzzle, player->position);
    if (aim.y < 0.2f) return;

    if (enemy->type == ENEMY_GUNNER) {
        for (int i = -1; i <= 1; i++) {
            world_spawn_bullet(world, BULLET_ENEMY, muzzle, scale(rotate(aim, (float)i * 0.3f), ENEMY_BULLET_SPEED));
        }
    } else {
        world_spawn_bullet(world, BULLET_ENEMY, muzzle, scale(aim, ENEMY_BULLET_SPEED));
    }
}

static void update_enemies(world_t* world, float dt) {
    for (size_t i = 0; i < pool_capacity(&world->enemies); i++) {
        if (!pool_is_alive(&world->enemies, i)) continue;
        enemy_t* enemy = pool_get(&world->enemies, i);

        enemy_update(enemy, dt);
        if (enemy_is_offscreen(enemy)) {
            pool_despawn(&world->enemies, i);
            continue;
        }
        enemy_fire(world, enemy);
    }
}

static void update_waves(world_t* world, float dt) {
    if (world->get_ready_timer > 0.0f) return;
    if (boss_is_active(&world->boss)) return;

    level_t* level = &world->level;
    if (level_boss_due(level) && aiv_list_is_empty(&level->wave_queue) && pool_alive_count(&world->enemies) == 0) {
        boss_start(&world->boss, level->bosses_defeated + 1);
        world->events |= EVENT_BOSS_INCOMING;
        return;
    }

    level_advance_waves(level, dt);
    spawn_event_t event;
    while (level_pop_due_spawn(level, &world->rng, &event)) {
        world_spawn_enemy(world, event.type, event.pattern, vec2(event.x, ENEMY_SPAWN_Y), event.direction);
    }
}

static void boss_fire(world_t* world) {
    boss_t* boss = &world->boss;
    if (!boss_is_vulnerable(boss) || boss->fire_timer > 0.0f) return;

    bool enraged = boss_is_enraged(boss);
    Vector2 muzzle = vec2(boss->position.x, boss->position.y + 30.0f);
    int attack = (boss->shots_fired / 3) % 3;   // 3 raffiche per attacco, poi cambia

    switch (attack) {
    case 0: {
        int count = enraged ? 9 : 7;
        for (int i = 0; i < count; i++) {
            float angle = PI * 0.5f + ((float)i - (float)(count - 1) * 0.5f) * 0.18f;
            world_spawn_bullet(world, BULLET_BOSS, muzzle, vec2(cosf(angle) * BOSS_BULLET_SPEED, sinf(angle) * BOSS_BULLET_SPEED));
        }
        boss->fire_timer = enraged ? 0.8f : 1.1f;
        break;
    }
    case 1: {
        for (int side = -1; side <= 1; side += 2) {
            Vector2 cannon = vec2(boss->position.x + (float)side * 36.0f, boss->position.y + 10.0f);
            Vector2 aim = direction_to(cannon, world->player.position);
            for (int k = 0; k < 3; k++) {
                world_spawn_bullet(world, BULLET_BOSS, cannon, scale(aim, BOSS_BULLET_SPEED * (1.0f + 0.15f * (float)k)));
            }
        }
        boss->fire_timer = enraged ? 0.55f : 0.75f;
        break;
    }
    default: {
        int count = enraged ? 20 : 14;
        float offset = (float)boss->shots_fired * 0.2f;
        for (int i = 0; i < count; i++) {
            float angle = offset + (float)i * (2.0f * PI / (float)count);
            world_spawn_bullet(world, BULLET_BOSS, boss->position, vec2(cosf(angle) * BOSS_BULLET_SPEED, sinf(angle) * BOSS_BULLET_SPEED));
        }
        boss->fire_timer = enraged ? 1.0f : 1.4f;
        break;
    }
    }
    boss->shots_fired++;
}

static void on_boss_killed(world_t* world) {
    world->score += BOSS_SCORE * world->boss.level;
    pool_clear(&world->enemy_bullets);
    world->events |= EVENT_ENEMY_EXPLODED;
    add_shake(world, 8.0f);
}

static void on_boss_destroyed(world_t* world) {
    Vector2 center = world->boss.position;
    world_spawn_explosion(world, EXPLOSION_BIG, center, 2.0f, 0.0f);
    world_spawn_explosion(world, EXPLOSION_BIG, vec2(center.x - 40.0f, center.y - 10.0f), 1.5f, 0.15f);
    world_spawn_explosion(world, EXPLOSION_BIG, vec2(center.x + 40.0f, center.y + 10.0f), 1.5f, 0.30f);

    world_spawn_powerup(world, POWERUP_LIFE, vec2(center.x - 30.0f, center.y));
    world_spawn_powerup(world, POWERUP_WEAPON, vec2(center.x + 30.0f, center.y));

    world->events |= EVENT_BOSS_EXPLODED;
    add_shake(world, 14.0f);
    level_boss_defeated(&world->level);
}

static void update_boss(world_t* world, float dt) {
    boss_t* boss = &world->boss;
    if (!boss_is_active(boss)) return;

    boss_state_t before = boss->state;
    boss_update(boss, dt);

    if (boss->state == BOSS_FIGHTING) boss_fire(world);

    if (boss->state == BOSS_DYING && rng_chance(&world->rng, dt * 14.0f)) {
        Rectangle body = boss_hitbox(boss);
        Vector2 where = vec2(rng_float(&world->rng, body.x, body.x + body.width),
                             rng_float(&world->rng, body.y, body.y + body.height));
        world_spawn_explosion(world, EXPLOSION_SMALL, where, 1.5f, 0.0f);
        world->events |= EVENT_ENEMY_EXPLODED;
        add_shake(world, 3.0f);
    }

    if (before == BOSS_DYING && boss->state == BOSS_INACTIVE) on_boss_destroyed(world);
}

static bool is_outside_play_area(Vector2 position, float margin) {
    return position.y < -margin || position.y > PLAY_HEIGHT + margin ||
           position.x < -margin || position.x > PLAY_WIDTH + margin;
}

static void update_bullets(pool_t* bullets, float dt) {
    for (size_t i = 0; i < pool_capacity(bullets); i++) {
        if (!pool_is_alive(bullets, i)) continue;
        bullet_t* bullet = pool_get(bullets, i);

        bullet->position.x += bullet->velocity.x * dt;
        bullet->position.y += bullet->velocity.y * dt;
        if (is_outside_play_area(bullet->position, 20.0f)) pool_despawn(bullets, i);
    }
}

static void update_powerups(world_t* world, float dt) {
    for (size_t i = 0; i < pool_capacity(&world->powerups); i++) {
        if (!pool_is_alive(&world->powerups, i)) continue;
        powerup_t* powerup = pool_get(&world->powerups, i);

        powerup->life_time += dt;
        powerup->position.y += SCROLL_SPEED * 0.9f * dt;
        powerup->position.x += sinf(powerup->life_time * 3.0f) * 25.0f * dt;
        if (powerup->position.y > PLAY_HEIGHT + 20.0f) pool_despawn(&world->powerups, i);
    }
}

static void update_explosions(world_t* world, float dt) {
    for (size_t i = 0; i < pool_capacity(&world->explosions); i++) {
        if (!pool_is_alive(&world->explosions, i)) continue;
        explosion_t* explosion = pool_get(&world->explosions, i);

        if (explosion->delay > 0.0f) {
            explosion->delay -= dt;
            continue;
        }
        explosion->position.y += SCROLL_SPEED * 0.5f * dt;
        anim_update(&explosion->anim, dt);
        if (explosion->anim.finished) pool_despawn(&world->explosions, i);
    }
}

static void collide_player_bullets(world_t* world) {
    for (size_t i = 0; i < pool_capacity(&world->player_bullets); i++) {
        if (!pool_is_alive(&world->player_bullets, i)) continue;
        bullet_t* bullet = pool_get(&world->player_bullets, i);
        Rectangle hitbox = bullet_hitbox(bullet);
        bool consumed = false;

        for (size_t j = 0; j < pool_capacity(&world->enemies) && !consumed; j++) {
            if (!pool_is_alive(&world->enemies, j)) continue;
            enemy_t* enemy = pool_get(&world->enemies, j);
            if (!rect_overlaps(hitbox, enemy_hitbox(enemy))) continue;

            consumed = true;
            enemy->hp -= bullet->damage;
            if (enemy->hp <= 0) {
                kill_enemy(world, j, enemy);
            } else {
                enemy->hit_flash = 0.08f;
                world->events |= EVENT_ENEMY_HIT;
            }
        }

        if (!consumed && boss_is_vulnerable(&world->boss) && rect_overlaps(hitbox, boss_hitbox(&world->boss))) {
            consumed = true;
            if (boss_damage(&world->boss, bullet->damage)) on_boss_killed(world);
            else world->events |= EVENT_ENEMY_HIT;
        }

        for (size_t k = 0; k < pool_capacity(&world->enemy_bullets) && !consumed; k++) {
            if (!pool_is_alive(&world->enemy_bullets, k)) continue;
            bullet_t* enemy_bullet = pool_get(&world->enemy_bullets, k);
            if (!rect_overlaps(hitbox, bullet_hitbox(enemy_bullet))) continue;

            consumed = true;
            world_spawn_explosion(world, EXPLOSION_SMALL, enemy_bullet->position, 0.5f, 0.0f);
            world->score += SCORE_BULLET_CANCEL;
            pool_despawn(&world->enemy_bullets, k);
        }

        if (consumed) pool_despawn(&world->player_bullets, i);
    }
}

static void collide_with_player(world_t* world) {
    player_t* player = &world->player;
    Rectangle player_box = player_hitbox(player);

    if (player->state == PLAYER_ALIVE || player->state == PLAYER_RESPAWNING) {
        for (size_t i = 0; i < pool_capacity(&world->powerups); i++) {
            if (!pool_is_alive(&world->powerups, i)) continue;
            powerup_t* powerup = pool_get(&world->powerups, i);
            if (!rect_overlaps(player_box, powerup_hitbox(powerup))) continue;

            apply_powerup(world, powerup->kind);
            pool_despawn(&world->powerups, i);
        }
    }

    for (size_t i = 0; i < pool_capacity(&world->enemy_bullets) && player_is_vulnerable(player); i++) {
        if (!pool_is_alive(&world->enemy_bullets, i)) continue;
        bullet_t* bullet = pool_get(&world->enemy_bullets, i);
        if (!rect_overlaps(player_box, bullet_hitbox(bullet))) continue;

        int damage = bullet->damage;
        pool_despawn(&world->enemy_bullets, i);
        hurt_player(world, damage);
    }

    for (size_t i = 0; i < pool_capacity(&world->enemies) && player_is_vulnerable(player); i++) {
        if (!pool_is_alive(&world->enemies, i)) continue;
        enemy_t* enemy = pool_get(&world->enemies, i);
        if (!rect_overlaps(player_box, enemy_hitbox(enemy))) continue;

        kill_enemy(world, i, enemy);
        hurt_player(world, DAMAGE_ENEMY_CRASH);
    }

    if (player_is_vulnerable(player) &&
        (world->boss.state == BOSS_ENTERING || world->boss.state == BOSS_FIGHTING) &&
        rect_overlaps(player_box, boss_hitbox(&world->boss))) {
        hurt_player(world, DAMAGE_BOSS_CRASH);
    }
}

void world_update(world_t* world, const player_input_t* input, float dt) {
    static const player_input_t no_input = { 0 };
    if (!input) input = &no_input;

    world->events = 0;
    world->time += dt;
    if (world->get_ready_timer > 0.0f) world->get_ready_timer -= dt;

    level_update_background(&world->level, &world->rng, dt);

    player_update(&world->player, input, dt);
    if (input->fire && player_can_shoot(&world->player)) player_shoot(world);

    update_waves(world, dt);
    update_enemies(world, dt);
    update_boss(world, dt);
    update_bullets(&world->player_bullets, dt);
    update_bullets(&world->enemy_bullets, dt);
    update_powerups(world, dt);
    update_explosions(world, dt);

    collide_player_bullets(world);
    collide_with_player(world);

    if (world->player.state == PLAYER_DEAD && !world->game_over) {
        world->game_over = true;
        world->events |= EVENT_GAME_OVER;
    }

    world->shake -= SHAKE_DECAY * dt;
    if (world->shake < 0.0f) world->shake = 0.0f;
}

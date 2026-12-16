#include "boss.h"

#include <math.h>
#include "collision.h"
#include "config.h"

#define BOSS_ENTER_TIME   3.0f
#define BOSS_FIGHT_Y     85.0f
#define BOSS_START_Y    -80.0f

void boss_start(boss_t* boss, int level) {
    boss->state = BOSS_ENTERING;
    boss->state_timer = 0.0f;
    boss->phase = 0.0f;
    boss->level = level < 1 ? 1 : level;
    boss->max_hp = BOSS_BASE_HP + (boss->level - 1) * BOSS_HP_PER_LEVEL;
    boss->hp = boss->max_hp;
    boss->position.x = PLAY_WIDTH * 0.5f;
    boss->position.y = BOSS_START_Y;
    boss->fire_timer = 1.0f;
    boss->shots_fired = 0;
    boss->hit_flash = 0.0f;
}

static void change_state(boss_t* boss, boss_state_t state) {
    boss->state = state;
    boss->state_timer = 0.0f;
}

void boss_update(boss_t* boss, float dt) {
    if (boss->state == BOSS_INACTIVE) return;

    boss->state_timer += dt;
    if (boss->hit_flash > 0.0f) boss->hit_flash -= dt;

    switch (boss->state) {
    case BOSS_ENTERING: {
        float t = boss->state_timer / BOSS_ENTER_TIME;
        if (t > 1.0f) t = 1.0f;
        boss->position.y = BOSS_START_Y + (BOSS_FIGHT_Y - BOSS_START_Y) * t;
        if (boss->state_timer >= BOSS_ENTER_TIME) change_state(boss, BOSS_FIGHTING);
        break;
    }

    case BOSS_FIGHTING: {
        // Movimento a "otto": due seni con frequenze diverse.
        // Facciamo avanzare una "fase" (e non usiamo direttamente il tempo) cosi'
        // quando il boss accelera non salta di colpo in un'altra posizione.
        float speed = boss_is_enraged(boss) ? 1.4f : 1.0f;
        boss->phase += dt * speed;
        boss->position.x = PLAY_WIDTH * 0.5f + sinf(boss->phase * 0.7f) * 180.0f;
        boss->position.y = BOSS_FIGHT_Y + sinf(boss->phase * 1.6f) * 15.0f;
        if (boss->fire_timer > 0.0f) boss->fire_timer -= dt;
        break;
    }

    case BOSS_DYING:
        boss->position.y += 25.0f * dt;
        if (boss->state_timer >= BOSS_DYING_TIME) change_state(boss, BOSS_INACTIVE);
        break;

    case BOSS_INACTIVE:
        break;
    }
}

bool boss_damage(boss_t* boss, int amount) {
    if (!boss_is_vulnerable(boss)) return false;

    boss->hp -= amount;
    boss->hit_flash = 0.06f;
    if (boss->hp > 0) return false;

    boss->hp = 0;
    change_state(boss, BOSS_DYING);
    return true;
}

bool boss_is_active(const boss_t* boss) {
    return boss->state != BOSS_INACTIVE;
}

bool boss_is_vulnerable(const boss_t* boss) {
    return boss->state == BOSS_FIGHTING;
}

bool boss_is_enraged(const boss_t* boss) {
    return boss->hp * 2 < boss->max_hp;
}

Rectangle boss_hitbox(const boss_t* boss) {
    Vector2 center = { boss->position.x, boss->position.y - 6.0f };
    return rect_centered(center, 120.0f, 70.0f);
}

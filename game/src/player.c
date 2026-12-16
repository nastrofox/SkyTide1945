#include "player.h"

#include "collision.h"
#include "config.h"

// Lo sprite e' 65x65 ma l'aereo visibile e' piu' piccolo (ali comprese ~59x43):
// una hitbox un po' piu' piccola del disegno rende il gioco piu' "giusto".
#define PLAYER_HITBOX_WIDTH   44.0f
#define PLAYER_HITBOX_HEIGHT  32.0f
#define PLAYER_HALF_SIZE      30.0f

Vector2 player_start_position(void) {
    Vector2 start = { PLAY_WIDTH * 0.5f, PLAY_HEIGHT - 60.0f };
    return start;
}

void player_init(player_t* player) {
    player->position = player_start_position();
    player->state = PLAYER_ALIVE;
    player->state_timer = 0.0f;
    player->lives = PLAYER_START_LIVES;
    player->energy = PLAYER_MAX_ENERGY;
    player->weapon_level = 1;
    player->fire_cooldown = 0.0f;
    anim_init(&player->anim, 3, 20.0f, true);
}

static float clampf(float value, float min, float max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static void move_with_input(player_t* player, const player_input_t* input, float dt) {
    float dx = (float)input->right - (float)input->left;
    float dy = (float)input->down - (float)input->up;

    // In diagonale non vogliamo andare piu' veloci (sqrt(2) volte): normalizziamo
    if (dx != 0.0f && dy != 0.0f) {
        dx *= 0.7071f;
        dy *= 0.7071f;
    }

    player->position.x += dx * PLAYER_SPEED * dt;
    player->position.y += dy * PLAYER_SPEED * dt;
    player->position.x = clampf(player->position.x, PLAYER_HALF_SIZE, PLAY_WIDTH - PLAYER_HALF_SIZE);
    player->position.y = clampf(player->position.y, 40.0f, PLAY_HEIGHT - PLAYER_HALF_SIZE);
}

static void change_state(player_t* player, player_state_t state) {
    player->state = state;
    player->state_timer = 0.0f;
}

void player_update(player_t* player, const player_input_t* input, float dt) {
    player->state_timer += dt;
    if (player->fire_cooldown > 0.0f) player->fire_cooldown -= dt;

    switch (player->state) {
    case PLAYER_ALIVE:
        move_with_input(player, input, dt);
        anim_update(&player->anim, dt);
        break;

    case PLAYER_EXPLODING:
        if (player->state_timer >= PLAYER_EXPLODE_TIME) {
            if (player->lives > 0) {
                change_state(player, PLAYER_RESPAWNING);
                player->position.x = PLAY_WIDTH * 0.5f;
                player->position.y = PLAY_HEIGHT + 40.0f;
                player->energy = PLAYER_MAX_ENERGY;
            } else {
                change_state(player, PLAYER_DEAD);
            }
        }
        break;

    case PLAYER_RESPAWNING: {
        // Consegna: "player control is disabled for 3 seconds" -> l'input viene ignorato.
        // L'aereo sale da solo fino alla posizione di partenza (ease-out).
        anim_update(&player->anim, dt);
        float t = clampf(player->state_timer / PLAYER_FLY_IN_TIME, 0.0f, 1.0f);
        float ease = 1.0f - (1.0f - t) * (1.0f - t);
        float from_y = PLAY_HEIGHT + 40.0f;
        player->position.y = from_y + (player_start_position().y - from_y) * ease;

        if (player->state_timer >= PLAYER_RESPAWN_TIME) change_state(player, PLAYER_ALIVE);
        break;
    }

    case PLAYER_DEAD:
        break;
    }
}

bool player_damage(player_t* player, int amount) {
    if (!player_is_vulnerable(player)) return false;

    player->energy -= amount;
    if (player->energy > 0) return false;

    player->energy = 0;
    player->lives--;
    if (player->weapon_level > 1) player->weapon_level--;
    change_state(player, PLAYER_EXPLODING);
    return true;
}

bool player_can_shoot(const player_t* player) {
    return player->state == PLAYER_ALIVE && player->fire_cooldown <= 0.0f;
}

bool player_is_vulnerable(const player_t* player) {
    return player->state == PLAYER_ALIVE;
}

bool player_is_visible(const player_t* player) {
    switch (player->state) {
    case PLAYER_ALIVE:
        return true;
    case PLAYER_RESPAWNING:
        return ((int)(player->state_timer * PLAYER_BLINK_RATE * 2.0f) % 2) == 0;
    default:
        return false;
    }
}

Rectangle player_hitbox(const player_t* player) {
    Vector2 center = { player->position.x, player->position.y + 2.0f };
    return rect_centered(center, PLAYER_HITBOX_WIDTH, PLAYER_HITBOX_HEIGHT);
}

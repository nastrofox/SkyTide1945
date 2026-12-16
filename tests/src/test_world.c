#define CLOVE_SUITE_NAME WorldTest
#include "clove-unit.h"
#include "boss.h"
#include "config.h"
#include "world.h"

static world_t world;
static const float DT = 1.0f / 60.0f;
static const player_input_t FIRE = { .fire = true };

CLOVE_SUITE_SETUP() {
    world_init(&world, 1234);   // seme fisso: i test sono ripetibili
    world.level.waves_enabled = false;
    world.get_ready_timer = 0.0f;
}

CLOVE_SUITE_TEARDOWN() {
    world_destroy(&world);
}

static unsigned int step(int frames, const player_input_t* input) {
    unsigned int events = 0;
    for (int i = 0; i < frames; i++) {
        world_update(&world, input, DT);
        events |= world.events;
    }
    return events;
}

static Vector2 at(float x, float y) {
    Vector2 v = { x, y };
    return v;
}

static Vector2 still(void) {
    return at(0.0f, 0.0f);
}

static Vector2 upward(void) {
    return at(0.0f, -PLAYER_BULLET_SPEED);
}

CLOVE_TEST(InitStartsANewGame) {
    CLOVE_INT_EQ(0, world.score);
    CLOVE_INT_EQ(PLAYER_START_LIVES, world.player.lives);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.enemies));
    CLOVE_IS_FALSE(world.game_over);
    CLOVE_IS_FALSE(boss_is_active(&world.boss));
}

CLOVE_TEST(FireSpawnsABullet) {
    unsigned int events = step(1, &FIRE);
    CLOVE_SIZET_EQ(1, pool_alive_count(&world.player_bullets));
    CLOVE_IS_TRUE(events & EVENT_PLAYER_SHOT);

    step(1, &FIRE);
    CLOVE_SIZET_EQ(1, pool_alive_count(&world.player_bullets));
}

CLOVE_TEST(BulletsLeavingTheScreenAreRecycled) {
    step(1, &FIRE);
    step(60, NULL);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.player_bullets));
}

CLOVE_TEST(EnemiesLeavingTheScreenAreRecycled) {
    world_spawn_enemy(&world, ENEMY_SCOUT, MOVE_STRAIGHT, at(320.0f, PLAY_HEIGHT + 39.0f), 1.0f);
    step(1, NULL);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.enemies));
    CLOVE_INT_EQ(0, world.score);
}

CLOVE_TEST(EnemyPoolHasAFixedSize) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        CLOVE_NOT_NULL(world_spawn_enemy(&world, ENEMY_SCOUT, MOVE_STRAIGHT, at(100.0f, 50.0f), 1.0f));
    }
    CLOVE_NULL(world_spawn_enemy(&world, ENEMY_SCOUT, MOVE_STRAIGHT, at(100.0f, 50.0f), 1.0f));
}

CLOVE_TEST(ExplosionsEndAndAreRecycled) {
    world_spawn_explosion(&world, EXPLOSION_SMALL, at(100.0f, 100.0f), 1.0f, 0.0f);
    CLOVE_SIZET_EQ(1, pool_alive_count(&world.explosions));
    step(60, NULL);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.explosions));
}

CLOVE_TEST(PlayerBulletDestroysEnemy) {
    world_spawn_enemy(&world, ENEMY_SCOUT, MOVE_STRAIGHT, at(320.0f, 100.0f), 1.0f);
    world_spawn_bullet(&world, BULLET_PLAYER, at(320.0f, 112.0f), upward());

    unsigned int events = step(1, NULL);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.enemies));
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.player_bullets));
    CLOVE_INT_EQ(100, world.score);
    CLOVE_IS_TRUE(events & EVENT_ENEMY_EXPLODED);
    CLOVE_SIZET_GTE(pool_alive_count(&world.explosions), 1);
}

CLOVE_TEST(ToughEnemiesNeedMoreHits) {
    enemy_t* gunner = world_spawn_enemy(&world, ENEMY_GUNNER, MOVE_HOVER, at(320.0f, 100.0f), 1.0f);
    world_spawn_bullet(&world, BULLET_PLAYER, at(320.0f, 112.0f), upward());

    unsigned int events = step(1, NULL);
    CLOVE_SIZET_EQ(1, pool_alive_count(&world.enemies));
    CLOVE_INT_EQ(4, gunner->hp);
    CLOVE_INT_EQ(0, world.score);
    CLOVE_IS_TRUE(events & EVENT_ENEMY_HIT);
}

CLOVE_TEST(EnemyBulletDamagesPlayer) {
    world_spawn_bullet(&world, BULLET_ENEMY, world.player.position, still());

    unsigned int events = step(1, NULL);
    CLOVE_INT_EQ(PLAYER_MAX_ENERGY - DAMAGE_ENEMY_BULLET, world.player.energy);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.enemy_bullets));
    CLOVE_IS_TRUE(events & EVENT_PLAYER_HIT);
}

CLOVE_TEST(CrashingIntoAnEnemyHurtsBoth) {
    world_spawn_enemy(&world, ENEMY_SCOUT, MOVE_STRAIGHT, world.player.position, 1.0f);

    unsigned int events = step(1, NULL);
    CLOVE_INT_EQ(PLAYER_MAX_ENERGY - DAMAGE_ENEMY_CRASH, world.player.energy);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.enemies));
    CLOVE_IS_TRUE(events & EVENT_ENEMY_EXPLODED);
}

CLOVE_TEST(BulletsCancelEachOther) {
    world_spawn_bullet(&world, BULLET_ENEMY, at(100.0f, 100.0f), still());
    world_spawn_bullet(&world, BULLET_PLAYER, at(100.0f, 108.0f), upward());

    step(1, NULL);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.enemy_bullets));
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.player_bullets));
    CLOVE_INT_EQ(SCORE_BULLET_CANCEL, world.score);
}

CLOVE_TEST(NoEnergyCostsALife) {
    world.player.energy = DAMAGE_ENEMY_BULLET;
    world_spawn_bullet(&world, BULLET_ENEMY, world.player.position, still());

    unsigned int events = step(1, NULL);
    CLOVE_INT_EQ(PLAYER_START_LIVES - 1, world.player.lives);
    CLOVE_INT_EQ(PLAYER_EXPLODING, world.player.state);
    CLOVE_IS_TRUE(events & EVENT_PLAYER_EXPLODED);
}

CLOVE_TEST(RespawningPlayerCannotBeHit) {
    world.player.energy = DAMAGE_ENEMY_BULLET;
    world_spawn_bullet(&world, BULLET_ENEMY, world.player.position, still());
    step(1, NULL);
    step((int)((PLAYER_EXPLODE_TIME + 0.2f) * 60.0f), NULL);
    CLOVE_INT_EQ(PLAYER_RESPAWNING, world.player.state);

    world_spawn_bullet(&world, BULLET_ENEMY, world.player.position, still());
    step(1, NULL);
    CLOVE_INT_EQ(PLAYER_MAX_ENERGY, world.player.energy);
    CLOVE_INT_EQ(PLAYER_START_LIVES - 1, world.player.lives);
}

CLOVE_TEST(GameOverWhenNoLivesAreLeft) {
    world.player.lives = 1;
    world.player.energy = DAMAGE_ENEMY_BULLET;
    world_spawn_bullet(&world, BULLET_ENEMY, world.player.position, still());

    unsigned int events = step((int)((PLAYER_EXPLODE_TIME + 0.2f) * 60.0f), NULL);
    CLOVE_IS_TRUE(world.game_over);
    CLOVE_IS_TRUE(events & EVENT_GAME_OVER);
    CLOVE_INT_EQ(PLAYER_DEAD, world.player.state);
}

CLOVE_TEST(LifePowerupAddsALife) {
    world_spawn_powerup(&world, POWERUP_LIFE, world.player.position);

    unsigned int events = step(1, NULL);
    CLOVE_INT_EQ(PLAYER_START_LIVES + 1, world.player.lives);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.powerups));
    CLOVE_IS_TRUE(events & EVENT_EXTRA_LIFE);
}

CLOVE_TEST(LifePowerupAtMaxLivesGivesPoints) {
    world.player.lives = PLAYER_MAX_LIVES;
    world_spawn_powerup(&world, POWERUP_LIFE, world.player.position);

    step(1, NULL);
    CLOVE_INT_EQ(PLAYER_MAX_LIVES, world.player.lives);
    CLOVE_INT_EQ(1000, world.score);
}

CLOVE_TEST(WeaponPowerupGivesSpecialBullets) {
    world_spawn_powerup(&world, POWERUP_WEAPON, world.player.position);
    step(1, NULL);
    CLOVE_INT_EQ(2, world.player.weapon_level);

    step(1, &FIRE);
    CLOVE_SIZET_EQ(2, pool_alive_count(&world.player_bullets));
}

CLOVE_TEST(WeaponLevelThreeFiresThreeBullets) {
    world.player.weapon_level = 3;
    step(1, &FIRE);
    CLOVE_SIZET_EQ(3, pool_alive_count(&world.player_bullets));
}

CLOVE_TEST(EnergyPowerupRefillsUpToMax) {
    world.player.energy = 30;
    world_spawn_powerup(&world, POWERUP_ENERGY, world.player.position);
    step(1, NULL);
    CLOVE_INT_EQ(80, world.player.energy);

    world.player.energy = 90;
    world_spawn_powerup(&world, POWERUP_ENERGY, world.player.position);
    step(1, NULL);
    CLOVE_INT_EQ(PLAYER_MAX_ENERGY, world.player.energy);
}

CLOVE_TEST(RaiderShootsTowardsThePlayer) {
    world_spawn_enemy(&world, ENEMY_RAIDER, MOVE_HOVER, at(320.0f, 100.0f), 1.0f);
    step((int)(2.1f * 60.0f), NULL);

    CLOVE_SIZET_GTE(pool_alive_count(&world.enemy_bullets), 1);
    const bullet_t* bullet = NULL;
    for (size_t i = 0; i < pool_capacity(&world.enemy_bullets); i++) {
        if (pool_is_alive(&world.enemy_bullets, i)) bullet = pool_get(&world.enemy_bullets, i);
    }
    CLOVE_NOT_NULL(bullet);
    CLOVE_FLOAT_GT(bullet->velocity.y, 0.0f);
}

CLOVE_TEST(ScoutsDoNotShoot) {
    world_spawn_enemy(&world, ENEMY_SCOUT, MOVE_HOVER, at(320.0f, 100.0f), 1.0f);
    step(3 * 60, NULL);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.enemy_bullets));
}

CLOVE_TEST(BossArrivesWhenItIsTime) {
    world.level.wave_clock = BOSS_FIRST_TIME;

    unsigned int events = step(1, NULL);
    CLOVE_INT_EQ(BOSS_ENTERING, world.boss.state);
    CLOVE_IS_TRUE(events & EVENT_BOSS_INCOMING);
}

CLOVE_TEST(BossCannotBeHitWhileEntering) {
    boss_start(&world.boss, 1);
    step(2 * 60, NULL);
    CLOVE_INT_EQ(BOSS_ENTERING, world.boss.state);

    world_spawn_bullet(&world, BULLET_PLAYER, world.boss.position, upward());
    step(1, NULL);
    CLOVE_INT_EQ(world.boss.max_hp, world.boss.hp);
}

CLOVE_TEST(DefeatingTheBossGivesPointsAndRewards) {
    boss_start(&world.boss, 1);
    world.boss.state = BOSS_FIGHTING;
    world.boss.position = at(320.0f, 85.0f);
    world.boss.hp = 1;
    world_spawn_bullet(&world, BULLET_PLAYER, at(320.0f, 90.0f), upward());

    step(1, NULL);
    CLOVE_INT_EQ(BOSS_DYING, world.boss.state);
    CLOVE_INT_EQ(BOSS_SCORE, world.score);

    unsigned int events = step((int)((BOSS_DYING_TIME + 0.2f) * 60.0f), NULL);
    CLOVE_INT_EQ(BOSS_INACTIVE, world.boss.state);
    CLOVE_IS_TRUE(events & EVENT_BOSS_EXPLODED);
    CLOVE_INT_EQ(1, world.level.bosses_defeated);
    CLOVE_SIZET_GTE(pool_alive_count(&world.powerups), 2);
}

CLOVE_TEST(BossGetsAngryBelowHalfHealth) {
    boss_start(&world.boss, 1);
    CLOVE_IS_FALSE(boss_is_enraged(&world.boss));
    world.boss.hp = world.boss.max_hp / 2 - 1;
    CLOVE_IS_TRUE(boss_is_enraged(&world.boss));
}

CLOVE_TEST(StrongerBossAtHigherLevels) {
    boss_start(&world.boss, 1);
    int first_hp = world.boss.max_hp;
    boss_start(&world.boss, 3);
    CLOVE_INT_GT(world.boss.max_hp, first_hp);
}

CLOVE_TEST(ShakeFadesOut) {
    world.shake = 10.0f;
    step(1, NULL);
    CLOVE_FLOAT_LT(world.shake, 10.0f);
    step(60, NULL);
    CLOVE_FLOAT_EQ(0.0f, world.shake);
}

CLOVE_TEST(ResetRestoresEverything) {
    world.score = 500;
    world.player.lives = 1;
    world_spawn_enemy(&world, ENEMY_SCOUT, MOVE_STRAIGHT, at(100.0f, 50.0f), 1.0f);
    world_spawn_bullet(&world, BULLET_ENEMY, at(100.0f, 50.0f), still());

    world_reset(&world);
    CLOVE_INT_EQ(0, world.score);
    CLOVE_INT_EQ(PLAYER_START_LIVES, world.player.lives);
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.enemies));
    CLOVE_SIZET_EQ(0, pool_alive_count(&world.enemy_bullets));
}

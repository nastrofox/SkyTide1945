#include <time.h>
#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif
#include "assets.h"
#include "audio.h"
#include "config.h"
#include "highscore.h"
#include "input.h"
#include "raylib.h"
#include "render.h"
#include "screens.h"
#include "world.h"

typedef enum app_state {
    STATE_SPLASH,
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAME_OVER
} app_state_t;

typedef struct app {
    app_state_t       state;
    float             state_time;
    int               menu_selected;
    int               pause_selected;
    int               new_record_rank;
    bool              quit;

    assets_t          assets;
    audio_t           audio;
    world_t           world;
    highscore_table_t highscores;
} app_t;

static void change_state(app_t* app, app_state_t state) {
    app->state = state;
    app->state_time = 0.0f;
}

static void start_game(app_t* app) {
    world_reset(&app->world);
    change_state(app, STATE_PLAYING);
}

static void end_game(app_t* app) {
    app->new_record_rank = highscore_submit(&app->highscores, app->world.score);
    if (app->new_record_rank >= 0) highscore_save(&app->highscores, HIGHSCORE_FILE);
    change_state(app, STATE_GAME_OVER);
}

static int navigate_menu(int selected, int count, audio_t* audio) {
    if (input_menu_up()) {
        selected = (selected + count - 1) % count;
        audio_play_ui(audio);
    }
    if (input_menu_down()) {
        selected = (selected + 1) % count;
        audio_play_ui(audio);
    }
    return selected;
}

static void update(app_t* app, float dt) {
    app->state_time += dt;
    if (input_toggle_music()) audio_toggle_music(&app->audio);

    switch (app->state) {
    case STATE_SPLASH:
        if (app->state_time > 0.3f && (input_confirm() || input_back())) {
            audio_play_ui(&app->audio);
            change_state(app, STATE_MENU);
        }
        break;

    case STATE_MENU:
        level_update_background(&app->world.level, &app->world.rng, dt);
        app->menu_selected = navigate_menu(app->menu_selected, MENU_ITEM_COUNT, &app->audio);
        if (input_confirm()) {
            audio_play_ui(&app->audio);
            if (app->menu_selected == 0) start_game(app);
            else app->quit = true;
        } else if (input_back()) {
            app->quit = true;
        }
        break;

    case STATE_PLAYING: {
        if (input_pause()) {
            app->pause_selected = 0;
            change_state(app, STATE_PAUSED);
            break;
        }
        player_input_t input = input_player();
        world_update(&app->world, &input, dt);
        audio_play_events(&app->audio, app->world.events);
        if (app->world.game_over) end_game(app);
        break;
    }

    case STATE_PAUSED:
        app->pause_selected = navigate_menu(app->pause_selected, PAUSE_ITEM_COUNT, &app->audio);
        if (input_pause() || input_back()) {
            change_state(app, STATE_PLAYING);
        } else if (input_confirm()) {
            audio_play_ui(&app->audio);
            change_state(app, app->pause_selected == 0 ? STATE_PLAYING : STATE_MENU);
        }
        break;

    case STATE_GAME_OVER:
        world_update(&app->world, NULL, dt);
        audio_play_events(&app->audio, app->world.events);
        if (app->state_time > 1.5f && input_confirm()) {
            audio_play_ui(&app->audio);
            change_state(app, STATE_MENU);
        }
        break;
    }
}

static void draw(const app_t* app) {
    BeginDrawing();
    ClearBackground(BLACK);

    switch (app->state) {
    case STATE_SPLASH:
        screen_draw_splash(&app->assets, app->state_time);
        break;

    case STATE_MENU:
        screen_draw_menu(&app->assets, &app->world.level, app->menu_selected, &app->highscores, app->state_time);
        break;

    case STATE_PLAYING:
    case STATE_PAUSED:
    case STATE_GAME_OVER: {
        const world_t* world = &app->world;
        render_world(world, &app->assets);
        if (world->get_ready_timer > 0.0f) screen_draw_get_ready(&app->assets, world->time);
        screen_draw_boss_warning(world);

        bool music_on = !app->audio.ready || app->audio.music_on;
        render_hud(world, &app->assets, highscore_get(&app->highscores, 0), music_on);

        if (app->state == STATE_PAUSED) screen_draw_pause(app->pause_selected);
        if (app->state == STATE_GAME_OVER) {
            screen_draw_game_over(&app->assets, world->score, app->new_record_rank, app->state_time);
        }
        break;
    }
    }

    EndDrawing();
}

static void show_fatal_error(const char* message) {
    while (!WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE) && !IsKeyPressed(KEY_ENTER)) {
        BeginDrawing();
        ClearBackground(DARKBLUE);
        DrawText("ERRORE", 40, 40, 40, RED);
        DrawText(message, 40, 110, 20, RAYWHITE);
        DrawText("Premi ESC per uscire", 40, 420, 20, LIGHTGRAY);
        EndDrawing();
    }
}

int main(void) {
#if defined(_MSC_VER) && defined(_DEBUG)
    // Debug con Visual Studio (F5): alla chiusura del gioco la finestra Output
    // elenca ogni malloc rimasta senza free ("Detected memory leaks!")
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    ChangeDirectory(GetApplicationDirectory());

#ifdef NDEBUG
    SetTraceLogLevel(LOG_WARNING);
#endif
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "1945");
    SetExitKey(KEY_NULL);   // ESC apre la pausa invece di chiudere il gioco
    SetTargetFPS(TARGET_FPS);

    app_t app = { 0 };
    app.new_record_rank = -1;

    if (!assets_load(&app.assets)) {
        show_fatal_error("Non trovo le immagini del gioco.\nLa cartella 'assets' deve stare\naccanto a 1945.exe");
        CloseWindow();
        return 1;
    }
    SetWindowIcon(app.assets.icon);

    if (!world_init(&app.world, (unsigned int)time(NULL))) {
        show_fatal_error("Memoria insufficiente.");
        assets_unload(&app.assets);
        CloseWindow();
        return 1;
    }

    audio_init(&app.audio);   // se fallisce si gioca senza audio
    highscore_init(&app.highscores, HIGHSCORE_MAX_ENTRIES);
    highscore_load(&app.highscores, HIGHSCORE_FILE);
    change_state(&app, STATE_SPLASH);

    while (!WindowShouldClose() && !app.quit) {
        float dt = GetFrameTime();
        if (dt > MAX_FRAME_TIME) dt = MAX_FRAME_TIME;

        audio_update(&app.audio);
        update(&app, dt);
        draw(&app);
    }

    highscore_destroy(&app.highscores);
    world_destroy(&app.world);
    audio_shutdown(&app.audio);
    assets_unload(&app.assets);
    CloseWindow();
    return 0;
}

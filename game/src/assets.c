#include "assets.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "aiv_vector.h"

#define ATLAS_WIDTH        1024
#define ATLAS_PADDING         2   // pixel vuoti tra uno sprite e l'altro (evita "sbavature")
#define SOURCE_ATLAS_PATH  "assets/atlas/1945_atlas.png"
#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

typedef struct sprite_file {
    const char* name;
    const char* path;
    int         frames;
} sprite_file_t;

static const sprite_file_t SPRITE_FILES[] = {
    { "player",          "assets/player/myplane_strip3.png",    3 },
    { "player_bullet",   "assets/player/bullet.png",            1 },
    { "explosion_big",   "assets/player/explosion2_strip7.png", 7 },
    { "enemy_1",         "assets/enemy/enemy1_strip3.png",      3 },
    { "enemy_2",         "assets/enemy/enemy2_strip3.png",      3 },
    { "enemy_3",         "assets/enemy/enemy3_strip3.png",      3 },
    { "enemy_4",         "assets/enemy/enemy4_strip3.png",      3 },
    { "enemy_bullet",    "assets/enemy/enemybullet1.png",       1 },
    { "boss_bullet",     "assets/enemy/enemybullet2.png",       1 },
    { "explosion_small", "assets/enemy/explosion1_strip6.png",  6 },
    { "island_1",        "assets/map/island1.png",              1 },
    { "island_2",        "assets/map/island2.png",              1 },
    { "island_3",        "assets/map/island3.png",              1 },
    { "water",           "assets/map/water.png",                1 },
    { "title",           "assets/ui/Title.png",                 1 },
    { "panel",           "assets/ui/bottom.png",                1 },
    { "life",            "assets/ui/life.png",                  1 },
};

typedef struct atlas_cut {
    const char* name;
    Rectangle   rect;
    bool        black_is_transparent;
} atlas_cut_t;

static const atlas_cut_t ATLAS_CUTS[] = {
    { "boss",           { 798.0f,  14.0f,  93.0f,  74.0f }, false },
    { "pow_weapon",     { 237.0f, 239.0f,  28.0f,  27.0f }, false },
    { "pow_energy",     { 237.0f, 271.0f,  28.0f,  28.0f }, false },
    { "logo",           { 102.0f, 576.0f, 278.0f, 141.0f }, false },
    { "text_game_over", { 303.0f, 503.0f,  97.0f,  13.0f }, true  },
    { "text_get_ready", { 302.0f, 537.0f, 100.0f,  13.0f }, true  },
};

typedef struct pending_image {
    const char* name;
    Image       image;
    int         frames;
    int         atlas_x;
    int         atlas_y;
} pending_image_t;

static bool add_pending(aiv_vector_t* pending, const char* name, Image image, int frames) {
    pending_image_t item = { name, image, frames, 0, 0 };
    if (aiv_vector_add(pending, &item)) return true;
    UnloadImage(image);
    return false;
}

static void make_black_transparent(Image* image) {
    // In formato R8G8B8A8 i pixel sono un array di Color {r, g, b, a}:
    // possiamo scorrerli con un normale puntatore.
    Color* pixels = (Color*)image->data;
    int count = image->width * image->height;
    for (int i = 0; i < count; i++) {
        if (pixels[i].r + pixels[i].g + pixels[i].b < 60) pixels[i].a = 0;
    }
}

static int compare_height_desc(const void* a, const void* b) {
    const pending_image_t* first = a;
    const pending_image_t* second = b;
    return second->image.height - first->image.height;
}

// "Shelf packing": riempiamo delle mensole orizzontali da sinistra a destra,
// partendo dalle immagini piu' alte. Semplice e spreca poco spazio.
static int pack(aiv_vector_t* pending) {
    aiv_vector_sort_quick(pending, compare_height_desc);

    int x = 0;
    int y = 0;
    int shelf_height = 0;
    for (size_t i = 0; i < aiv_vector_count(pending); i++) {
        pending_image_t* item = aiv_vector_at(pending, i);
        int width = item->image.width + ATLAS_PADDING;
        int height = item->image.height + ATLAS_PADDING;

        if (x + width > ATLAS_WIDTH) {
            x = 0;
            y += shelf_height;
            shelf_height = 0;
        }
        item->atlas_x = x;
        item->atlas_y = y;
        x += width;
        if (height > shelf_height) shelf_height = height;
    }
    return y + shelf_height;
}

static bool build_atlas(assets_t* assets, aiv_vector_t* pending) {
    int atlas_height = pack(pending);

    Image atlas = GenImageColor(ATLAS_WIDTH, atlas_height, BLANK);
    for (size_t i = 0; i < aiv_vector_count(pending); i++) {
        pending_image_t* item = aiv_vector_at(pending, i);
        ImageDrawImage(&atlas, item->image, item->atlas_x, item->atlas_y, WHITE);
    }

    assets->atlas = LoadTextureFromImage(atlas);
    UnloadImage(atlas);
    if (!IsTextureValid(assets->atlas)) return false;
    SetTextureFilter(assets->atlas, TEXTURE_FILTER_POINT);

    TraceLog(LOG_INFO, "ASSETS: atlas %dx%d con %d sprite", ATLAS_WIDTH, atlas_height, (int)aiv_vector_count(pending));

    for (size_t i = 0; i < aiv_vector_count(pending); i++) {
        pending_image_t* item = aiv_vector_at(pending, i);
        sprite_t* sprite = malloc(sizeof(sprite_t));
        if (!sprite) return false;

        sprite->texture = assets->atlas;
        sprite->frame_count = item->frames;
        sprite->source.x = (float)item->atlas_x;
        sprite->source.y = (float)item->atlas_y;
        sprite->source.width = (float)(item->image.width / item->frames);
        sprite->source.height = (float)item->image.height;

        if (!aiv_dictionary_put_str(&assets->sprites, item->name, sprite)) {
            free(sprite);
            return false;
        }
    }
    return true;
}

bool assets_load(assets_t* assets) {
    memset(assets, 0, sizeof(*assets));
    if (!aiv_dictionary_init(&assets->sprites)) return false;

    aiv_vector_t pending;
    aiv_vector_init(&pending, sizeof(pending_image_t));
    bool ok = true;

    for (size_t i = 0; i < ARRAY_COUNT(SPRITE_FILES); i++) {
        Image image = LoadImage(SPRITE_FILES[i].path);
        if (!IsImageValid(image)) {
            TraceLog(LOG_ERROR, "ASSETS: impossibile caricare %s", SPRITE_FILES[i].path);
            ok = false;
            continue;
        }
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);

        if (strcmp(SPRITE_FILES[i].name, "player") == 0) {
            Rectangle first_frame = { 0.0f, 0.0f, (float)(image.width / SPRITE_FILES[i].frames), (float)image.height };
            assets->icon = ImageFromImage(image, first_frame);
        }

        if (!add_pending(&pending, SPRITE_FILES[i].name, image, SPRITE_FILES[i].frames)) ok = false;
    }

    Image source = LoadImage(SOURCE_ATLAS_PATH);
    if (IsImageValid(source)) {
        ImageFormat(&source, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        for (size_t i = 0; i < ARRAY_COUNT(ATLAS_CUTS); i++) {
            Image piece = ImageFromImage(source, ATLAS_CUTS[i].rect);
            if (ATLAS_CUTS[i].black_is_transparent) make_black_transparent(&piece);
            if (!add_pending(&pending, ATLAS_CUTS[i].name, piece, 1)) ok = false;
        }
        UnloadImage(source);
    } else {
        TraceLog(LOG_ERROR, "ASSETS: impossibile caricare %s", SOURCE_ATLAS_PATH);
        ok = false;
    }

    if (ok) ok = build_atlas(assets, &pending);

    for (size_t i = 0; i < aiv_vector_count(&pending); i++) {
        pending_image_t* item = aiv_vector_at(&pending, i);
        UnloadImage(item->image);
    }
    aiv_vector_destroy(&pending);

    if (!ok) assets_unload(assets);
    return ok;
}

const sprite_t* assets_sprite(const assets_t* assets, const char* name) {
    return aiv_dictionary_get_str(&assets->sprites, name);
}

static void free_sprite(const void* key, size_t key_size, void* value, void* user_data) {
    (void)key;
    (void)key_size;
    (void)user_data;
    free(value);
}

void assets_unload(assets_t* assets) {
    aiv_dictionary_foreach(&assets->sprites, free_sprite, NULL);
    aiv_dictionary_destroy(&assets->sprites);
    if (IsTextureValid(assets->atlas)) UnloadTexture(assets->atlas);
    if (IsImageValid(assets->icon)) UnloadImage(assets->icon);
    memset(assets, 0, sizeof(*assets));
}

Rectangle sprite_frame(const sprite_t* sprite, int frame) {
    Rectangle source = sprite->source;
    if (frame < 0 || frame >= sprite->frame_count) frame = 0;
    source.x += (float)frame * source.width;
    return source;
}

void sprite_draw(const sprite_t* sprite, int frame, Vector2 center, float scale, float rotation, Color tint) {
    if (!sprite) return;

    Rectangle source = sprite_frame(sprite, frame);
    float width = source.width * scale;
    float height = source.height * scale;

    if (rotation == 0.0f) {
        Rectangle dest = { roundf(center.x - width * 0.5f), roundf(center.y - height * 0.5f), width, height };
        Vector2 origin = { 0.0f, 0.0f };
        DrawTexturePro(sprite->texture, source, dest, origin, 0.0f, tint);
    } else {
        Rectangle dest = { center.x, center.y, width, height };
        Vector2 origin = { width * 0.5f, height * 0.5f };
        DrawTexturePro(sprite->texture, source, dest, origin, rotation, tint);
    }
}

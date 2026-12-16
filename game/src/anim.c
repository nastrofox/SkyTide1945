#include "anim.h"

void anim_init(anim_t* anim, int frame_count, float fps, bool loop) {
    anim->frame_count = frame_count > 0 ? frame_count : 1;
    anim->frame_duration = fps > 0.0f ? 1.0f / fps : 1.0f;
    anim->loop = loop;
    anim_reset(anim);
}

void anim_reset(anim_t* anim) {
    anim->timer = 0.0f;
    anim->frame = 0;
    anim->finished = false;
}

void anim_update(anim_t* anim, float dt) {
    if (anim->finished) return;

    anim->timer += dt;
    // while (e non if): con un dt grande possono passare piu' frame insieme
    while (anim->timer >= anim->frame_duration) {
        anim->timer -= anim->frame_duration;
        anim->frame++;

        if (anim->frame >= anim->frame_count) {
            if (anim->loop) {
                anim->frame = 0;
            } else {
                anim->frame = anim->frame_count - 1;
                anim->finished = true;
                return;
            }
        }
    }
}

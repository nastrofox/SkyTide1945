#ifndef ANIM_H
#define ANIM_H

#include <stdbool.h>

typedef struct anim {
    int   frame_count;
    float frame_duration;
    float timer;
    int   frame;
    bool  loop;
    bool  finished;
} anim_t;

void anim_init(anim_t* anim, int frame_count, float fps, bool loop);
void anim_update(anim_t* anim, float dt);
void anim_reset(anim_t* anim);

#endif

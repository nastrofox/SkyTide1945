#define CLOVE_SUITE_NAME AnimTest
#include "clove-unit.h"
#include "anim.h"

CLOVE_TEST(StartsAtFirstFrame) {
    anim_t anim;
    anim_init(&anim, 3, 10.0f, true);
    CLOVE_INT_EQ(0, anim.frame);
    CLOVE_IS_FALSE(anim.finished);
}

CLOVE_TEST(AdvancesOneFramePerFrameDuration) {
    anim_t anim;
    anim_init(&anim, 3, 10.0f, true);

    anim_update(&anim, 0.05f);
    CLOVE_INT_EQ(0, anim.frame);
    anim_update(&anim, 0.06f);
    CLOVE_INT_EQ(1, anim.frame);
}

CLOVE_TEST(LoopingAnimationWrapsAround) {
    anim_t anim;
    anim_init(&anim, 3, 10.0f, true);

    anim_update(&anim, 0.31f);
    CLOVE_INT_EQ(0, anim.frame);
    CLOVE_IS_FALSE(anim.finished);
}

CLOVE_TEST(BigTimeStepSkipsFrames) {
    anim_t anim;
    anim_init(&anim, 6, 10.0f, true);

    anim_update(&anim, 0.25f);
    CLOVE_INT_EQ(2, anim.frame);
}

CLOVE_TEST(NonLoopingAnimationStopsOnLastFrame) {
    anim_t anim;
    anim_init(&anim, 6, 10.0f, false);

    anim_update(&anim, 5.0f);
    CLOVE_INT_EQ(5, anim.frame);
    CLOVE_IS_TRUE(anim.finished);
}

CLOVE_TEST(ResetRestartsAnimation) {
    anim_t anim;
    anim_init(&anim, 6, 10.0f, false);
    anim_update(&anim, 5.0f);

    anim_reset(&anim);
    CLOVE_INT_EQ(0, anim.frame);
    CLOVE_IS_FALSE(anim.finished);
}

#define CLOVE_SUITE_NAME CollisionTest
#include "clove-unit.h"
#include "collision.h"

static Rectangle rect(float x, float y, float w, float h) {
    Rectangle r = { x, y, w, h };
    return r;
}

CLOVE_TEST(OverlappingRectsCollide) {
    CLOVE_IS_TRUE(rect_overlaps(rect(0, 0, 10, 10), rect(5, 5, 10, 10)));
}

CLOVE_TEST(CollisionIsSymmetric) {
    Rectangle a = rect(0, 0, 10, 10);
    Rectangle b = rect(8, -4, 6, 6);
    CLOVE_IS_TRUE(rect_overlaps(a, b));
    CLOVE_IS_TRUE(rect_overlaps(b, a));
}

CLOVE_TEST(SeparatedRectsDoNotCollide) {
    CLOVE_IS_FALSE(rect_overlaps(rect(0, 0, 10, 10), rect(20, 0, 10, 10)));   // a destra
    CLOVE_IS_FALSE(rect_overlaps(rect(0, 0, 10, 10), rect(0, 20, 10, 10)));
    CLOVE_IS_FALSE(rect_overlaps(rect(0, 0, 10, 10), rect(-20, -20, 5, 5)));
}

CLOVE_TEST(TouchingEdgesDoNotCollide) {
    CLOVE_IS_FALSE(rect_overlaps(rect(0, 0, 10, 10), rect(10, 0, 10, 10)));
}

CLOVE_TEST(ContainedRectCollides) {
    CLOVE_IS_TRUE(rect_overlaps(rect(0, 0, 100, 100), rect(40, 40, 5, 5)));
    CLOVE_IS_TRUE(rect_overlaps(rect(40, 40, 5, 5), rect(0, 0, 100, 100)));
}

CLOVE_TEST(RectCenteredIsCenteredOnPoint) {
    Vector2 center = { 100.0f, 50.0f };
    Rectangle r = rect_centered(center, 20.0f, 10.0f);

    CLOVE_FLOAT_EQ(90.0f, r.x);
    CLOVE_FLOAT_EQ(45.0f, r.y);
    CLOVE_FLOAT_EQ(20.0f, r.width);
    CLOVE_FLOAT_EQ(10.0f, r.height);
}

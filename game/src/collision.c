#include "collision.h"

bool rect_overlaps(Rectangle a, Rectangle b) {
    bool overlap_x = a.x < b.x + b.width  && b.x < a.x + a.width;
    bool overlap_y = a.y < b.y + b.height && b.y < a.y + a.height;
    return overlap_x && overlap_y;
}

Rectangle rect_centered(Vector2 center, float width, float height) {
    Rectangle rect = { center.x - width * 0.5f, center.y - height * 0.5f, width, height };
    return rect;
}

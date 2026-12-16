#ifndef COLLISION_H
#define COLLISION_H

#include <stdbool.h>
#include "raylib.h"

bool rect_overlaps(Rectangle a, Rectangle b);

/// @brief Rettangolo di dimensione width x height centrato in center
Rectangle rect_centered(Vector2 center, float width, float height);

#endif

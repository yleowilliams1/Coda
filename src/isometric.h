#pragma once
#include "util/gild_basic.h"
#include <raylib.h>

Vector2 map_tile_to_world(float x, float y, u32 tile_w, u32 tile_h);
void map_world_to_tile(Vector2 world, u32 tile_w, u32 tile_h, s32 *x, s32 *y);

#include <math.h>
#include "util/gild_basic.h"
#include <raylib.h>

Vector2 map_tile_to_world(float x, float y, u32 tile_w, u32 tile_h){
	return (Vector2){(x - y) * (float)tile_w * 0.5f, (x + y) * (float)tile_h * 0.5f};
}

void map_world_to_tile(Vector2 world, u32 tile_w, u32 tile_h, s32 *x, s32 *y){
	float a = world.x / ((float)tile_w * 0.5f); // = x - y
	float b = world.y / ((float)tile_h * 0.5f); // = x + y
	*x = (s32)floorf((a + b) * 0.5f);
	*y = (s32)floorf((b - a) * 0.5f);
}

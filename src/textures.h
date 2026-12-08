#pragma once
#include "raylib.h"
#include "util/gild_basic.h"

#define CHARACTER_TEXTURE_LIST\
	X(IDLE, 0, "data/textures/idle.png")\
	X(WALK,  1, "data/textures/walk.png")
#define MAP_TEXTURE_LIST\
	X(GRASS_TILE,  0, "data/textures/grass_tile.png")\
	X(STONE_TILE,  1, "data/textures/stone_tile.png")\
	X(DIRT_TILE,   2, "data/textures/dirt_tile.png")\
	X(BRICK_WALL_N,  3, "data/textures/brick_wall_n.png")\
	X(BRICK_WALL_NE, 4, "data/textures/brick_wall_ne.png")\
	X(BRICK_WALL_E,  5, "data/textures/brick_wall_e.png")\
	X(BRICK_WALL_SE, 6, "data/textures/brick_wall_se.png")\
	X(BRICK_WALL_S,  7, "data/textures/brick_wall_s.png")\
	X(BRICK_WALL_SW, 8, "data/textures/brick_wall_sw.png")\
	X(BRICK_WALL_W,  9, "data/textures/brick_wall_w.png")\
	X(BRICK_WALL_NW, 10, "data/textures/brick_wall_nw.png")\
	X(BARREL_PROP, 11, "data/textures/barrel.png")\
	X(CEILING,     12, "data/textures/ceiling.png")
enum CharacterTextureId{
	#define X(name, idx, path) CHAR_TEX_##name = idx,
	CHARACTER_TEXTURE_LIST
	#undef X
	CHARACTER_TEXTURE_COUNT
};
enum MapTextureId{
	#define X(name, idx, path) MAP_TEX_##name = idx,
	MAP_TEXTURE_LIST
	#undef X
	MAP_TEXTURE_COUNT
};

void load_textures(void);
void free_textures(void);

const Texture2D *character_texture_get(u32 index);
const Texture2D *map_texture_get(u32 index);

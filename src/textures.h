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
	X(BRICK_WALL,  3, "data/textures/brick_wall.png")\
	X(STONE_WALL,  4, "data/textures/stone_wall.png")\
	X(BARREL_PROP, 5, "data/textures/barrel_prop.png")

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

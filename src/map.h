#pragma once
#include "util/gild_basic.h"
#include <raylib.h>

// Largest tile is this size. this is the size of three tiles on top of each other,

#define TILE_W 64
#define TILE_H 96
// Center of tile from 0,0 (top left)
#define TILE_OFFSET_W 32
// 32 x 2 (first two tiles) + half of the bottom tile 16
#define TILE_OFFSET_H 80

#define MAP_FLAG_COLLIDE  (1u << 0) 
#define MAP_FLAG_OCCUPIED (1u << 1) 

struct MapCharacter{
	u32 prototype;
	u32 instance;
	char *dialogue;
};
struct MapCeiling{
	u32 x, y, w, h;
	u32 sprite;
	u32 sprite_sheet;
};
struct MapTransition {
	u32 x, y;
	u32 target_map_id;
	u32 target_tile_x;
	u32 target_tile_y;
};
struct MapProp{
	u32 x, y;
	u32 sprite;
};
// not serialized
struct DrawItem{
	const Texture2D *t;
	Vector2 top_left_position;
	int index;
};

struct Map{
	u32 w, h;
	u32 map_id;

	u32 *floors;
	
	u8 *flags;
	
	struct MapProp *props;
	u32 prop_count;

	struct MapCharacter *characters;
	u32 character_count;

	struct MapCeiling *ceilings;
	u32 ceiling_count;

	struct MapTransition *transitions;
	u32 transition_count;	
	
	// charcter_count + prop_count;
	struct DrawItem *draw_items;
};
struct Gild_IO;
struct CritterInstanceStore;

bool io_map(struct Gild_IO *io, struct Map *m);
void map_free(struct Map *m);


bool draw_ceiling(struct Map *m, Vector2 player_tile);
bool draw_floor(struct Map *m);
bool draw_ysorted(struct Map *m, struct CritterInstanceStore *s);

// Draws cell `index` of a sprite sheet made of cell_w x cell_h cells.
bool draw_tile(const Texture2D *t, u32 cell_w, u32 cell_h, u32 index, Vector2 top_left_position);

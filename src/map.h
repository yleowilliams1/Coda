#pragma once
#include "util/gild_basic.h"
#include <raylib.h>

#define MAP_REGISTER\
	X(0, "data/maps/test_map.map")
// Two different sizes:
//   TILE_W x TILE_H         one sprite cell in a sheet (floors, walls, props, critters)
//   TILE_ISO_W x TILE_ISO_H the diamond a tile covers on the ground; positions on
//                           the map are spaced by this, not by the cell size.
// A cell is three diamonds tall; the floor diamond is the bottom third.
#define TILE_W 64
#define TILE_H 96
#define TILE_ISO_W 64
#define TILE_ISO_H 32
// Center of tile from 0,0 (top left)
#define TILE_OFFSET_W 32
// 32 x 2 (first two tiles) + half of the bottom tile 16
#define TILE_OFFSET_H 80

#define MAP_FLAG_COLLIDE  (1u << 0) 
#define MAP_FLAG_OCCUPIED (1u << 1) 

// A floor value meaning "no tile here" (nothing is drawn).
#define MAP_TILE_NONE UINT32_MAX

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

	struct MapCeiling *ceilings;
	u32 ceiling_count;

	struct MapTransition *transitions;
	u32 transition_count;	
	
	// Scratch space for draw_ysorted (props + this map's critters); not saved.
	struct DrawItem *draw_items;
	u32 draw_capacity;
};
struct Gild_IO;
struct CritterInstanceStore;

bool io_map(struct Gild_IO *io, struct Map *m);
void map_free(struct Map *m);

// Reads a map file into *out. On failure *out is left untouched and false is
// returned. *out is overwritten without being freed: pass a zeroed map, or one
// you've already map_free'd.
bool map_load(const char *path, struct Map *out);
// Writes *m to path. The old file is only replaced once the new one is fully
// written, so a crash mid-save can't leave a broken map. The folder must exist.
bool map_save(const char *path, const struct Map *m);

// Writes a small test map (map_id 0) to path; see map.c for the layout. It has
// no critters: those come from INSTANCE_LIST in instance.h (Player and Dominic
// start on map 0).
bool map_write_test(const char *path);

void map_update_occupied(struct Map *m, const struct CritterInstanceStore *s);
bool draw_ceiling(struct Map *m, Vector2 player_tile);
bool draw_floor(struct Map *m);
// Draws the map's props and every instance in s whose map_id is m->map_id,
// back to front.
bool draw_ysorted(struct Map *m, struct CritterInstanceStore *s, Camera2D cam);

// Draws cell `index` of a sprite sheet made of cell_w x cell_h cells.
bool draw_tile(const Texture2D *t, u32 cell_w, u32 cell_h, u32 index, Vector2 top_left_position);

const char *map_path_get(u32 map_id);

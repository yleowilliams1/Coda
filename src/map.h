#pragma once
#include "util/gild_basic.h"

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
struct Map{
	u32 w, h;
	u32 map_id;

	u32 *floors;
	u32 *props;

	struct MapCharacter *characters;
	u32 character_count;

	struct MapCeiling *ceilings;
	u32 ceiling_count;

	struct MapTransition *transitions;
	u32 transition_count;	

	u8 *flags;
};

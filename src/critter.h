#pragma once 
#include "stats.h"
#include "inventory.h"
#include "util/gild_math.h"
#include "util/gild_astar.h"
#define DIRECTION_LIST\
	X(Up)\
	X(UpRight)\
	X(Right)\
	X(DownRight)\
	X(Down)\
	X(DownLeft)\
	X(Left)\
	X(UpLeft)
#define ANIMATION_LIST\
	X(Idle)\
	X(Run)
enum CritterDirection{
	#define X(name) name,
	DIRECTION_LIST
	#undef X
	DirCount,
};
enum CritterAnimationType{
	#define X(name) name,
	ANIMATION_LIST
	#undef X
	CritterAnimCount,
};
struct CritterInstance{
	struct Inventory active_inventory;
	struct Stats permanent_stat_mod;

	gild_vf2 offset_from_tile;
	gild_v2_u32 tile;
	
	u32 prototype_index;

	struct Gild_AstarPath path;
	u32 path_cursor;

	s32 current_hp;
	s32 current_ap;
	s32 current_xp;	
	u32 start_level;

	enum CritterAnimationType animation;	
	u16 frame_cursor;
	u8 direction;

};

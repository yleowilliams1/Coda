#pragma once
#include "map.h"
#include "critter.h"
#include "proto.h"

struct CritterInstanceRegister{
	u32 *prototypes;
	u32 instance_count;
};
struct CritterInstance{
	struct Inventory active_inventory;
	struct Stats permanent_stat_mod;

	gild_vf2 offset_from_tile;
	gild_v2_u32 tile;

	u32 prototype_index;
	u32 uid;

	s32 current_hp;
	s32 current_ap;
	s32 current_xp;
	u32 start_level;

	struct Gild_AstarPath path;
	u32 path_cursor;


	u16 animation;
	u16 frame_cursor;
	u8 direction;
};
struct CritterInstanceStore{
	u32 allocated;
	u32 instance_count;
	u32 next_uid;

	struct CritterInstance *instances;
};

struct CritterInstanceStore *load_critter_instance(struct CritterInstanceRegister *reg, u32 *save_file);
void free_store(struct CritterInstanceStore *s);

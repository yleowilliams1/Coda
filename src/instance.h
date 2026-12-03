#pragma once
#include "critter.h"

#define CRITTER_INSTANCES\
	X(Player)\
	X(Angeline)\
	X(GangBoss)\
	X(StoreOwner)\
	X(Dominic)\
	X(Jefferson)\
	X(VisitingLenorel)
enum CritterInstanceType{
	#define X(name) INSTANCE_##name,
	CRITTER_INSTANCES
	#undef X
	CRITTER_INSTANCE_COUNT
};
struct CritterInstance{
	struct Inventory active_inventory;
	struct Stats permanent_stat_mod;

	gild_vf2 offset_from_tile;
	gild_v2_u32 tile;

	u32 prototype_index;
	u32 instance_index;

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
struct CritterInstanceStore{
	struct CritterInstance inst[CRITTER_INSTANCE_COUNT];
};

void free_critter_instance_store(struct CritterInstanceStore *s);

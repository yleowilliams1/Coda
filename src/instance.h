#pragma once
#include "map.h"
#include "critter.h"
#include "proto.h"

#define INSTANCE_LIST\
	X(Player,  CRITTER_Player,  0, 2, 6, NULL)\
	X(Dominic, CRITTER_Dominic, 0, 9, 6, "data/dialogue/dominic.dlg")

enum CritterInstanceId{
	#define X(name, proto, map, x, y, dialogue) INST_##name,
	INSTANCE_LIST
	#undef X
	INSTANCE_COUNT
};

// One register entry: where a critter starts in a new game.
struct CritterInstanceDef{
	u32 prototype;
	u32 map_id;
	u32 x, y;
	const char *dialogue;
};
struct CritterInstance{
	struct Inventory active_inventory;
	struct Stats permanent_stat_mod;

	gild_vf2 offset_from_tile;
	gild_v2_u32 tile;

	u32 prototype_index;
	u32 uid;
	u32 flags;  // bits from enum CritterFlag
	u32 map_id; // which map the critter is on; draw/pathfind only the current map's

	s32 current_hp;
	s32 current_ap;
	s32 current_xp;
	u32 start_level;

	struct Gild_AstarPath path;
	u32 path_cursor;


	u32 target_x, target_y;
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
void update_all_instances(struct CritterInstanceStore *store, struct Map *m);
struct CritterInstanceStore *new_critter_instances(void);
struct CritterInstanceStore *load_critter_instance(u32 save_file);
const struct CritterInstanceDef *critter_instance_def(u32 i);
bool save_critter_instance(struct CritterInstanceStore *store, u32 save_file);
void free_store(struct CritterInstanceStore *s);

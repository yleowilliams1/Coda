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
	u32 flags; // bits from enum CritterFlag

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

// Exactly one source: reg (spawn fresh from prototypes; takes ownership of
// reg->prototypes) or save_file (load data/save/<save_file>.istore).
struct CritterInstanceStore *load_critter_instance(struct CritterInstanceRegister *reg, u32 *save_file);
// Writes data/save/<save_file>.istore. The old save is only replaced once the new
// one has been written completely, so a crash mid-save can't corrupt it.
bool save_critter_instance(struct CritterInstanceStore *store, u32 save_file);
void free_store(struct CritterInstanceStore *s);

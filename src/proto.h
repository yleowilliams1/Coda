#pragma once
#include "util/gild_basic.h"
#include "critter.h"
#include "inventory.h"
// Hardcoded prototypes
#define ITEM_PROTOS\
	X(NoItem,  "")\
	X(Bushel, "data/proto/items/bushel.txt")\
	X(Treyomic, "data/proto/items/the_treyomic.txt")\
	X(Contract, "data/proto/items/contract.txt")\
	X(Jacket, "data/proto/items/jacket.txt")\
	X(Knife, "data/proto/items/knife.txt")
#define CRITTER_PROTOS\
	X(Player, "data/proto/critters/player.txt")\
	X(Angeline, "data/proto/critters/angeline.txt")\
        X(GangBoss, "data/proto/critters/gang_boss.txt")\
        X(StoreOwner, "data/proto/critters/store_owner.txt")\
        X(Dominic, "data/proto/critters/dominic.txt")\
        X(Jefferson, "data/proto/critters/jefferson.txt")\
        X(VisitingLenorel, "data/proto/critters/visiting_lenorel.txt")
enum ItemProtoId{
	#define X(name, path) ITEM_##name,
	ITEM_PROTOS
	#undef X
	ITEM_PROTO_COUNT
};
enum CritterProtoId{
	#define X(name, path) CRITTER_##name,
	CRITTER_PROTOS
	#undef X
	CRITTER_PROTO_COUNT
};
struct ItemPrototype{
	s16 use_health_mod_min;
	s16 use_health_mod_max;
	u16 value;
	u32 ap_cost;
	u8 effective_skill;
	s8 AC;
	s32 max_stack;
	s8 bonus;
	
	char *name;
	char *description;
};
struct ItemStorage{
	struct ItemPrototype *protos;
	u32 proto_count;
};
struct CritterAnimation{
	u32 *frames;
	u32 frame_count;
	u32 sprite_sheet_index;
};
#define CRITTER_ANIM_INDEX(dir, anim) ((u32)(dir) * (u32)CritterAnimCount + (u32)(anim))
struct CritterPrototype{
	struct Inventory inv;
	struct Stats stats;

	// access with anim[CRITTER_ANIM_INDEX(dir, anim)]
	struct CritterAnimation anim[DirCount * CritterAnimCount];

	u32 xp_to_give;
	u32 start_level;
	u32 flag;

	gild_rec_s16 collision;
	u8 starting_direction;
};
struct CritterStorage{
	struct CritterPrototype *protos;
	u32 proto_count;
};

const struct ItemPrototype    *item_proto_get(u32 index);
const struct CritterPrototype *critter_proto_get(u32 index);

void load_protos(void);
void free_protos(void);
bool valid_critter_proto(u32 idx);

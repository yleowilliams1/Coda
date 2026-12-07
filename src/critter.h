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
#define FLAG_LIST\
	X(Dead)\
	X(Hostile)\
	X(Lootable)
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
struct AttackPacket{
	s32 damage;
	bool succeded;
	bool critical;
	u32 raw_roll;
	s32 modifier;
};
struct CritterInstance;
struct AttackPacket use_active_weapon(struct CritterInstance *inst, s32 bonus);
void attack_instance(struct CritterInstance *a, struct CritterInstance *b);

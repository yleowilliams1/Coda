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
// Bit numbers in CritterInstance.flags / CritterPrototype.flag:
// use gild_bit_set(inst->flags, CFLAG_Dead), gild_bit_check(...), etc.
enum CritterFlag{
	#define X(name) CFLAG_##name,
	FLAG_LIST
	#undef X
	CFLAG_COUNT,
};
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
// Spends the active weapon's ap_cost. If inst has less AP than that, nothing
// happens and the returned packet is all zero (succeded == false).
struct AttackPacket use_active_weapon(struct CritterInstance *inst, s32 bonus);
// Does nothing if either side is already dead. Sets CFLAG_Dead on b if its hp drops below 0.
void attack_instance(struct CritterInstance *a, struct CritterInstance *b);
bool critter_is_dead(const struct CritterInstance *inst);

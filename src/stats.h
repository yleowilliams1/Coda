#pragma once
#include "util/gild_basic.h"

#define STAT_LIST\
	X(Beauty)\
	X(Wisdom)\
	X(Power)\
	X(Fortune)\
	X(Agility)\
	X(Education)\
	X(Perception)\
	X(Social)

#define DERIVED_LIST\
	X(Melee)\
	X(Awareness)\
	X(Attraction)\
	X(Luck)\
	X(Science)\
	X(Guns)\
	X(Medicine)\
	X(Persuasion)\
	X(MaxHealth)\
	X(CarryWeight)\
	X(APMod)

enum StatType{
	#define X(name) ST_##name,
	STAT_LIST
	#undef X
	ST_STAT_COUNT
};

// Note: Changed prefix to DT_ to distinguish from Stats
enum DerivedType{
	#define X(name) DT_##name,
	DERIVED_LIST
	#undef X
	DT_DERIVED_COUNT
};

enum SkillDifficulty{
	SKILL_EASY      =  0,
	SKILL_AVERAGE   = -1,
	SKILL_HARD      = -2,
	SKILL_VERY_HARD = -3,
};

struct Stats{
	s32 base[ST_STAT_COUNT];
	s32 derived[DT_DERIVED_COUNT];
};

struct Stats combine_stats(struct Stats a, struct Stats b);
s32 GetBaseStat(const struct Stats* s, enum StatType type);
// The value computed from base stats plus s->derived[type], so derived values set
// in a critter file (e.g. "Melee = 3") and permanent mods act as bonuses.
s32 GetDerivedStatLive(const struct Stats* s, enum DerivedType type);

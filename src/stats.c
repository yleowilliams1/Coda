#include "stats.h"
#include "util/gild_basic.h"

struct Stats combine_stats(struct Stats a, struct Stats b){
	struct Stats s = {0};
	for(int i = 0; i < ST_STAT_COUNT; i++){
		s.base[i] = a.base[i] + b.base[i];
	}
	for(int i = 0; i < DT_DERIVED_COUNT; i++){
		s.derived[i] = a.derived[i] + b.derived[i];
	}
	return s;
}

s32 GetBaseStat(const struct Stats* s, enum StatType type) {
	return s->base[type];
}

static s32 derived_from_base(const struct Stats* s, enum DerivedType type) {
	switch(type) {
		// Innate Skills
		case DT_Melee:      return s->base[ST_Power];
		case DT_Awareness:  return s->base[ST_Wisdom];
		case DT_Attraction: return s->base[ST_Beauty];
		case DT_Luck:       return s->base[ST_Fortune];

		// Earned Skills
		case DT_Science:    return s->base[ST_Education];
		case DT_Guns:       return s->base[ST_Perception];
		case DT_Medicine:   return s->base[ST_Agility];
		case DT_Persuasion: return s->base[ST_Social];

		// Other Derived
		case DT_MaxHealth:  return s->base[ST_Power];
		case DT_CarryWeight: return s->base[ST_Power];
		case DT_APMod:      return -(s->base[ST_Agility] / 4);

		default: return 0; // Should not happen if enums match lists
	}
}

s32 GetDerivedStatLive(const struct Stats* s, enum DerivedType type) {
	if(!s || (u32)type >= DT_DERIVED_COUNT){return 0;}
	return gild_safe_add(derived_from_base(s, type), s->derived[type]);
}

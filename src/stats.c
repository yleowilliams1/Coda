#include "stats.h"
#include "util/gild_basic.h"

s32 GetBaseStat(const struct Stats* s, enum StatType type) {
	return s->base[type];
}

s32 GetDerivedStatLive(const struct Stats* s, enum DerivedType type) {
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

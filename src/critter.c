#include "util/gild_basic.h"
#include "util/gild_rand.h"
#include "critter.h"
#include "instance.h"
#include "proto.h"
#include "inventory.h"
#include "stats.h"

struct AttackPacket use_active_weapon(struct CritterInstance *inst, s32 bonus){
	if(!inst){return (struct AttackPacket){0};}
	const struct CritterPrototype *proto = critter_proto_get(inst->prototype_index);
	const struct ItemPrototype *weapon = item_proto_get(get_active_weapon(&inst->active_inventory));

	if(!proto || !weapon){return (struct AttackPacket){0};}	
	
	inst->current_ap -= weapon->ap_cost;

	u32 roll_a = gild_rng(1, 6);
	u32 roll_b = gild_rng(1, 6);	
	u32 roll_c = gild_rng(1, 6);

	struct AttackPacket pack = {0};
	pack.raw_roll = roll_a + roll_b + roll_c;
	
	pack.modifier = get_skill_mod(&inst->active_inventory, weapon->effective_skill);
	const struct Stats combined_stats = combine_stats(proto->stats, inst->permanent_stat_mod);
	pack.modifier -= GetDerivedStatLive(&combined_stats, weapon->effective_skill) - bonus;
	pack.damage = gild_rng(weapon->use_health_mod_min, weapon->use_health_mod_max);

	if((pack.raw_roll == 3) || (pack.raw_roll == 4) || (pack.raw_roll == 5 && pack.modifier == 15) || (pack.raw_roll == 6 && pack.modifier == 16)){pack.critical = true; pack.succeded = true; return pack;}

	if(pack.raw_roll == 17 || pack.raw_roll == 18){
		pack.succeded = false;
		return pack;
	}

	if((s32)pack.raw_roll <= pack.modifier){
		pack.succeded = true;
	}
	return pack;
}
void attack_instance(struct CritterInstance *a, struct CritterInstance *b){
	if(!a || !b){return;}
	s32 ac = 0;
	for(int i = 0; i < HOTBAR_SIZE; i++){
		const struct ItemPrototype *item = item_proto_get(b->active_inventory.hotbar[i]);
		if(!item){continue;}
		ac += item->AC;
	}
	struct AttackPacket packet = use_active_weapon(a, ac);
	if(packet.succeded){
		if(packet.critical){packet.damage *= 2;}
		b->current_hp -= packet.damage;
	}	
}

#include "inventory.h"
#include "util/gild_basic.h"
#include "util/gild_mem.h"
#include "proto.h"
#include "stats.h"
s32 get_skill_mod(struct Inventory *inv, enum DerivedType type){
	if(!inv){return 0;}
	s32 mod = 0;
	for(u32 i = 0; i < HOTBAR_SIZE; i++){
		const struct ItemPrototype *item = item_proto_get(inv->hotbar[i]);
		if(!item){continue;}
		if(item->effective_skill == type){
			mod += item->bonus;
		}
	}

	return mod;	
}
void add_item(struct Inventory *inv, u32 idx, u32 count){
	if(!inv){return;}
	for(u32 i = 0; i < inv->inv_count; i++){
		if(inv->inv[i].idx == idx){
			inv->inv[i].count += count;
			return;
		}
	}	
	inv->inv = GILD_XREALLOC(inv->inv, (inv->inv_count + 1) * sizeof(struct ItemStack));
	inv->inv[inv->inv_count].idx = idx;
	inv->inv[inv->inv_count].count = count;
	inv->inv_count++;
}
void move_from_hotbar(struct Inventory *inv, u8 hotbar_item, u32 destination){
	if(hotbar_item >= HOTBAR_SIZE){return;}
	if(!inv){return;}
	if(destination >= inv->inv_count){return;}	
	
	if(inv->inv[destination].count != 0){
		inv->inv[destination].count -= 1;
		inv->hotbar[hotbar_item] = inv->inv[destination].idx;
	} else {return;}	
}
u32 get_active_weapon(struct Inventory *inv){
	if(!inv){return 0;}
	u32 active_item = 0;
	s16 hmod = 0;
	for(int i = 0; i < HOTBAR_SIZE; i++){
		const struct ItemPrototype *item = item_proto_get(inv->hotbar[i]);
		if(item->use_health_mod_max >= (s16)hmod){
			active_item = inv->hotbar[i];
			hmod = item->use_health_mod_max;
		}
	}
	return active_item;
}

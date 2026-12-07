#pragma once
#include "util/gild_basic.h"
#include "stats.h"

struct ItemStack{
	u32 idx;
	// 0 is for none
	u32 count;
};
#define HOTBAR_SIZE 8
struct Inventory{
	struct ItemStack *inv;
	u32 inv_count;
	u32 hotbar[HOTBAR_SIZE];
};

void add_item(struct Inventory *inv, u32 idx, u32 count);
u32 get_active_weapon(struct Inventory *inv);
void move_from_hotbar(struct Inventory *inv, u8 hotbar_item, u32 destination);
s32 get_skill_mod(struct Inventory *inv, enum DerivedType type);

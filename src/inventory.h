#pragma once
#include "util/gild_basic.h"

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

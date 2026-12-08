#pragma once
#include "instance.h"

struct TurnQueue{
	u32 *instances;
	u32 combatant_count;

	u32 instance_cursor;
};



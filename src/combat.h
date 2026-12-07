#pragma once
#include "instance.h"

struct TurnQueue{
	enum CritterInstanceType *instances;
	u32 combatant_count;
};

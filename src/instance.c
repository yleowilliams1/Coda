#include <stdlib.h>
#include <string.h>

#include "instance.h"
#include "util/gild_basic.h"
#include "util/gild_log.h"

void free_critter_instance_store(struct CritterInstanceStore *s){
	if(!s){GILD_LOG(GILD_IS_NULL, "Passed NULL store"); return;}
	for(u32 i = 0; i < CRITTER_INSTANCE_COUNT; i++){
		free(s->inst[i].active_inventory.inv);
		free(s->inst[i].path.path);
	}
	memset(s, 0, sizeof(*s));
}

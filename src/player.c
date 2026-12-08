#include <raylib.h>

#include "util/gild_basic.h"
#include "map.h"
#include "player.h"
#include "critter.h"
#include "isometric.h"
#include "instance.h"
#define PLAYER_SPEED   96.0f  // world pixels per second along the ground
#define ANIM_FPS       14.0f
#define BLOCKED_MASK   (MAP_FLAG_COLLIDE | MAP_FLAG_OCCUPIED)

void update_player(struct CritterInstanceStore *inst, struct Map *m, Camera2D cam){
	if(!inst || !m || !m->flags){return;}

	if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
		struct CritterInstance *p = &inst->instances[INST_Player];
		Vector2 world = GetScreenToWorld2D(GetMousePosition(), cam);
		world.y += TILE_ISO_H * 0.5f;
		s32 tx, ty;
		map_world_to_tile(world, TILE_ISO_W, TILE_ISO_H, &tx, &ty);
		set_critter_path(p, m, tx, ty);
	}
}

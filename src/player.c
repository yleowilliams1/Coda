#include <stdlib.h>
#include <raylib.h>

#include "util/gild_basic.h"
#include "map.h"
#include "player.h"
#include "critter.h"
#include "isometric.h"
#include "instance.h"
#include "proto.h"
#include "util/gild_math.h"
#include "util/gild_log.h"
#define PLAYER_SPEED   96.0f  // world pixels per second along the ground
#define ANIM_FPS       14.0f
#define BLOCKED_MASK   (MAP_FLAG_COLLIDE | MAP_FLAG_OCCUPIED)

// How close (in tiles, diagonals count as 1) the player must be to talk to someone
#define INTERACT_RANGE 1

void update_player(struct CritterInstanceStore *inst, struct Map *m, Camera2D cam){
	if(!inst || !m || !m->flags){return;}

	Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), cam);

	// Scan the instance list for whoever the mouse is over (AABB against the prototype's collision rect)
	s32 hovered = -1;
	gild_recf mouse_rec = {.x = mouse.x, .y = mouse.y, .w = 1.0f, .h = 1.0f}; // collide_aabb rejects 0-size rects
	for(u32 i = 0; i < inst->instance_count && i < INSTANCE_COUNT; i++){
		if(i == INST_Player){continue;}
		const struct CritterInstance *c = &inst->instances[i];
		if(c->map_id != m->map_id){continue;}
		const struct CritterPrototype *proto = critter_proto_get(c->prototype_index);
		if(!proto){continue;}

		// Same world position the instance is drawn at; collision is relative to it
		Vector2 pos = map_tile_to_world((float)c->tile.x, (float)c->tile.y, TILE_ISO_W, TILE_ISO_H);
		gild_recf box = {
			.x = pos.x + c->offset_from_tile.x + proto->collision.x,
			.y = pos.y + c->offset_from_tile.y + proto->collision.y,
			.w = proto->collision.w,
			.h = proto->collision.h,
		};
		if(gild_recf_collide_aabb(box, mouse_rec)){hovered = (s32)i; break;}
	}

	if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
		struct CritterInstance *p = &inst->instances[INST_Player];
		if(hovered >= 0){
			// Clicked on someone: only talk if the player is close enough
			const struct CritterInstance *t = &inst->instances[hovered];
			s32 dx = abs((s32)t->tile.x - (s32)p->tile.x);
			s32 dy = abs((s32)t->tile.y - (s32)p->tile.y);
			s32 dist = dx > dy ? dx : dy;

			if(dist <= INTERACT_RANGE){
				const struct CritterInstanceDef *def = critter_instance_def((u32)hovered);
				if(def && def->dialogue){
					GILD_LOG(GILD_INTERACT, "Talking to instance %d (uid %u), dialogue: %s", hovered, t->uid, def->dialogue);
				} else {
					GILD_LOG(GILD_INTERACT, "Instance %d (uid %u) has no dialogue", hovered, t->uid);
				}
			} else {
				GILD_LOG(GILD_INFO, "Instance %d (uid %u) is too far to talk to: %d tiles, range is %d", hovered, t->uid, dist, INTERACT_RANGE);
			}
		} else {
			Vector2 world = mouse;
			world.y += TILE_ISO_H * 0.5f;
			s32 tx, ty;
			map_world_to_tile(world, TILE_ISO_W, TILE_ISO_H, &tx, &ty);
			set_critter_path(p, m, tx, ty);
		}
	}
}

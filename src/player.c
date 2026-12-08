#include <stdlib.h>
#include <math.h>
#include <raylib.h>

#include "util/gild_basic.h"
#include "util/gild_astar.h"
#include "map.h"
#include "player.h"
#include "proto.h"
#include "critter.h"
#include "isometric.h"

#define PLAYER_SPEED   96.0f  // world pixels per second along the ground
#define ANIM_FPS       14.0f
#define BLOCKED_MASK   (MAP_FLAG_COLLIDE | MAP_FLAG_OCCUPIED)

void update_player(struct CritterInstance *p, struct Map *m, Camera2D cam){
	if(!p || !m || !m->flags || p->map_id != m->map_id){return;}
	if(p->tile.x >= m->w || p->tile.y >= m->h){return;}
	float dt = GetFrameTime();

	if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
		Vector2 world = GetScreenToWorld2D(GetMousePosition(), cam);
		world.y += TILE_ISO_H * 0.5f;
		s32 tx, ty;
		map_world_to_tile(world, TILE_ISO_W, TILE_ISO_H, &tx, &ty);
		if(tx >= 0 && ty >= 0 && (u32)tx < m->w && (u32)ty < m->h &&
		   !(m->flags[(u32)ty * m->w + (u32)tx] & MAP_FLAG_COLLIDE)){
			p->target_x = (u32)tx;
			p->target_y = (u32)ty;
		}
	}

	// Our own tile is occupied by us (other critters path around it).
	m->flags[p->tile.y * m->w + p->tile.x] |= MAP_FLAG_OCCUPIED;

	bool at_target = (p->tile.x == p->target_x && p->tile.y == p->target_y);
	bool centred = (p->offset_from_tile.x == 0.0f && p->offset_from_tile.y == 0.0f);

	if(centred && !at_target){
		gild_v2_u32 *next = NULL;
		bool path_ok = p->path.path && p->path.path_length > 0 && p->path_cursor < p->path.path_length &&
		               p->path.path[p->path.path_length - 1].x == p->target_x &&
		               p->path.path[p->path.path_length - 1].y == p->target_y;
		if(path_ok){
			next = &p->path.path[p->path_cursor];
			if(m->flags[next->y * m->w + next->x] & BLOCKED_MASK){path_ok = false;} // something moved in the way
		}
		if(!path_ok){
			// (Re)calculate from where we stand. Path[0] is our own tile, so start at 1.
			free(p->path.path);
			p->path = (struct Gild_AstarPath){0};
			gild_v2_u32 start = {{{p->tile.x, p->tile.y}}};
			gild_v2_u32 goal  = {{{p->target_x, p->target_y}}};
			if(gild_pathfind_mask(m->flags, m->w, m->h, start, goal, BLOCKED_MASK, &p->path) && p->path.path_length > 1){
				p->path_cursor = 1;
				next = &p->path.path[1];
			} else {
				// Unreachable (or the target is occupied): give up instead of retrying every frame.
				p->target_x = p->tile.x;
				p->target_y = p->tile.y;
				next = NULL;
			}
		}
		if(next){
			// Face the step. Screen direction of a grid step (dx, dy) is (dx - dy, dx + dy).
			s32 dx = (s32)next->x - (s32)p->tile.x, dy = (s32)next->y - (s32)p->tile.y;
			s32 sx = dx - dy, sy = dx + dy;
			static const u8 dir_of[3][3] = { // [sy+1][sx+1]
				{UpLeft,   Up,   UpRight},
				{Left,     Down, Right},     // (0,0) can't happen
				{DownLeft, Down, DownRight},
			};
			p->direction = dir_of[(sy > 0) - (sy < 0) + 1][(sx > 0) - (sx < 0) + 1];
			p->animation = Run;
		}
	}

	// --- Slide towards the next tile ----------------------------------------
	// A step that has started always finishes, even if the target changed mid-step
	// (e.g. clicked our own tile): we never stop between two tiles.
	bool moving = p->path.path && p->path_cursor < p->path.path_length && (!centred || !at_target);
	if(moving){
		gild_v2_u32 next = p->path.path[p->path_cursor];
		Vector2 from = map_tile_to_world((float)p->tile.x, (float)p->tile.y, TILE_ISO_W, TILE_ISO_H);
		Vector2 to   = map_tile_to_world((float)next.x, (float)next.y, TILE_ISO_W, TILE_ISO_H);
		Vector2 step = {to.x - from.x, to.y - from.y};
		float len  = sqrtf(step.x * step.x + step.y * step.y);
		float done = sqrtf(p->offset_from_tile.x * p->offset_from_tile.x + p->offset_from_tile.y * p->offset_from_tile.y);
		done += PLAYER_SPEED * dt;
		if(done >= len){
			// Arrived: hand our OCCUPIED mark over to the new tile.
			m->flags[p->tile.y * m->w + p->tile.x] &= (u8)~MAP_FLAG_OCCUPIED;
			p->tile.x = next.x;
			p->tile.y = next.y;
			m->flags[p->tile.y * m->w + p->tile.x] |= MAP_FLAG_OCCUPIED;
			p->offset_from_tile.x = 0.0f;
			p->offset_from_tile.y = 0.0f;
			p->path_cursor++;
		} else {
			p->offset_from_tile.x = step.x / len * done;
			p->offset_from_tile.y = step.y / len * done;
		}
	}

	if(p->tile.x == p->target_x && p->tile.y == p->target_y &&
	   p->offset_from_tile.x == 0.0f && p->offset_from_tile.y == 0.0f){
		p->animation = Idle;
	}

	// --- Animation frame ----------------------------------------------------
	const struct CritterPrototype *proto = critter_proto_get(p->prototype_index);
	if(proto && p->direction < DirCount && p->animation < CritterAnimCount){
		u32 count = proto->anim[CRITTER_ANIM_INDEX(p->direction, p->animation)].frame_count;
		p->frame_cursor = count ? (u16)((u64)(GetTime() * ANIM_FPS) % count) : 0;
	}
}

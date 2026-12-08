#include <math.h>
#include <stdlib.h>
#include <raylib.h>
#include "util/gild_basic.h"
#include "util/gild_rand.h"
#include "util/gild_math.h"
#include "util/gild_astar.h"
#include "critter.h"
#include "map.h"
#include "instance.h"
#include "proto.h"
#include "inventory.h"
#include "stats.h"
#include "isometric.h"
#define PLAYER_SPEED   96.0f  // world pixels per second along the ground
#define ANIM_FPS       14.0f
#define BLOCKED_MASK   (MAP_FLAG_COLLIDE | MAP_FLAG_OCCUPIED)
void set_critter_path(struct CritterInstance *p, struct Map *m, u32 tx, u32 ty){
	if(!p || !m || !m->flags || p->map_id != m->map_id){return;}
	if(tx >= 0 && ty >= 0 && (u32)tx < m->w && (u32)ty < m->h && !(m->flags[(u32)ty * m->w + (u32)tx] & MAP_FLAG_COLLIDE)){
		p->target_x = (u32)tx;
		p->target_y = (u32)ty;
	}	
}
void update_critter(struct CritterInstance *p, struct Map *m){
	if(!p || !m || !m->flags || p->map_id != m->map_id){return;}
	if(p->tile.x >= m->w || p->tile.y >= m->h){return;}
	float dt = GetFrameTime();
	
	// Our own tile is occupied by us (other critters path around it).
	m->flags[p->tile.y * m->w + p->tile.x] |= MAP_FLAG_OCCUPIED;

	bool at_target = (p->tile.x == p->target_x && p->tile.y == p->target_y);
	bool centred = (p->offset_from_tile.x == 0.0f && p->offset_from_tile.y == 0.0f);

	if(!at_target && centred){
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

	const struct CritterPrototype *proto = critter_proto_get(p->prototype_index);
	if(proto && p->direction < DirCount && p->animation < CritterAnimCount){
		u32 count = proto->anim[CRITTER_ANIM_INDEX(p->direction, p->animation)].frame_count;
		p->frame_cursor = count ? (u16)((u64)(GetTime() * ANIM_FPS) % count) : 0;
	}
}
struct AttackPacket use_active_weapon(struct CritterInstance *inst, s32 bonus){
	if(!inst){return (struct AttackPacket){0};}
	const struct CritterPrototype *proto = critter_proto_get(inst->prototype_index);
	const struct ItemPrototype *weapon = item_proto_get(get_active_weapon(&inst->active_inventory));

	if(!proto || !weapon){return (struct AttackPacket){0};}	
	
	// Not enough AP: no attack happens and nothing is spent.
	s32 cost = gild_safe_cast(s32, weapon->ap_cost);
	if(inst->current_ap < cost){return (struct AttackPacket){0};}
	inst->current_ap = gild_safe_sub(inst->current_ap, cost);

	u32 roll_a = gild_rng(1, 6);
	u32 roll_b = gild_rng(1, 6);	
	u32 roll_c = gild_rng(1, 6);

	struct AttackPacket pack = {0};
	pack.raw_roll = roll_a + roll_b + roll_c;
	
	pack.modifier = get_skill_mod(&inst->active_inventory, weapon->effective_skill);
	const struct Stats combined_stats = combine_stats(proto->stats, inst->permanent_stat_mod);
	// Effective skill = weapon bonus + skill - target's armour. Roll 3d6 under it.
	pack.modifier += GetDerivedStatLive(&combined_stats, weapon->effective_skill) - bonus;
	pack.damage = gild_rng(weapon->use_health_mod_min, weapon->use_health_mod_max);

	if((pack.raw_roll == 3) || (pack.raw_roll == 4) || (pack.raw_roll == 5 && pack.modifier >= 15) || (pack.raw_roll == 6 && pack.modifier >= 16)){pack.critical = true; pack.succeded = true; return pack;}

	if(pack.raw_roll == 17 || pack.raw_roll == 18){
		pack.succeded = false;
		return pack;
	}

	if((s32)pack.raw_roll <= pack.modifier){
		pack.succeded = true;
	}
	return pack;
}
bool critter_is_dead(const struct CritterInstance *inst){
	return inst && gild_bit_check(inst->flags, CFLAG_Dead);
}
void attack_instance(struct CritterInstance *a, struct CritterInstance *b){
	if(!a || !b){return;}
	if(critter_is_dead(a) || critter_is_dead(b)){return;}
	s32 ac = 0;
	for(int i = 0; i < HOTBAR_SIZE; i++){
		const struct ItemPrototype *item = item_proto_get(b->active_inventory.hotbar[i]);
		if(!item){continue;}
		ac += item->AC;
	}
	struct AttackPacket packet = use_active_weapon(a, ac);
	if(packet.succeded){
		if(packet.critical){packet.damage *= 2;}
		b->current_hp = gild_safe_sub(b->current_hp, packet.damage);
		if(b->current_hp < 0){gild_bit_set(b->flags, CFLAG_Dead);}
	}	
}

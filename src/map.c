#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <raylib.h>

#include "util/gild_basic.h"
#include "util/gild_io.h"
#include "util/gild_log.h"
#include "util/gild_mem.h"

#include "textures.h"
#include "proto.h"
#include "instance.h"
#include "map.h"
#include "isometric.h"

#define MAP_MAGIC "CODA_MAP"
#define MAP_TILE_NONE UINT32_MAX
#define MAP_DIR "data/maps"
#define MAP_FILE_VERSION 1
#define MAP_MAX_SIDE 2048 
#define MAP_MAX_OBJECTS 65536
#define MAP_MAX_DIALOGUE 1024

static size_t tile_count(u32 w, u32 h);
static bool map_alloc(struct Map *m, u32 w, u32 h);
static bool point_in_ceiling(Vector2 tile, const struct MapCeiling *c);
static int compare_draw(const void *a, const void *b);


bool draw_ysorted(struct Map *m, struct CritterInstanceStore *s){
	if(!m || !s){return false;}
	int n = (int)(m->prop_count + m->character_count);
	if(n == 0){return true;}
	if(!m->draw_items){
		m->draw_items = GILD_XCALLOC(n, sizeof(struct DrawItem));
	}
	if(m->characters){
		for(int i = 0 ; i < (int)m->character_count; i++){
			struct DrawItem *item = &m->draw_items[i];	
			*item = (struct DrawItem){0};
			// The map file can name any instance index; the store may be smaller.
			if(m->characters[i].instance >= s->instance_count){
				GILD_LOG(GILD_OUT_OF_BOUNDS, "Map character %d refers to instance %u, store has %u", i, m->characters[i].instance, s->instance_count);
				continue;
			}
			const struct CritterInstance *instance = &s->instances[m->characters[i].instance];
			const struct CritterPrototype *proto = critter_proto_get(m->characters[i].prototype);
			if(!proto || instance->direction >= DirCount || instance->animation >= CritterAnimCount){continue;}
			const struct CritterAnimation *anim = &proto->anim[CRITTER_ANIM_INDEX(instance->direction, instance->animation)];

			item->t = character_texture_get(anim->sprite_sheet_index);
			Vector2 world = map_tile_to_world(instance->tile.x, instance->tile.y, TILE_W, TILE_H);
			item->top_left_position = (Vector2){
				.x = world.x + instance->offset_from_tile.x,
				.y = world.y + instance->offset_from_tile.y,
			};
			item->index = (instance->frame_cursor < anim->frame_count) ? anim->frames[instance->frame_cursor] : 0;
		}
	}
	if(m->props){
		for(int i = 0; i < (int)m->prop_count; i++){
			struct DrawItem *item = &m->draw_items[i + m->character_count];	
			item->t = map_texture_get(m->props[i].sprite);
			item->top_left_position = map_tile_to_world(m->props[i].x, m->props[i].y, TILE_W, TILE_H);
			item->index = 0; 
		}	
	}

	qsort(m->draw_items, n, sizeof(struct DrawItem), compare_draw);
	for(int i =0 ; i < n; i++){
		struct DrawItem *item = &m->draw_items[i];
		if(!item->t){continue;} // skipped above
		if(!draw_tile(item->t, TILE_W, TILE_H, item->index, item->top_left_position)){return false;}
	}	
	return true;
}
bool draw_floor(struct Map *m){
	if(!m){return false;}
	for(u32 i = 0; i < m->w * m->h; i++){
		if(m->floors[i] == MAP_TILE_NONE){continue;} // empty tile, nothing to draw
		// Integer division for the row: (float)i / w gave fractional rows.
		bool succeed = draw_tile(map_texture_get(m->floors[i]), TILE_W, TILE_H, 0, map_tile_to_world((float)(i % m->w), (float)(i / m->w), TILE_W, TILE_H));
		if(!succeed){return false;}
	}	
	return true;
}
bool draw_ceiling(struct Map *m, Vector2 player_tile){
	if(!m){return false;}
	
	for(int i = 0; i < (int)m->ceiling_count; i++){
		const struct MapCeiling *c = &m->ceilings[i];
		if(point_in_ceiling(player_tile, c)){continue;}	
		// sprite_sheet picks the texture, sprite picks the cell within it.
		const Texture2D *tex = map_texture_get(c->sprite_sheet);
		for(u32 ty = c->y; ty < c->y + c->h; ty++){
			for(u32 tx = c->x; tx < c->x + c->w; tx++){
				Vector2 world_pos = map_tile_to_world((float)tx, (float)ty, TILE_W, TILE_H);
				if (!draw_tile(tex, TILE_W, TILE_H, c->sprite, world_pos)) {
					return false;
				}
			}
		}
	}	
	
	return true;
}
bool draw_tile(const Texture2D *t, u32 cell_w, u32 cell_h, u32 index, Vector2 top_left_position) {
	if(!t || t->id == 0 || cell_w == 0 || cell_h == 0){
		return false;
	}

	u32 cols = (u32)t->width / cell_w;
	u32 rows = (u32)t->height / cell_h;
	if(cols == 0 || rows == 0){
		return false;
	}

	u32 col = index % cols;
	u32 row = index / cols;

	if(row >= rows){
		return false;
	}

	Rectangle source = {
		.x = (float)(col * cell_w),
		.y = (float)(row * cell_h),
		.width = (float)cell_w,
		.height = (float)cell_h
	};
	
	Vector2 final_pos = {top_left_position.x - TILE_OFFSET_W, top_left_position.y - TILE_OFFSET_H};
	DrawTextureRec(*t, source, final_pos, WHITE);
	return true;
}
bool io_map(struct Gild_IO *io, struct Map *m){
	if(!m){return false;}
	u32 ver = MAP_FILE_VERSION;
	if(!gild_io_header(io, MAP_MAGIC, &ver, NULL)){return false;}
	if(ver != MAP_FILE_VERSION){
		GILD_LOG(GILD_VERSION_MISMATCH, "Map file is version %u, expected %u", ver, (u32)MAP_FILE_VERSION);
		io->ok = false;
		return false;
	}

	gild_io_u32(io, &m->map_id);
	gild_io_u32(io, &m->w);
	gild_io_u32(io, &m->h);
	if(!io->ok){return false;}
	if(!io->writing){
		u32 id = m->map_id;
		if(!map_alloc(m, m->w, m->h)){io->ok = false; return false;}
		m->map_id = id;
	}

	size_t c = tile_count(m->w, m->h);
	for(size_t i = 0; i < c && io->ok; i++){gild_io_u32(io, &m->floors[i]);}
	for(size_t i = 0; i < c && io->ok; i++){
		u8 f = m->flags[i] & MAP_FLAG_COLLIDE; // OCCUPIED is runtime state, never saved
		gild_io_u8(io, &f);
		if(!io->writing){m->flags[i] = f & MAP_FLAG_COLLIDE;}
	}


	if(!io_array(io, &m->prop_count, (void **)&m->props, sizeof(*m->props), MAP_MAX_OBJECTS)){return false;}	
	for(u32 i = 0; i < m->prop_count && io->ok; i++){
		struct MapProp *p = &m->props[i];
		gild_io_u32(io, &p->x);
		gild_io_u32(io, &p->y);
		gild_io_u32(io, &p->sprite);
	}

	if(!io_array(io, &m->character_count, (void **)&m->characters, sizeof(*m->characters), MAP_MAX_OBJECTS)){return false;}
	for(u32 i = 0; i < m->character_count && io->ok; i++){
		struct MapCharacter *ch = &m->characters[i];
		gild_io_u32(io, &ch->prototype);
		gild_io_u32(io, &ch->instance);
		gild_io_str(io, &ch->dialogue, MAP_MAX_DIALOGUE);
		if(!io->writing && io->ok && (ch->prototype >= CRITTER_PROTO_COUNT )){
			GILD_LOG(GILD_CORRUPT, "Map character %u has prototype %u / instance %u, out of range", i, ch->prototype, ch->instance);
			io->ok = false;
		}
	}

	if(!io_array(io, &m->ceiling_count, (void **)&m->ceilings, sizeof(*m->ceilings), MAP_MAX_OBJECTS)){return false;}
	for(u32 i = 0; i < m->ceiling_count && io->ok; i++){
		struct MapCeiling *ce = &m->ceilings[i];
		gild_io_u32(io, &ce->x);
		gild_io_u32(io, &ce->y);
		gild_io_u32(io, &ce->w);
		gild_io_u32(io, &ce->h);
		gild_io_u32(io, &ce->sprite);
		gild_io_u32(io, &ce->sprite_sheet);
	}

	if(!io_array(io, &m->transition_count, (void **)&m->transitions, sizeof(*m->transitions), MAP_MAX_OBJECTS)){return false;}
	for(u32 i = 0; i < m->transition_count && io->ok; i++){
		struct MapTransition *t = &m->transitions[i];
		gild_io_u32(io, &t->x);
		gild_io_u32(io, &t->y);
		gild_io_u32(io, &t->target_map_id);
		gild_io_u32(io, &t->target_tile_x);
		gild_io_u32(io, &t->target_tile_y);
	}
	return io->ok;
}
void map_free(struct Map *m){
	if(!m){return;}
	if(m->floors){free(m->floors);}
	if(m->flags){free(m->flags);}
	for(u32 i = 0; i < m->character_count; i++){if(m->characters[i].dialogue){free(m->characters[i].dialogue);}}
	if(m->props){free(m->props);}
	if(m->characters){free(m->characters);}
	if(m->ceilings){free(m->ceilings);}
	if(m->transitions){free(m->transitions);}
	// don't free texture pointers
	if(m->draw_items){free(m->draw_items);}
	memset(m, 0, sizeof(*m));
}
static size_t tile_count(u32 w, u32 h){
	return gild_safe_mult((size_t)w, (size_t)h);
}
static bool map_alloc(struct Map *m, u32 w, u32 h){
	if(!m){GILD_LOG(GILD_IS_NULL, "Passed NULL map"); return false;}
	if(w == 0 || h == 0 || w > MAP_MAX_SIDE || h > MAP_MAX_SIDE){
		GILD_LOG(GILD_INVALID_ARG, "Map size %ux%u is outside 1..%u", w, h, (u32)MAP_MAX_SIDE);
		return false;
	}
	struct Map n = {0};
	size_t c = tile_count(w, h);
	n.w = w;
	n.h = h;
	n.floors = GILD_XMALLOC(gild_safe_mult(c, sizeof(u32)));
	n.flags  = GILD_XCALLOC(c, sizeof(u8));
	for(size_t i = 0; i < c; i++){
		n.floors[i] = MAP_TILE_NONE;
	}
	*m = n;
	return true;
}
static bool point_in_ceiling(Vector2 tile, const struct MapCeiling *c) {
	return tile.x >= (float)c->x &&
		tile.x <  (float)(c->x + c->w) &&
		tile.y >= (float)c->y &&
		tile.y <  (float)(c->y + c->h);
}
static int compare_draw(const void *a, const void *b){
	struct DrawItem *x = (struct DrawItem *)a;
	struct DrawItem *y = (struct DrawItem *)b;
	
	float final_y_a = x->top_left_position.y - TILE_OFFSET_H;
	float final_y_b = y->top_left_position.y - TILE_OFFSET_H;

	if(final_y_a < final_y_b){return -1;}
	if(final_y_a > final_y_b){return 1;}
	// qsort isn't stable: break ties on x so equal-depth sprites don't flicker frame to frame.
	if(x->top_left_position.x < y->top_left_position.x){return -1;}
	if(x->top_left_position.x > y->top_left_position.x){return 1;}
	return 0;
}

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
#include "util/gild_math.h"
#include "textures.h"
#include "proto.h"
#include "instance.h"
#include "map.h"
#include "isometric.h"

#define MAP_MAGIC "CODA_MAP"
#define MAP_DIR "data/maps"
#define MAP_FILE_VERSION 3
#define MAP_MAX_SIDE 2048 
#define MAP_MAX_OBJECTS 65536
#define HOVER_RING_RX    (TILE_ISO_W * 0.4f)
#define HOVER_RING_RY    (HOVER_RING_RX * 0.5f)
#define HOVER_RING_COLOR (Color){255, 220, 120, 200}

static size_t tile_count(u32 w, u32 h);
static bool map_alloc(struct Map *m, u32 w, u32 h);
static bool point_in_ceiling(Vector2 tile, const struct MapCeiling *c);
static int compare_draw(const void *a, const void *b);
void map_update_occupied(struct Map *m, const struct CritterInstanceStore *s){
	if(!m || !m->flags || !s){return;}
	size_t c = tile_count(m->w, m->h);
	for(size_t i = 0; i < c; i++){m->flags[i] &= (u8)~MAP_FLAG_OCCUPIED;}
	for(u32 i = 0; i < s->instance_count; i++){
		const struct CritterInstance *inst = &s->instances[i];
		if(inst->map_id != m->map_id || inst->tile.x >= m->w || inst->tile.y >= m->h){continue;}
		m->flags[inst->tile.y * m->w + inst->tile.x] |= MAP_FLAG_OCCUPIED;
	}
}
static const char *const map_paths[] = {
	#define X(id, path) [id] = path,
	MAP_REGISTER
	#undef X
};
#define MAP_PATH_COUNT (sizeof(map_paths) / sizeof(map_paths[0]))

const char *map_path_get(u32 map_id){
	if(map_id >= MAP_PATH_COUNT || !map_paths[map_id]){
		GILD_LOG(GILD_OUT_OF_BOUNDS, "No map registered for id %u", map_id);
		return NULL;
	}
	return map_paths[map_id];
}

bool draw_ysorted(struct Map *m, struct CritterInstanceStore *s, Camera2D cam){
	if(!m || !s){return false;}

	// Same hover test as update_player: AABB of the prototype's collision rect against the mouse.
	Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), cam);
	gild_recf mouse_rec = {.x = mouse.x, .y = mouse.y, .w = 1.0f, .h = 1.0f}; // collide_aabb rejects 0-size rects
	for(u32 i = 0; i < s->instance_count && i < INSTANCE_COUNT; i++){
		if(i == INST_Player){continue;}
		const struct CritterInstance *c = &s->instances[i];
		if(c->map_id != m->map_id){continue;}
		const struct CritterPrototype *proto = critter_proto_get(c->prototype_index);
		if(!proto){continue;}

		Vector2 pos = map_tile_to_world((float)c->tile.x, (float)c->tile.y, TILE_ISO_W, TILE_ISO_H);
		gild_recf box = {
			.x = pos.x + c->offset_from_tile.x + proto->collision.x,
			.y = pos.y + c->offset_from_tile.y + proto->collision.y,
			.w = proto->collision.w,
			.h = proto->collision.h,
		};
		if(gild_recf_collide_aabb(box, mouse_rec)){
			// Drawn before the sprites so it sits on the ground under everything.
			// pos is the centre of the floor diamond, which is where the feet are.
			Vector2 feet = {pos.x + c->offset_from_tile.x, pos.y + c->offset_from_tile.y};
			DrawEllipseLines((int)feet.x, (int)feet.y, HOVER_RING_RX, HOVER_RING_RY, HOVER_RING_COLOR);
			break;
		}
	}

	// Critters move between maps, so the item count can change from frame to frame.
	u32 critters = 0;
	for(u32 i = 0; i < s->instance_count; i++){if(s->instances[i].map_id == m->map_id){critters++;}}
	u32 n = gild_safe_add(m->prop_count, critters);
	if(n == 0){return true;}
	if(n > m->draw_capacity){
		m->draw_items = GILD_XREALLOC(m->draw_items, gild_safe_mult((size_t)n, sizeof(struct DrawItem)));
		m->draw_capacity = n;
	}

	u32 k = 0;
	for(u32 i = 0; i < s->instance_count; i++){
		const struct CritterInstance *instance = &s->instances[i];
		if(instance->map_id != m->map_id){continue;}
		struct DrawItem *item = &m->draw_items[k++];
		*item = (struct DrawItem){0};
		const struct CritterPrototype *proto = critter_proto_get(instance->prototype_index);
		if(!proto || instance->direction >= DirCount || instance->animation >= CritterAnimCount){continue;}
		const struct CritterAnimation *anim = &proto->anim[CRITTER_ANIM_INDEX(instance->direction, instance->animation)];

		item->t = character_texture_get(anim->sprite_sheet_index);
		Vector2 world = map_tile_to_world(instance->tile.x, instance->tile.y, TILE_ISO_W, TILE_ISO_H);
		item->top_left_position = (Vector2){
			.x = world.x + instance->offset_from_tile.x,
			.y = world.y + instance->offset_from_tile.y,
		};
		item->index = (instance->frame_cursor < anim->frame_count) ? anim->frames[instance->frame_cursor] : 0;
	}
	for(u32 i = 0; i < m->prop_count; i++){
		struct DrawItem *item = &m->draw_items[k++];
		item->t = map_texture_get(m->props[i].sprite);
		item->top_left_position = map_tile_to_world(m->props[i].x, m->props[i].y, TILE_ISO_W, TILE_ISO_H);
		item->index = 0;
	}

	qsort(m->draw_items, n, sizeof(struct DrawItem), compare_draw);
	for(u32 i = 0; i < n; i++){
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
		bool succeed = draw_tile(map_texture_get(m->floors[i]), TILE_W, TILE_H, 0, map_tile_to_world((float)(i % m->w), (float)(i / m->w), TILE_ISO_W, TILE_ISO_H));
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
				Vector2 world_pos = map_tile_to_world((float)tx, (float)ty, TILE_ISO_W, TILE_ISO_H);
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
		if(!io->writing && io->ok && (p->x >= m->w || p->y >= m->h)){
			GILD_LOG(GILD_CORRUPT, "Map prop %u at (%u, %u) is outside the %ux%u map", i, p->x, p->y, m->w, m->h);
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
		// u64 so x + w can't wrap around and sneak past the check.
		if(!io->writing && io->ok && ((u64)ce->x + ce->w > m->w || (u64)ce->y + ce->h > m->h)){
			GILD_LOG(GILD_CORRUPT, "Map ceiling %u (%u, %u, %ux%u) goes outside the map", i, ce->x, ce->y, ce->w, ce->h);
			io->ok = false;
		}
	}

	if(!io_array(io, &m->transition_count, (void **)&m->transitions, sizeof(*m->transitions), MAP_MAX_OBJECTS)){return false;}
	for(u32 i = 0; i < m->transition_count && io->ok; i++){
		struct MapTransition *t = &m->transitions[i];
		gild_io_u32(io, &t->x);
		gild_io_u32(io, &t->y);
		gild_io_u32(io, &t->target_map_id);
		gild_io_u32(io, &t->target_tile_x);
		gild_io_u32(io, &t->target_tile_y);
		// target_tile_* is on another map, so it can only be checked when that map loads.
		if(!io->writing && io->ok && (t->x >= m->w || t->y >= m->h)){
			GILD_LOG(GILD_CORRUPT, "Map transition %u at (%u, %u) is outside the map", i, t->x, t->y);
			io->ok = false;
		}
	}
	return io->ok;
}

bool map_load(const char *path, struct Map *out){
	if(!path || !out){GILD_LOG(GILD_IS_NULL, "Passed NULL path or map"); return false;}
	FILE *f = gild_fopen(path, "rb");
	if(!f){GILD_LOG(GILD_NO_FILE, "Can't open map %s", path); return false;}

	// Read into a scratch map so a bad file never leaves *out half-filled.
	struct Map tmp = {0};
	struct Gild_IO io = gild_io_begin(f, false);
	io_map(&io, &tmp);
	bool ok = gild_io_end(&io);
	fclose(f);

	if(!ok){
		GILD_LOG(GILD_READ, "Failed to load map %s", path);
		map_free(&tmp);
		return false;
	}
	*out = tmp;
	return true;
}

bool map_save(const char *path, const struct Map *m){
	if(!path || !m){GILD_LOG(GILD_IS_NULL, "Passed NULL path or map"); return false;}
	if(!m->floors || !m->flags || m->w == 0 || m->h == 0){
		GILD_LOG(GILD_INVALID_STATE, "Map has no tiles, not saving %s", path);
		return false;
	}
	if(!gild_parent_dir_exists(path)){
		GILD_LOG(GILD_NO_FILE, "Folder for %s doesn't exist", path);
		return false;
	}

	size_t len = strlen(path);
	char *tmp_path = GILD_XMALLOC(gild_safe_add(len, (size_t)5));
	memcpy(tmp_path, path, len);
	memcpy(tmp_path + len, ".tmp", 5);

	FILE *f = gild_fopen(tmp_path, "wb");
	if(!f){GILD_LOG(GILD_OPEN, "Can't write %s", tmp_path); free(tmp_path); return false;}

	// io_map takes a non-const map because the same function reads; writing never modifies it.
	struct Gild_IO io = gild_io_begin(f, true);
	io_map(&io, (struct Map *)m);
	bool ok = gild_io_end(&io);
	if(fclose(f) != 0){ok = false;}

	if(ok){
#if defined(_WIN32)
		remove(path); // rename() won't overwrite on Windows
#endif
		if(rename(tmp_path, path) != 0){
			GILD_LOG(GILD_WRITE, "Couldn't move %s to %s", tmp_path, path);
			ok = false;
		}
	}
	if(!ok){
		GILD_LOG(GILD_WRITE, "Failed to save map %s", path);
		remove(tmp_path);
	}
	free(tmp_path);
	return ok;
}

// Test map, 12x12, map_id 0. Each line below is a row (y), each character a tile (x):
//
//    x: 0 1 2 3 4 5 6 7 8 9 0 1
//   y0  . . . . . . . . . . . .      .  grass floor
//   y1  . . . . . . . W W W W .      ,  dirt floor
//   y2  . . , , . . . W : : W .      =  stone path floor
//   y3  . . , , . . . W : : W .      :  stone floor inside the house
//   y4  . . . . . . . W W = W .      W  brick wall prop, blocks movement (see below for which piece)
//   y5  . . . . . . . . . = . .      B  barrel prop, blocks movement
//   y6  = = P = = = = = = D = =      P  where INST_Player starts (instance.h)
//   y7  . . . . . . . . . . . .      D  where INST_Dominic starts (instance.h)
//   y8  . . . B . . . . . . . .
//   ...grass to y11
//
// The house door is the path tile at (9, 4). Stepping on (0, 6) is a
// transition to map 1, tile (11, 6).
//
// The roof (ceiling.png) covers the whole house, walls included: x 7..10, y 1..4.
// It's hidden while the player stands anywhere in that area, doorway included.
//
// Wall pieces are named by screen direction: the house is a diamond on screen,
// N/E/S/W are its top/right/bottom/left corners and NE/SE/SW/NW its straight sides.
//        x7  x8  x9  x10
//   y1   N   NE  NE  E
//   y2   NW          SE
//   y3   NW          SE
//   y4   W   SW door S
bool map_write_test(const char *path){
	enum{W = 12, H = 12};
	struct Map m = {0};
	if(!map_alloc(&m, W, H)){return false;}
	m.map_id = 0;

	for(u32 i = 0; i < W * H; i++){m.floors[i] = MAP_TEX_GRASS_TILE;}
	for(u32 x = 0; x < W; x++){m.floors[6 * W + x] = MAP_TEX_STONE_TILE;}       // road
	m.floors[5 * W + 9] = MAP_TEX_STONE_TILE;                                  // path to the door
	for(u32 y = 2; y <= 3; y++){for(u32 x = 2; x <= 3; x++){m.floors[y * W + x] = MAP_TEX_DIRT_TILE;}}
	for(u32 y = 2; y <= 3; y++){for(u32 x = 8; x <= 9; x++){m.floors[y * W + x] = MAP_TEX_STONE_TILE;}}

	// House walls: the border of x 7..10, y 1..4, minus the door at (9, 4).
	enum{LEFT = 7, RIGHT = 10, TOP = 1, BOTTOM = 4};
	u32 n = 0;
	struct MapProp props[16];
	for(u32 y = TOP; y <= BOTTOM; y++){
		for(u32 x = LEFT; x <= RIGHT; x++){
			// Grid edges of the rectangle. On screen (+x is down-right, +y is down-left):
			// top row = upper-right side, right column = lower-right side,
			// bottom row = lower-left side, left column = upper-left side.
			bool top = (y == TOP), bottom = (y == BOTTOM);
			bool left = (x == LEFT), right = (x == RIGHT);
			if(!(top || bottom || left || right)){continue;} // inside the house
			if(x == 9 && y == BOTTOM){continue;}              // door

			u32 piece;
			if     (top && left)    {piece = MAP_TEX_BRICK_WALL_N;}  // top corner
			else if(top && right)   {piece = MAP_TEX_BRICK_WALL_E;}  // right corner
			else if(bottom && right){piece = MAP_TEX_BRICK_WALL_S;}  // bottom corner
			else if(bottom && left) {piece = MAP_TEX_BRICK_WALL_W;}  // left corner
			else if(top)            {piece = MAP_TEX_BRICK_WALL_NE;} // upper-right side
			else if(right)          {piece = MAP_TEX_BRICK_WALL_SE;} // lower-right side
			else if(bottom)         {piece = MAP_TEX_BRICK_WALL_SW;} // lower-left side
			else                    {piece = MAP_TEX_BRICK_WALL_NW;} // upper-left side
			props[n++] = (struct MapProp){.x = x, .y = y, .sprite = piece};
		}
	}
	m.floors[4 * W + 9] = MAP_TEX_STONE_TILE;
	props[n++] = (struct MapProp){.x = 3, .y = 8, .sprite = MAP_TEX_BARREL_PROP};

	m.prop_count = n;
	m.props = GILD_XCALLOC(n, sizeof(struct MapProp));
	memcpy(m.props, props, n * sizeof(struct MapProp));
	for(u32 i = 0; i < n; i++){m.flags[m.props[i].y * W + m.props[i].x] |= MAP_FLAG_COLLIDE;}

	m.ceiling_count = 1;
	m.ceilings = GILD_XCALLOC(1, sizeof(struct MapCeiling));
	// Roof over the whole house, walls included. sprite_sheet is the texture,
	// sprite the cell in it (ceiling.png has one cell).
	m.ceilings[0] = (struct MapCeiling){.x = LEFT, .y = TOP, .w = RIGHT - LEFT + 1, .h = BOTTOM - TOP + 1,
	                                    .sprite = 0, .sprite_sheet = MAP_TEX_CEILING};

	m.transition_count = 1;
	m.transitions = GILD_XCALLOC(1, sizeof(struct MapTransition));
	m.transitions[0] = (struct MapTransition){.x = 0, .y = 6, .target_map_id = 1, .target_tile_x = 11, .target_tile_y = 6};

	bool ok = map_save(path, &m);
	map_free(&m);
	return ok;
}
void map_free(struct Map *m){
	if(!m){return;}
	if(m->floors){free(m->floors);}
	if(m->flags){free(m->flags);}
	if(m->props){free(m->props);}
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

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "inventory.h"
#include "stats.h"
#include "instance.h"
#include "proto.h"
#include "critter.h"
#include "map.h"
#include "util/gild_io.h"
#include "util/gild_basic.h"
#include "util/gild_log.h"
#include "util/gild_mem.h"
#define SAVE_MAGIC "SAVEEPIC"
#define SAVE_PATH "data/save/"

#define SAVE_VERSION 3
#define SAVE_MAX_INST 65536
#define SAVE_MAX_INV  4096
static bool serialize_store(struct CritterInstanceStore **store_ptr, bool write, u32 save_file);
void update_all_instances(struct CritterInstanceStore *store, struct Map *m){
	if(!store || !store->instances || !m){return;}

	for(u32 i = 0; i < store->instance_count; i++){
		update_critter(&store->instances[i], m);
		map_update_occupied(m, store);
	}
}
void free_instance(struct CritterInstance *i){
	if(!i){return;}
	if(i->active_inventory.inv){free(i->active_inventory.inv);}
	if(i->path.path){free(i->path.path);}
	*i = (struct CritterInstance){0};
}
void free_store(struct CritterInstanceStore *s){
	if(!s){return;}
	for(u32 i = 0; i < s->instance_count; i++){
		free_instance(&s->instances[i]);
	}
	free(s->instances);
	free(s);
}
bool save_critter_instance(struct CritterInstanceStore *store, u32 save_file){
	if(!store){GILD_LOG(GILD_IS_NULL, "Passed NULL store"); return false;}
	return serialize_store(&store, true, save_file);
}
static const struct CritterInstanceDef critter_register[INSTANCE_COUNT] = {
	#define X(name, proto, map, x, y, dialogue) [INST_##name] = {proto, map, x, y, dialogue},
	INSTANCE_LIST
	#undef X
};

const struct CritterInstanceDef *critter_instance_def(u32 i){
	if(i >= INSTANCE_COUNT){GILD_LOG(GILD_OUT_OF_BOUNDS, "Instance %u out of range (count %u)", i, (u32)INSTANCE_COUNT); return NULL;}
	return &critter_register[i];
}

struct CritterInstanceStore *load_critter_instance(u32 save_file){
	struct CritterInstanceStore *store = NULL;
	if(!serialize_store(&store, false, save_file)){free_store(store); return NULL;}
	return store;
}

struct CritterInstanceStore *new_critter_instances(void){
	if(INSTANCE_COUNT == 0){return NULL;}
	struct CritterInstanceStore *store = GILD_XCALLOC(1, sizeof(*store));
	store->instances = GILD_XCALLOC(INSTANCE_COUNT, sizeof(struct CritterInstance));
	store->allocated = INSTANCE_COUNT;
	store->instance_count = INSTANCE_COUNT;
	store->next_uid = 1;

	for(u32 i = 0; i < INSTANCE_COUNT; i++){
		const struct CritterInstanceDef *def = &critter_register[i];
		struct CritterInstance *inst = &store->instances[i];
		const struct CritterPrototype *proto = critter_proto_get(def->prototype);
		if(!proto){
			GILD_LOG(GILD_INVALID_ARG, "Register entry %u has invalid prototype %u", i, def->prototype);
			continue;
		}

		// Deep copy: the instance owns its inventory array and frees/reallocs it,
		// so it must not share the prototype's buffer.
		struct Inventory *inv = &inst->active_inventory;
		memcpy(inv->hotbar, proto->inv.hotbar, sizeof(inv->hotbar));
		inv->inv_count = proto->inv.inv_count;
		inv->inv = NULL;
		if(proto->inv.inv_count > 0){
			inv->inv = GILD_XCALLOC(proto->inv.inv_count, sizeof(struct ItemStack));
			memcpy(inv->inv, proto->inv.inv, gild_safe_mult((size_t)proto->inv.inv_count, sizeof(struct ItemStack)));
		}
		inst->prototype_index = def->prototype;
		inst->uid = store->next_uid++;
		inst->map_id = def->map_id;
		inst->tile.x = def->x;
		inst->tile.y = def->y;

		inst->target_x = def->x;
		inst->target_y = def->y;

		inst->current_hp = GetDerivedStatLive(&proto->stats, DT_MaxHealth);
		inst->start_level = proto->start_level;
		inst->direction = proto->starting_direction;
		inst->flags = proto->flag;
	}
	return store;
}

static void io_stats(struct Gild_IO *io, struct Stats *st) {
	for (u32 i = 0; i < ST_STAT_COUNT; i++) {
		gild_io_s32(io, &st->base[i]);
	}
	for (u32 i = 0; i < DT_DERIVED_COUNT; i++) {
		gild_io_s32(io, &st->derived[i]);
	}
}

static void io_inventory(struct Gild_IO *io, struct Inventory *inv) {
	for (u32 i = 0; i < HOTBAR_SIZE; i++) {
		gild_io_u32(io, &inv->hotbar[i]);
	}

	if (io->writing) {
		u32 count = inv->inv_count;
		gild_io_u32(io, &count);
		for (u32 i = 0; i < count && io->ok; i++) {
			gild_io_u32(io, &inv->inv[i].idx);
			gild_io_u32(io, &inv->inv[i].count);
		}
		return;
	}

	u32 count = 0;
	if (!gild_io_u32(io, &count)) { return; }
	if (count > SAVE_MAX_INV) {
		GILD_LOG(GILD_CORRUPT, "Inventory count %u exceeds limit %u", count, (u32)SAVE_MAX_INV);
		io->ok = false;
		return;
	}

	free(inv->inv);
	inv->inv = NULL;
	inv->inv_count = 0;

	if (count > 0) {
		inv->inv = GILD_XCALLOC(count, sizeof(*inv->inv));
		inv->inv_count = count;
		for (u32 i = 0; i < count && io->ok; i++) {
			gild_io_u32(io, &inv->inv[i].idx);
			gild_io_u32(io, &inv->inv[i].count);
		}
	}
}

static void io_critter_instance(struct Gild_IO *io, struct CritterInstance *inst) {
	io_inventory(io, &inst->active_inventory);
	io_stats(io, &inst->permanent_stat_mod);

	gild_io_f32(io, &inst->offset_from_tile.x);
	gild_io_f32(io, &inst->offset_from_tile.y);
	gild_io_u32(io, &inst->tile.x);
	gild_io_u32(io, &inst->tile.y);

	gild_io_u32(io, &inst->prototype_index);
	gild_io_u32(io, &inst->uid);
	gild_io_u32(io, &inst->flags);
	gild_io_u32(io, &inst->map_id);

	gild_io_s32(io, &inst->current_hp);
	gild_io_s32(io, &inst->current_ap);
	gild_io_s32(io, &inst->current_xp);
	gild_io_u32(io, &inst->start_level);

	/* path is intentionally skipped; path_cursor is serialized */
	gild_io_u32(io, &inst->path_cursor);

	gild_io_u16(io, &inst->animation);
	gild_io_u16(io, &inst->frame_cursor);
	gild_io_u8(io, &inst->direction);

	if(!io->writing && io->ok){
		// The path itself isn't saved, so a cursor into it is meaningless after a load.
		inst->path_cursor = 0;
		// These are used as array indices (prototype table, anim table), so a corrupt
		// save must not get through.
		if(!valid_critter_proto(inst->prototype_index) || inst->direction >= DirCount || inst->animation >= CritterAnimCount){
			GILD_LOG(GILD_CORRUPT, "Instance uid %u has prototype %u / direction %u / animation %u, out of range",
				inst->uid, inst->prototype_index, (u32)inst->direction, (u32)inst->animation);
			io->ok = false;
		}
	}
}

static bool serialize_store(struct CritterInstanceStore **store_ptr, bool write, u32 save_file) {
	char final_path[512];
	char path[520];
	snprintf(final_path, sizeof(final_path), "%s%u%s", SAVE_PATH, save_file, ".istore");
	// Writes go to a temp file that replaces the real one only once complete.
	snprintf(path, sizeof(path), "%s%s", final_path, write ? ".tmp" : "");

	if (write && !gild_parent_dir_exists(path)) {
		GILD_LOG(GILD_NO_FILE, "Save folder %s doesn't exist", SAVE_PATH);
		return false;
	}

	FILE *f = gild_fopen(path, write ? "wb" : "rb");
	if (!f) {
		GILD_LOG(GILD_NO_FILE, "Can't open %s", path);
		return false;
	}

	struct Gild_IO io = gild_io_begin(f, write);
	u32 ver = SAVE_VERSION;
	gild_io_header(&io, SAVE_MAGIC, &ver, NULL);
	if (io.ok && ver != SAVE_VERSION) {
		GILD_LOG(GILD_VERSION_MISMATCH, "%s is version %u, expected %u", path, ver, SAVE_VERSION);
		io.ok = false;
	}

	if (write) {
		if (!store_ptr || !*store_ptr) {
			io.ok = false;
		} else {
			struct CritterInstanceStore *s = *store_ptr;
			u32 count = s->instance_count;
			u32 next_uid = s->next_uid;
			gild_io_u32(&io, &count);
			gild_io_u32(&io, &next_uid);
			for (u32 i = 0; i < count && io.ok; i++) {
				io_critter_instance(&io, &s->instances[i]);
			}
		}
	} else {
		u32 count = 0;
		u32 next_uid = 0;
		gild_io_u32(&io, &count);
		gild_io_u32(&io, &next_uid);

		if (io.ok && count > SAVE_MAX_INST) {
			GILD_LOG(GILD_CORRUPT, "%s has %u instances, limit is %u", path, count, (u32)SAVE_MAX_INST);
			io.ok = false;
		}

		struct CritterInstanceStore *loaded = NULL;
		if (io.ok) {
			loaded = GILD_XCALLOC(1, sizeof(*loaded));
			loaded->next_uid = next_uid;
			loaded->instance_count = count;
			loaded->allocated = count;
			if (count > 0) {
				loaded->instances = GILD_XCALLOC(count, sizeof(*loaded->instances));
				for (u32 i = 0; i < count && io.ok; i++) {
					io_critter_instance(&io, &loaded->instances[i]);
				}
			}
		}

		if (io.ok && store_ptr) {
			if (*store_ptr) {
				free_store(*store_ptr);
			}
			*store_ptr = loaded;
		} else {
			free_store(loaded);
		}
	}

	bool ok = gild_io_end(&io);
	if (fclose(f) != 0) { ok = false; }
	if (write) {
		if (ok) {
#if defined(_WIN32)
			remove(final_path); // rename() won't overwrite on Windows
#endif
			if (rename(path, final_path) != 0) {
				GILD_LOG(GILD_WRITE, "Couldn't move %s to %s", path, final_path);
				ok = false;
			}
		}
		if (!ok) { remove(path); }
	}
	if (!ok) {
		GILD_LOG(write ? GILD_WRITE : GILD_READ, "Failed on %s", path);
	}
	return ok;
}

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "util/gild_basic.h"
#include "util/gild_log.h"
#include "util/gild_io.h"

#include "instance.h"
#include "proto.h"
#include "serialize.h"
#include "critter.h"
#include "inventory.h"
#include "stats.h"

#define SAVE_VERSION 1
#define SAVE_MAGIC "SAVEEPIC"
#define SAVE_PATH "data/save_file/"
#define SAVE_MAX_INV 4096 // stops a corrupt count from allocating gigabytes

static bool save_path(u32 save_id, const char *suffix, char *buf, size_t size);
static void io_f32(struct Gild_IO *io, float *v);
static void io_instance(struct Gild_IO *io, struct CritterInstance *c);

bool serialize_instance_store(struct CritterInstanceStore *s, bool write, u32 save_file){
	if(!s){GILD_LOG(GILD_IS_NULL, "Passed NULL store"); return false;}

	char path[512];
	if(!save_path(save_file, ".sav", path, sizeof(path))){return false;}

	FILE *f = gild_fopen(path, write ? "wb" : "rb");
	if(!f){GILD_LOG(GILD_NO_FILE, "Can't open %s",path); return false;}

	struct Gild_IO io = gild_io_begin(f, write);
	u32 ver = SAVE_VERSION;
	gild_io_header(&io, SAVE_MAGIC, &ver, NULL);
	if(io.ok && ver != SAVE_VERSION){
		GILD_LOG(GILD_VERSION_MISMATCH, "%s is version %u, expected %u", path, ver, SAVE_VERSION);
		io.ok = false;
	}

	for(u32 i = 0; i < CRITTER_INSTANCE_COUNT; i++){
		io_instance(&io, &s->inst[i]);
		s->inst[i].instance_index = i;
	}

	bool ok = gild_io_end(&io);
	if(fclose(f) != 0){ok = false;}
	if(!ok){GILD_LOG(write ? GILD_WRITE : GILD_READ, "Failed on %s", path);}
	return ok;
}

// Fails the io on a read if an index is out of range, so a corrupt or outdated
// save can't make later code index past the prototype arrays.
static void check_index(struct Gild_IO *io, u32 v, u32 count, const char *what){
	if(io->writing || !io->ok || v < count){return;}
	GILD_LOG(GILD_CORRUPT, "Save has %s %u, but there are only %u", what, v, count);
	io->ok = false;
}

static void io_instance(struct Gild_IO *io, struct CritterInstance *c){
	gild_io_u32(io, &c->prototype_index);
	check_index(io, c->prototype_index, CRITTER_PROTO_COUNT, "critter prototype");
	gild_io_u32(io, &c->tile.x);
	gild_io_u32(io, &c->tile.y);
	io_f32(io, &c->offset_from_tile.x);
	io_f32(io, &c->offset_from_tile.y);
	gild_io_s32(io, &c->current_hp);
	gild_io_s32(io, &c->current_ap);
	gild_io_s32(io, &c->current_xp);
	gild_io_u32(io, &c->start_level);
	gild_io_u8 (io, &c->direction);

	for(u32 i = 0; i < ST_STAT_COUNT; i++){gild_io_s32(io, &c->permanent_stat_mod.base[i]);}
	for(u32 i = 0; i < ST_DERIVED_COUNT; i++){gild_io_s32(io, &c->permanent_stat_mod.derived[i]);}

	struct Inventory *inv = &c->active_inventory;
	u32 n = inv->inv_count;
	gild_io_u32(io, &n);
	if(!io->writing && io->ok){
		if(n > SAVE_MAX_INV){io->ok = false; return;}
		free(inv->inv);
		inv->inv = n ? calloc(n, sizeof(*inv->inv)) : NULL;
		inv->inv_count = inv->inv ? n : 0;
		if(n && !inv->inv){io->ok = false; return;}
	}
	for(u32 i = 0; i < n && io->ok; i++){
		gild_io_u32(io, &inv->inv[i].idx);
		check_index(io, inv->inv[i].idx, ITEM_PROTO_COUNT, "item prototype");
		gild_io_u32(io, &inv->inv[i].count);
	}
	for(u32 i = 0; i < HOTBAR_SIZE; i++){
		gild_io_u32(io, &inv->hotbar[i]);
		check_index(io, inv->hotbar[i], ITEM_PROTO_COUNT, "hotbar item");
	}

	if(!io->writing){ // runtime state isn't saved
		if(c->path.path){free(c->path.path); c->path.path = NULL;}
		c->path_cursor  = 0;
		c->animation    = Idle;
		c->frame_cursor = 0;
	}
}

static void io_f32(struct Gild_IO *io, float *v){
	u32 bits;
	memcpy(&bits, v, sizeof(bits));
	gild_io_u32(io, &bits);
	memcpy(v, &bits, sizeof(bits));
}

static bool save_path(u32 save_id, const char *suffix, char *buf, size_t size){
	int n = snprintf(buf, size, "%s%u%s", SAVE_PATH, save_id, suffix);
	if(n < 0 || (size_t)n >= size){GILD_LOG(GILD_TRUNCATED, "Save path too long"); return false;}
	return true;
}

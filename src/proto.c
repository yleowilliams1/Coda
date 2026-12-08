#include <stdlib.h>
#include <string.h>

#include "proto.h"
#include "critter.h"
#include "inventory.h"
#include "stats.h"
#include "util/gild_basic.h"
#include "util/gild_io.h"
#include "util/gild_log.h"
#include "util/gild_mem.h"
#include "util/gild_string.h"
static void item_parser(const struct Gild_ConfigPack *pack, void *ptr);
static void critter_parser(const struct Gild_ConfigPack *pack, void *ptr);

// Item file (one item per file):
//   name        = Rusty Sword
//   description = Better than nothing.
//   value       = 15
//   ac          = 0
//   max_stack   = 1
//   bonus       = 2
//   skill       = Melee
//   heal_min    = 0
//   heal_max    = 0
// Critter file (one critter per file):
//   [critter]
//   sprite_sheet = 3
//   xp_to_give   = 25
//   start_level  = 1
//   direction    = 5              ; enum CritterDirection
//   [stats]
//   Power = 6                     ; STAT_LIST names -> stats.base
//   Melee = 40                    ; DERIVED_LIST names -> stats.derived
//   [inventory]
//   item   = 1 1                  ; <item index> <count>, repeat for more
//   hotbar = 1 0 2                ; item indices, up to HOTBAR_SIZE
//   [anim]
//   Walk.Up = 8 9 10 11           ; <animation>.<direction> = frames
//   [anim_sheet]
//   Walk.Up = 3                   ; <animation>.<direction> = sprite sheet index
static bool critter_load(struct CritterPrototype *critter, const char *path);
static bool item_load(struct ItemPrototype *item, const char *path);

struct CritterPrototype *cprotos = NULL;
struct ItemPrototype *iprotos = NULL;
bool valid_critter_proto(u32 idx){return (idx < CRITTER_PROTO_COUNT);}
void load_protos(void){
	static const char *const item_paths[] = {
		#define X(name, path) path,
		ITEM_PROTOS
		#undef X
	};
	static const char *const critter_paths[] = {
		#define X(name, path) path,
		CRITTER_PROTOS
		#undef X
	};
	iprotos = GILD_XCALLOC(ITEM_PROTO_COUNT, sizeof(struct ItemPrototype));
	cprotos = GILD_XCALLOC(CRITTER_PROTO_COUNT, sizeof(struct CritterPrototype));
	for(u32 i = 1; i < ITEM_PROTO_COUNT; i++){item_load(&iprotos[i], item_paths[i]);}
	for(u32 i = 0; i < CRITTER_PROTO_COUNT; i++){critter_load(&cprotos[i], critter_paths[i]);}
}
const struct ItemPrototype *item_proto_get(u32 index){
	if(!iprotos){GILD_LOG(GILD_INVALID_STATE, "item_proto_get called before load_protos"); return NULL;}
	if(index >= ITEM_PROTO_COUNT){
		GILD_LOG(GILD_OUT_OF_BOUNDS, "Item prototype %u out of range (count %u)", index, (u32)ITEM_PROTO_COUNT);
		return NULL;
	}
	return &iprotos[index];
}
const struct CritterPrototype *critter_proto_get(u32 index){
	if(!cprotos){GILD_LOG(GILD_INVALID_STATE, "critter_proto_get called before load_protos"); return NULL;}
	if(index >= CRITTER_PROTO_COUNT){
		GILD_LOG(GILD_OUT_OF_BOUNDS, "Critter prototype %u out of range (count %u)", index, (u32)CRITTER_PROTO_COUNT);
		return NULL;
	}
	return &cprotos[index];
}
void free_protos(void){
	if(iprotos){
		for(u32 i = 0; i < ITEM_PROTO_COUNT; i++){
			free(iprotos[i].name);
			free(iprotos[i].description);
		}
		free(iprotos);
		iprotos = NULL;
	}
	if(cprotos){
		for(u32 i = 0; i < CRITTER_PROTO_COUNT; i++){
			free(cprotos[i].inv.inv);
			for(u32 a = 0; a < DirCount * CritterAnimCount; a++){free(cprotos[i].anim[a].frames);}
		}
		free(cprotos);
		cprotos = NULL;
	}
}
static bool critter_load(struct CritterPrototype *critter, const char *path){
	return gild_config(critter, path, critter_parser);
}
static bool item_load(struct ItemPrototype *item, const char *path){
	return gild_config(item, path, item_parser);
}
static s64 to_int(const struct Gild_ConfigPack *pack){
	char *end;
	s64 v = (s64)strtoll(pack->value, &end, 10);
	if(end == pack->value || *end != '\0'){
		GILD_LOG(GILD_PARSE, "[%s] %s: \"%s\" is not a number", pack->current_section, pack->key, pack->value);
	}
	return v;
}

static void item_parser(const struct Gild_ConfigPack *pack, void *ptr){
	struct ItemPrototype *item = ptr;
	const char *k = pack->key;

	if     (!strcmp(k, "name"))       {free(item->name);        item->name        = gild_copy_alloc_str(pack->value, strlen(pack->value));}
	else if(!strcmp(k, "description")){free(item->description); item->description = gild_copy_alloc_str(pack->value, strlen(pack->value));}
	else if(!strcmp(k, "value"))      {item->value              = gild_safe_cast(u16, to_int(pack));}
	else if(!strcmp(k, "ac"))         {item->AC                 = gild_safe_cast(s8,  to_int(pack));}
	else if(!strcmp(k, "max_stack"))  {item->max_stack          = gild_safe_cast(s8,  to_int(pack));}
	else if(!strcmp(k, "bonus"))      {item->bonus              = gild_safe_cast(s8,  to_int(pack));}
	else if(!strcmp(k, "heal_min"))   {item->use_health_mod_min = gild_safe_cast(s16, to_int(pack));}
	else if(!strcmp(k, "heal_max"))   {item->use_health_mod_max = gild_safe_cast(s16, to_int(pack));}
	else if(!strcmp(k, "ap_cost")) {item->ap_cost = gild_safe_cast(u32, to_int(pack));}
	else if(!strcmp(k, "skill")){
		static const char *const names[] = {
			#define X(name) #name,
			DERIVED_LIST
			#undef X
		};
		for(u32 i = 0; i < DT_DERIVED_COUNT; i++){
			if(!strcmp(names[i], pack->value)){item->effective_skill = (u8)i; return;}
		}
		GILD_LOG(GILD_PARSE, "Unknown skill \"%s\"", pack->value);
	}
	else {GILD_LOG(GILD_IGNORED, "Unknown item key \"%s\"", k);}
}

// "<animation>.<direction>" -> that critter's animation, or NULL (logged).
static struct CritterAnimation *anim_from_key(struct CritterPrototype *c, const char *k){
	static const char *const anims[] = {
		#define X(name) #name,
		ANIMATION_LIST
		#undef X
	};
	static const char *const dirs[] = {
		#define X(name) #name,
		DIRECTION_LIST
		#undef X
	};
	const char *dot = strchr(k, '.');
	if(!dot){GILD_LOG(GILD_PARSE, "Anim key \"%s\" should be <anim>.<direction>", k); return NULL;}
	u32 a = 0, d = 0;
	while(a < CritterAnimCount && (strncmp(anims[a], k, (size_t)(dot - k)) || anims[a][dot - k])){a++;}
	while(d < DirCount && strcmp(dirs[d], dot + 1)){d++;}
	if(a == CritterAnimCount || d == DirCount){GILD_LOG(GILD_PARSE, "Unknown anim key \"%s\"", k); return NULL;}
	return &c->anim[CRITTER_ANIM_INDEX(d, a)];
}

static void critter_parser(const struct Gild_ConfigPack *pack, void *ptr){
	struct CritterPrototype *c = ptr;
	const char *sec = pack->current_section;
	const char *k = pack->key;

	if(!strcmp(sec, "critter")){
		if(!strcmp(k, "xp_to_give"))  {c->xp_to_give         = gild_safe_cast(u32, to_int(pack));}
		else if(!strcmp(k, "start_level")) {c->start_level        = gild_safe_cast(u32, to_int(pack));}
		else if(!strcmp(k, "direction"))   {c->starting_direction = gild_safe_cast(u8,  to_int(pack)) % DirCount;}
		else if(!strcmp(k, "flag_num")){c->flag = gild_safe_cast(u32, to_int(pack));}
		else {GILD_LOG(GILD_IGNORED, "Unknown critter key \"%s\"", k);}
	}
	else if(!strcmp(sec, "stats")){
		static const char *const base[] = {
			#define X(name) #name,
			STAT_LIST
			#undef X
		};
		static const char *const derived[] = {
			#define X(name) #name,
			DERIVED_LIST
			#undef X
		};
		for(u32 i = 0; i < ST_STAT_COUNT; i++){
			if(!strcmp(base[i], k)){c->stats.base[i] = gild_safe_cast(s32, to_int(pack)); return;}
		}
		for(u32 i = 0; i < ST_DERIVED_COUNT; i++){
			if(!strcmp(derived[i], k)){c->stats.derived[i] = gild_safe_cast(s32, to_int(pack)); return;}
		}
		GILD_LOG(GILD_IGNORED, "Unknown stat \"%s\"", k);
	}
	else if(!strcmp(sec, "inventory")){
		char *p = (char *)pack->value; // strtoll only reads through it
		if(!strcmp(k, "item")){
			struct ItemStack stack;
			stack.idx   = gild_safe_cast(u32, (s64)strtoll(p, &p, 10));
			stack.count = gild_safe_cast(u32, (s64)strtoll(p, &p, 10));
			if(stack.count == 0){stack.count = 1;}
			u32 n = gild_safe_add(c->inv.inv_count, (u32)1);
			c->inv.inv = GILD_XREALLOC(c->inv.inv, gild_safe_mult((size_t)n, sizeof(struct ItemStack)));
			c->inv.inv[c->inv.inv_count] = stack;
			c->inv.inv_count = n;
		}
		else if(!strcmp(k, "hotbar")){
			for(u32 i = 0; i < HOTBAR_SIZE && *p; i++){
				c->inv.hotbar[i] = gild_safe_cast(u32, (s64)strtoll(p, &p, 10));
			}
		}
		else {GILD_LOG(GILD_IGNORED, "Unknown inventory key \"%s\"", k);}
	}
	else if(!strcmp(sec, "anim")){
		struct CritterAnimation *anim = anim_from_key(c, k);
		if(!anim){return;}
		free(anim->frames);
		anim->frames = NULL;
		anim->frame_count = 0;
		char *p = (char *)pack->value;
		char *end;
		for(;;){
			s64 f = (s64)strtoll(p, &end, 10);
			if(end == p){break;}
			p = end;
			u32 n = gild_safe_add(anim->frame_count, (u32)1);
			anim->frames = GILD_XREALLOC(anim->frames, gild_safe_mult((size_t)n, sizeof(u32)));
			anim->frames[anim->frame_count] = gild_safe_cast(u32, f);
			anim->frame_count = n;
		}
	}
	else if(!strcmp(sec, "anim_sheet")){
		struct CritterAnimation *anim = anim_from_key(c, k);
		if(anim){anim->sprite_sheet_index = gild_safe_cast(u32, to_int(pack));}
	}
	else {GILD_LOG(GILD_IGNORED, "Unknown section [%s]", sec);}
}

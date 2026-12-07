#include <stdlib.h>
#include <stdio.h>
#include "util/gild_basic.h"
#include "util/gild_io.h"
#include "util/gild_log.h"
#include "util/gild_mem.h"
#include "dialogue_file.h"

#define DIALOGUE_MAG "DIALOGU"
#define DIALOGUE_VERSION 1
#define MAX_OBJ 4096
#define MAX_STR_LEN 4096

static bool io_u32_list(struct Gild_IO *io, u32 *count, u32 **items);
static bool io_dialogue_string(struct Gild_IO *io, struct DialogueString *s);
static bool io_dialogue_modify(struct Gild_IO *io, struct DialogueModify *m);
static bool io_dialogue_condition(struct Gild_IO *io, struct DialogueCondition *c);
static bool io_dialogue_option(struct Gild_IO *io, struct DialogueOption *o);
static bool io_dialogue_block(struct Gild_IO *io, struct DialogueBlock *b);
static bool io_dialogue(struct Gild_IO *io, struct DialogueFile *f);

void free_dialogue_file(struct DialogueFile *f){
	if(!f){return;}

	for(u32 i = 0; i < f->string_count; i++){
		free(f->str[i].str);
	}
	free(f->str);

	for(u32 i = 0; i < f->block_count; i++){
		free(f->blocks[i].dialogue_options);
		free(f->blocks[i].condition);
		free(f->blocks[i].modifier);
	}
	free(f->blocks);

	for(u32 i = 0; i < f->option_count; i++){
		free(f->options[i].condition);
		free(f->options[i].modifier);
	}
	free(f->options);

	free(f->conditions);
	free(f->modifiers);

	*f = (struct DialogueFile){0};
}

bool write_dialogue_file(const char *path, const struct DialogueFile *f){
	if(!path || !f){return false;}

	FILE *fp = gild_fopen(path, "wb");
	if(!fp){return false;}

	struct Gild_IO io = gild_io_begin(fp, true);
	io_dialogue(&io, (struct DialogueFile *)f);
	bool ok = gild_io_end(&io);

	if(fclose(fp) != 0){ok = false;}
	return ok;
}

bool read_dialogue_file(const char *path, struct DialogueFile *out){
	if(!path || !out){return false;}

	*out = (struct DialogueFile){0};

	FILE *fp = gild_fopen(path, "rb");
	if(!fp){return false;}

	struct Gild_IO io = gild_io_begin(fp, false);
	io_dialogue(&io, out);
	bool ok = gild_io_end(&io);

	if(fclose(fp) != 0){ok = false;}
	if(!ok){free_dialogue_file(out);}
	return ok;
}

static bool io_u32_list(struct Gild_IO *io, u32 *count, u32 **items){
	if(!io_array(io, count, (void **)items, sizeof(u32), MAX_OBJ)){return false;}
	for(u32 i = 0; i < *count; i++){
		gild_io_u32(io, &(*items)[i]);
	}
	return io->ok;
	
}

static bool io_dialogue_string(struct Gild_IO *io, struct DialogueString *s){
	if(io->writing){
		u32 len = s->str ? s->length : 0;
		gild_io_u32(io, &len);
		gild_io_bytes(io, s->str, len);
		return io->ok;
	}

	if(!gild_io_u32(io, &s->length)){return false;}
	if(s->length == 0){
		s->str = NULL;
		return true;
	}
	if(s->length > MAX_STR_LEN){
		GILD_LOG(GILD_CORRUPT, "Dialogue string length %u exceeds limit %u", s->length, (u32)MAX_STR_LEN);
		io->ok = false;
		return false;
	}
	s->str = GILD_XMALLOC(gild_safe_add((size_t)s->length, (size_t)1));
	if(!gild_io_bytes(io, s->str, s->length)){return false;}
	s->str[s->length] = '\0';
	return true;
}

static bool io_dialogue_modify(struct Gild_IO *io, struct DialogueModify *m){
	if(io->writing){
		m->name[VARIABLE_NAME_LENGTH - 1] = '\0';
	}
	gild_io_bytes(io, m->name, VARIABLE_NAME_LENGTH);
	if(!io->writing){
		m->name[VARIABLE_NAME_LENGTH - 1] = '\0';
	}
	gild_io_u32(io, &m->mod_type);
	gild_io_u32(io, &m->arg_value);
	return io->ok;
}

static bool io_dialogue_condition(struct Gild_IO *io, struct DialogueCondition *c){
	if(io->writing){
		c->name[VARIABLE_NAME_LENGTH - 1] = '\0';
	}
	gild_io_bytes(io, c->name, VARIABLE_NAME_LENGTH);
	if(!io->writing){
		c->name[VARIABLE_NAME_LENGTH - 1] = '\0';
	}
	gild_io_u32(io, &c->cond_type);
	gild_io_u32(io, &c->arg_value);
	return io->ok;
}

static bool io_dialogue_option(struct Gild_IO *io, struct DialogueOption *o){
	gild_io_u32(io, &o->string_index);
	gild_io_u32(io, &o->to_block);
	io_u32_list(io, &o->cond_count, &o->condition);
	io_u32_list(io, &o->mod_count, &o->modifier);
	return io->ok;
}

static bool io_dialogue_block(struct Gild_IO *io, struct DialogueBlock *b){
	gild_io_u32(io, &b->string_index);
	io_u32_list(io, &b->option_count, &b->dialogue_options);
	io_u32_list(io, &b->cond_count, &b->condition);
	io_u32_list(io, &b->mod_count, &b->modifier);
	return io->ok;
}

static bool io_dialogue(struct Gild_IO *io, struct DialogueFile *f){
	if(!f){return false;}
	u32 ver = DIALOGUE_VERSION;
	if(!gild_io_header(io, DIALOGUE_MAG, &ver, NULL)){return false;}
	if(ver != DIALOGUE_VERSION){
		GILD_LOG(GILD_VERSION_MISMATCH, "File is version %u, expected %u", ver, (u32)DIALOGUE_VERSION);
		io->ok = false;
		return false;
	}

	if(!io_array(io, &f->string_count, (void **)&f->str, sizeof(*f->str), MAX_OBJ)){return false;}
	if(!io_array(io, &f->block_count, (void **)&f->blocks, sizeof(*f->blocks), MAX_OBJ)){return false;}
	if(!io_array(io, &f->option_count, (void **)&f->options, sizeof(*f->options), MAX_OBJ)){return false;}
	if(!io_array(io, &f->condition_count, (void **)&f->conditions, sizeof(*f->conditions), MAX_OBJ)){return false;}
	if(!io_array(io, &f->modifier_count, (void **)&f->modifiers, sizeof(*f->modifiers), MAX_OBJ)){return false;}

	for(u32 i = 0; i < f->string_count; i++){
		if(!io_dialogue_string(io, &f->str[i])){return false;}
	}
	for(u32 i = 0; i < f->block_count; i++){
		if(!io_dialogue_block(io, &f->blocks[i])){return false;}
	}
	for(u32 i = 0; i < f->option_count; i++){
		if(!io_dialogue_option(io, &f->options[i])){return false;}
	}
	for(u32 i = 0; i < f->condition_count; i++){
		if(!io_dialogue_condition(io, &f->conditions[i])){return false;}
	}
	for(u32 i = 0; i < f->modifier_count; i++){
		if(!io_dialogue_modify(io, &f->modifiers[i])){return false;}
	}

	return io->ok;
}


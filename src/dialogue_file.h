#pragma once
#include <stdbool.h>
#include "util/gild_basic.h"

#define VARIABLE_NAME_LENGTH 6
#define MOD_LIST\
	X(Set)\
	X(Add)\
	X(Minus)\
	X(Mult)\
	X(Div)
#define COND_LIST\
	X(Equal)\
	X(Greater)\
	X(Lesser)\
	X(GreaterEquals)\
	X(LesserEquals)\
	X(Not)
enum ModifyType{
	#define X(name) Mod_##name,
	MOD_LIST
	#undef X
	MOD_COUNT,
};
enum ConditionType{
	#define X(name) Cnd_##name,
	COND_LIST
	#undef X
	CND_COUNT,
};

struct DialogueString{
	char *str;
	u32 length;
};
struct DialogueModify{
	char name[VARIABLE_NAME_LENGTH];
	u32 mod_type;
	u32 arg_value;
};
struct DialogueCondition{
	char name[VARIABLE_NAME_LENGTH];
	u32 cond_type;
	u32 arg_value;
};
struct DialogueOption{
	u32 string_index;
	u32 to_block;
	
	u32 *condition;
	u32 cond_count;
	u32 *modifier;
	u32 mod_count;
};
struct DialogueBlock{
	u32 string_index;
	u32 *dialogue_options;
	u32 option_count;
	
	u32 *condition;
	u32 cond_count;
	u32 *modifier;
	u32 mod_count;
};
struct DialogueFile{
	u32 string_count;
	u32 block_count;
	u32 option_count;
	u32 condition_count;
	u32 modifier_count;


	struct DialogueString *str;
	struct DialogueBlock *blocks;
	struct DialogueOption *options;
	struct DialogueCondition *conditions;
	struct DialogueModify *modifiers;
};

struct Gild_IO;

void free_dialogue_file(struct DialogueFile *f);
bool write_dialogue_file(const char *path, const struct DialogueFile *f);
bool read_dialogue_file(const char *path, struct DialogueFile *out);

#include <raylib.h>
#include "textures.h"
#include "util/gild_log.h"
#include "util/gild_basic.h"

static Texture2D character_textures[CHARACTER_TEXTURE_COUNT];
static Texture2D map_textures[MAP_TEXTURE_COUNT];

static const char *const character_paths[CHARACTER_TEXTURE_COUNT] = {
	#define X(name, idx, path) [idx] = path,
	CHARACTER_TEXTURE_LIST
	#undef X
};
static const char *const map_paths[MAP_TEXTURE_COUNT] = {
	#define X(name, idx, path) [idx] = path,
	MAP_TEXTURE_LIST
	#undef X
};

static void load_list(Texture2D *list, const char *const *paths, u32 count){
	for(u32 i = 0; i < count; i++){
		if(list[i].id != 0){UnloadTexture(list[i]);}
		list[i] = LoadTexture(paths[i]);
		if(list[i].id == 0){GILD_LOG(GILD_NO_FILE, "Failed to load texture %u (%s)", i, paths[i]);}
	}
}

static void free_list(Texture2D *list, u32 count){
	for(u32 i = 0; i < count; i++){
		if(list[i].id != 0){UnloadTexture(list[i]);}
		list[i] = (Texture2D){0};
	}
}

static const Texture2D *get_from(Texture2D *list, u32 count, u32 index, const char *what){
	if(index >= count){
		GILD_LOG(GILD_OUT_OF_BOUNDS, "%s texture %u out of range (count %u)", what, index, count);
		return NULL;
	}
	if(list[index].id == 0){
		GILD_LOG(GILD_INVALID_STATE, "%s texture %u isn't loaded", what, index);
		return NULL;
	}
	return &list[index];
}

void load_textures(void){
	load_list(character_textures, character_paths, CHARACTER_TEXTURE_COUNT);
	load_list(map_textures, map_paths, MAP_TEXTURE_COUNT);
}

void free_textures(void){
	free_list(character_textures, CHARACTER_TEXTURE_COUNT);
	free_list(map_textures, MAP_TEXTURE_COUNT);
}

const Texture2D *character_texture_get(u32 index){
	return get_from(character_textures, CHARACTER_TEXTURE_COUNT, index, "Character");
}

const Texture2D *map_texture_get(u32 index){
	return get_from(map_textures, MAP_TEXTURE_COUNT, index, "Map");
}

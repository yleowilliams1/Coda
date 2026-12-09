#include <raylib.h>
#include "ui/ui_main_menu.h"
#include "ui/ui_player.h"
#include "isometric.h"
#include "camera.h"
#include "game.h"
#include "instance.h"
#include "map.h"
#include "proto.h"
#include "textures.h"
#include "player.h"
#include "util/gild_basic.h"
#include "util/gild_log.h"

static struct Game game = {0};

static bool load_player_map(void){
	u32 map_id = game.store->instances[INST_Player].map_id;
	const char *path = map_path_get(map_id);
	if(!path){return false;}

	struct Map next = {0};
	if(!map_load(path, &next)){
		GILD_LOG(GILD_NO_FILE, "Failed to load map %u (%s)", map_id, path);
		return false;
	}
	map_free(&game.map);
	game.map = next;

	// Mark the tiles critters stand on so pathfinding goes around them
	map_update_occupied(&game.map, game.store);
	return true;
}

static void reset_camera(void){
	const struct CritterInstance *player = &game.store->instances[INST_Player];
	game.camera = (Camera2D){0};
	game.camera.offset = (Vector2){GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f};
	game.camera.target = map_tile_to_world((float)player->tile.x, (float)player->tile.y, TILE_ISO_W, TILE_ISO_H);
	game.camera.zoom   = 1.0f;
}

static bool init_game(const u32 *save_file){
	game.mouse_on_ui = false;

	if(!game.init_statics){
		load_protos();
		load_textures();
		game.init_statics = true;
	}

	struct CritterInstanceStore *store = NULL;
	if(save_file){
		store = load_critter_instance(*save_file);
		if(!store){GILD_LOG(GILD_NO_FILE, "Failed to load save %u, starting a new game", *save_file);}
	}
	if(!store){store = new_critter_instances();}
	if(!store){return false;}

	if(game.store){free_store(game.store);}
	game.store = store;

	if(!load_player_map()){return false;}

	reset_camera();
	return true;
}

bool update_game(void){
	bool keep_running = true;

	BeginDrawing();
	ClearBackground(BLACK);

	switch(game.state){
		case MAIN_MENU: {
			// Eventually the menu returns a save index; for now Play is always a new game.
			enum UiMainMenuResult r = update_ui_main_menu();
			if(r == UI_MAIN_MENU_EXIT){
				keep_running = false;
			} else if(r == UI_MAIN_MENU_PLAY){
				if(init_game(NULL)){
					free_ui_main_menu();
					game.state = PLAY;
				} else {
					GILD_LOG(GILD_INVALID_STATE, "Couldn't start a new game, staying on the main menu");
				}
			}
			break;
		}

		case PLAY: {
			if(!game.store){game.state = MAIN_MENU; break;}
			struct CritterInstance *player = &game.store->instances[INST_Player];

			update_cam(&game.camera);
			update_all_instances(game.store, &game.map);
			if(!game.mouse_on_ui){update_player(game.store, &game.map, game.camera);}

			Vector2 player_tile = {(float)player->tile.x, (float)player->tile.y};
			BeginMode2D(game.camera);
				if(player->map_id == game.map.map_id){
					draw_floor(&game.map);
					draw_ysorted(&game.map, game.store, game.camera);
					draw_ceiling(&game.map, player_tile);
				}
			EndMode2D();

			game.mouse_on_ui = update_ui_player(player);
			break;
		}

		case PAUSE:
			break;

		case DIALOGUE:
			break;
	}

	EndDrawing();
	return keep_running;
}

void free_game(void){
	free_ui_main_menu();
	free_ui_player();

	if(game.store){
		free_store(game.store);
		game.store = NULL;
	}
	map_free(&game.map);
	game.map = (struct Map){0};

	if(game.init_statics){
		free_protos();
		free_textures();
		game.init_statics = false;
	}
}

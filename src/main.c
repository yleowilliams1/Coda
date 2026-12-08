#include <raylib.h>
#include <time.h>
#include "util/gild_basic.h"
#include "util/gild_window.h"
#include "util/gild_rand.h"
#include "map.h"
#include "proto.h"
#include "textures.h"
#include "camera.h"
#include "instance.h"
#include "isometric.h"
#include "player.h"

#define TEST_MAP_PATH "data/maps/test_map.map"

int main(void){
	gild_rng_seed((u64)time(NULL), 0);
	ChangeDirectory(GetApplicationDirectory());
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);

	gild_init_wscaler(DEFAULT_WINDOW_W, DEFAULT_WINDOW_H);
	InitWindow(DEFAULT_WINDOW_W, DEFAULT_WINDOW_H, "Coda");
	load_protos();
	load_textures();

		
	struct Map map = {};
	if(!map_write_test(TEST_MAP_PATH) || !map_load(TEST_MAP_PATH, &map)){
		CloseWindow();
		return 1;
	}

	struct CritterInstanceStore *store = new_critter_instances();
	if(!store){map_free(&map); CloseWindow(); return 1;}
	struct CritterInstance *player = &store->instances[INST_Player];	
	Camera2D camera = {0};
	camera.offset = (Vector2){GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f}; 
	camera.target = map_tile_to_world((float)player->tile.x, (float)player->tile.y, TILE_ISO_W, TILE_ISO_H);
	camera.zoom   = 1.0f;	
	
	while(!WindowShouldClose()){
		if(IsWindowResized()){
			gild_update_wscaler(GetScreenWidth(), GetScreenHeight());
		}
		update_cam(&camera);
		Vector2 player_tile = {(float)player->tile.x, (float)player->tile.y};
		
		update_all_instances(store, &map);
		update_player(store, &map, camera);
		
		BeginDrawing();
			ClearBackground(BLACK);
			BeginMode2D(camera);
				if(player->map_id == map.map_id){  // only draw if the player is on this map
					draw_floor(&map);
					draw_ysorted(&map, store);
					draw_ceiling(&map, player_tile);
				}
			EndMode2D();
		EndDrawing();
	}
	
	free_store(store);
	map_free(&map);
	free_protos();
	free_textures();
	CloseWindow();
	return 0;
}

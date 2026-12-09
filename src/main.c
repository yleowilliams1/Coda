#include <raylib.h>
#include <time.h>
#include "util/gild_basic.h"
#include "util/gild_window.h"
#include "util/gild_rand.h"
#include "game.h"
#include "map.h"
#define TEST_MAP_PATH "data/maps/test_map.map"

int main(void){
	gild_rng_seed((u64)time(NULL), 0);
	ChangeDirectory(GetApplicationDirectory());
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);

	gild_init_wscaler(DEFAULT_WINDOW_W, DEFAULT_WINDOW_H);
	InitWindow(DEFAULT_WINDOW_W, DEFAULT_WINDOW_H, "Coda");
	
	if(!map_write_test(TEST_MAP_PATH)){
		CloseWindow();
		return 1;
	}

	while(!WindowShouldClose()){
		if(IsWindowResized()){
			gild_update_wscaler(GetScreenWidth(), GetScreenHeight());
		}
		if(!update_game()){break;}
	}
	
	free_game();
	CloseWindow();
	return 0;
}

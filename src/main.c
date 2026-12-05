#include <raylib.h>
#include <time.h>
#include "util/gild_basic.h"
#include "util/gild_window.h"
#include "util/gild_rand.h"
#include "proto.h"
#include "textures.h"

int main(void){
	gild_rng_seed((u64)time(NULL), 0);
	ChangeDirectory(GetApplicationDirectory());
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);

	gild_init_wscaler(DEFAULT_WINDOW_W, DEFAULT_WINDOW_H);
	InitWindow(DEFAULT_WINDOW_W, DEFAULT_WINDOW_H, "Coda");
	load_protos();
	load_textures();
	while(!WindowShouldClose()){
		if(IsWindowResized()){
			gild_update_wscaler(GetScreenWidth(), GetScreenHeight());
		}

		BeginDrawing();
		ClearBackground(BLACK);
		EndDrawing();
	}
	free_protos();
	free_textures();
	CloseWindow();
	return 0;
}

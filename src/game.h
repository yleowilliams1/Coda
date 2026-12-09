#pragma once
#include <stdbool.h>
#include <raylib.h>
#include "instance.h"
#include "map.h"

enum GameState{
	MAIN_MENU,
	PLAY,
	PAUSE,
	DIALOGUE,
};

struct Game{
	bool init_statics;
	// Whether the mouse was over the HUD last frame; blocks world clicks this frame.
	bool mouse_on_ui;

	struct CritterInstanceStore *store;
	struct Map map;
	Camera2D camera;

	// only update touches this. It initalizes to MAIN_MENU
	enum GameState state;
};

// Runs one frame. Starts on the main menu; Play there sets up the game.
// Returns false when the game should close.
bool update_game(void);
void free_game(void);

#include <raylib.h>

// raygui's implementation is compiled here and only here.
// Every other file just includes "util/raygui.h".
// raygui has unused parameters/functions that trip -Wextra, so those warnings are silenced for it only.
#define RAYGUI_IMPLEMENTATION
#if defined(__GNUC__) || defined(__clang__)
	#pragma GCC diagnostic push
	#pragma GCC diagnostic ignored "-Wunused-parameter"
	#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "../util/raygui.h"
#if defined(__GNUC__) || defined(__clang__)
	#pragma GCC diagnostic pop
#endif

#include "../util/gild_window.h"
#include "ui_main_menu.h"

// Sizes are in the DEFAULT_WINDOW_W x DEFAULT_WINDOW_H design space.
// GILD_BY_SMALLEST keeps the buttons in proportion on wide or tall windows.
#define MENU_BG_COLOR    (Color){24, 22, 20, 255}
#define MENU_BUTTON_W    240.0f
#define MENU_BUTTON_H    56.0f
#define MENU_BUTTON_GAP  16.0f
#define MENU_TEXT_SIZE   24.0f

enum UiMainMenuResult update_ui_main_menu(void){
	ClearBackground(MENU_BG_COLOR);

	float w   = gild_wscale(MENU_BUTTON_W,   GILD_BY_SMALLEST);
	float h   = gild_wscale(MENU_BUTTON_H,   GILD_BY_SMALLEST);
	float gap = gild_wscale(MENU_BUTTON_GAP, GILD_BY_SMALLEST);

	// Centre the two buttons as one block
	float x = ((float)GetScreenWidth()  - w) * 0.5f;
	float y = ((float)GetScreenHeight() - (h * 2.0f + gap)) * 0.5f;

	int prev_text_size = GuiGetStyle(DEFAULT, TEXT_SIZE);
	GuiSetStyle(DEFAULT, TEXT_SIZE, (int)gild_wscale(MENU_TEXT_SIZE, GILD_BY_SMALLEST));

	enum UiMainMenuResult result = UI_MAIN_MENU_NONE;
	if(GuiButton((Rectangle){x, y, w, h}, "Play")){result = UI_MAIN_MENU_PLAY;}
	if(GuiButton((Rectangle){x, y + h + gap, w, h}, "Exit")){result = UI_MAIN_MENU_EXIT;}

	GuiSetStyle(DEFAULT, TEXT_SIZE, prev_text_size);
	return result;
}

void free_ui_main_menu(void){
	// The menu is only a background colour and buttons, so it loads no textures yet.
	// If a logo or background image is added, give it a static Texture2D here
	// (same pattern as ui_player.c) and unload it in this function.
}

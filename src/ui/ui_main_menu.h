#pragma once

enum UiMainMenuResult{
	UI_MAIN_MENU_NONE,  // nothing pressed this frame
	UI_MAIN_MENU_PLAY,
	UI_MAIN_MENU_EXIT,
};

// Clears the screen to the menu background and draws the Play / Exit buttons.
// Call between BeginDrawing() and EndDrawing(). Layout is designed at
// DEFAULT_WINDOW_W x DEFAULT_WINDOW_H and scaled with gild_wscale.
enum UiMainMenuResult update_ui_main_menu(void);

// Unloads anything the menu loaded. Safe to call more than once.
void free_ui_main_menu(void);

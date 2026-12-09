#pragma once
#include <stdbool.h>

struct CritterInstance;

// Draws the player HUD: HP and AP bars and the 8-slot hotbar.
// Hovering a hotbar slot shows the item's name and description.
// Call between BeginDrawing() and EndDrawing(), after EndMode2D() (screen space).
// Textures load the first time this is called.
// Returns true while the mouse is over the HUD, so the caller can ignore
// clicks into the world that frame.
bool update_ui_player(const struct CritterInstance *player);

// Unloads the HUD textures. Safe to call more than once.
void free_ui_player(void);

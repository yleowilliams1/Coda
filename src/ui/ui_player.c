#include <raylib.h>
#include "../util/raygui.h"

#include "../util/gild_basic.h"
#include "../util/gild_window.h"
#include "../util/gild_log.h"
#include "../instance.h"
#include "../inventory.h"
#include "../proto.h"
#include "../stats.h"


#include "ui_player.h"

#define UI_PLAYER_TEXTURE_LIST\
	X(HOTBAR_SLOT, 0, "data/textures/ui/hotbar_slot.png")

enum UiPlayerTextureId{
	#define X(name, idx, path) UI_PLAYER_TEX_##name = idx,
	UI_PLAYER_TEXTURE_LIST
	#undef X
	UI_PLAYER_TEXTURE_COUNT
};

static Texture2D textures[UI_PLAYER_TEXTURE_COUNT];
static bool textures_loaded = false;

static const char *const texture_paths[UI_PLAYER_TEXTURE_COUNT] = {
	#define X(name, idx, path) [idx] = path,
	UI_PLAYER_TEXTURE_LIST
	#undef X
};

// Every combatant starts a round with 100 AP (design/Doc/System.md)
#define HUD_MAX_AP      100

// Sizes are in the DEFAULT_WINDOW_W x DEFAULT_WINDOW_H design space,
// scaled with GILD_BY_SMALLEST so the slots stay square.
#define HUD_SLOT_SIZE   64.0f
#define HUD_SLOT_GAP    8.0f
#define HUD_MARGIN      16.0f
#define HUD_BAR_W       240.0f
#define HUD_BAR_H       20.0f
#define HUD_BAR_GAP     6.0f
#define HUD_LABEL_W     32.0f   // room for "HP"/"AP" left of the bars
#define HUD_INFO_H      48.0f
#define HUD_TEXT_SIZE   16.0f

#define HUD_HP_COLOR    (Color){178, 46, 46, 255}
#define HUD_AP_COLOR    (Color){196, 160, 52, 255}

static void load_ui_player_textures(void){
	for(u32 i = 0; i < UI_PLAYER_TEXTURE_COUNT; i++){
		textures[i] = LoadTexture(texture_paths[i]);
		// A missing texture isn't fatal: the HUD falls back to raygui panels.
		if(textures[i].id == 0){GILD_LOG(GILD_NO_FILE, "Failed to load UI texture %u (%s)", i, texture_paths[i]);}
	}
	textures_loaded = true;
}

static float hud(float n){
	return gild_wscale(n, GILD_BY_SMALLEST);
}

static void draw_bar(Rectangle r, const char *label, s32 value, s32 max, Color fill){
	if(max < 1){max = 1;}
	float v = (float)(value < 0 ? 0 : value);

	int prev_fill = GuiGetStyle(PROGRESSBAR, BASE_COLOR_PRESSED);
	GuiSetStyle(PROGRESSBAR, BASE_COLOR_PRESSED, ColorToInt(fill));
	GuiProgressBar(r, label, TextFormat("%d/%d", value, max), &v, 0.0f, (float)max);
	GuiSetStyle(PROGRESSBAR, BASE_COLOR_PRESSED, prev_fill);
}

bool update_ui_player(const struct CritterInstance *player){
	if(!player){return false;}
	if(!textures_loaded){load_ui_player_textures();}

	const struct CritterPrototype *proto = critter_proto_get(player->prototype_index);
	if(!proto){return false;}

	float sw = (float)GetScreenWidth();
	float sh = (float)GetScreenHeight();

	float slot    = hud(HUD_SLOT_SIZE);
	float gap     = hud(HUD_SLOT_GAP);
	float margin  = hud(HUD_MARGIN);
	float bar_w   = hud(HUD_BAR_W);
	float bar_h   = hud(HUD_BAR_H);
	float bar_gap = hud(HUD_BAR_GAP);
	float info_h  = hud(HUD_INFO_H);

	// Hotbar centred along the bottom edge, bars stacked above its left side
	float hotbar_w = slot * HOTBAR_SIZE + gap * (HOTBAR_SIZE - 1);
	float hotbar_x = (sw - hotbar_w) * 0.5f;
	float hotbar_y = sh - margin - slot;

	float bars_x   = hotbar_x + hud(HUD_LABEL_W);
	float ap_y     = hotbar_y - bar_gap - bar_h;
	float hp_y     = ap_y - bar_gap - bar_h;

	int prev_text_size = GuiGetStyle(DEFAULT, TEXT_SIZE);
	int prev_label_align = GuiGetStyle(LABEL, TEXT_ALIGNMENT);
	GuiSetStyle(DEFAULT, TEXT_SIZE, (int)hud(HUD_TEXT_SIZE));

	// HP / AP
	const struct Stats stats = combine_stats(proto->stats, player->permanent_stat_mod);
	s32 max_hp = GetDerivedStatLive(&stats, DT_MaxHealth);
	draw_bar((Rectangle){bars_x, hp_y, bar_w, bar_h}, "HP", player->current_hp, max_hp, HUD_HP_COLOR);
	draw_bar((Rectangle){bars_x, ap_y, bar_w, bar_h}, "AP", player->current_ap, HUD_MAX_AP, HUD_AP_COLOR);

	// Hotbar
	Vector2 mouse = GetMousePosition();
	s32 hovered_slot = -1;
	const Texture2D *slot_tex = textures[UI_PLAYER_TEX_HOTBAR_SLOT].id ? &textures[UI_PLAYER_TEX_HOTBAR_SLOT] : NULL;

	for(u32 i = 0; i < HOTBAR_SIZE; i++){
		Rectangle r = {hotbar_x + (float)i * (slot + gap), hotbar_y, slot, slot};
		if(CheckCollisionPointRec(mouse, r)){hovered_slot = (s32)i;}

		if(slot_tex){
			Rectangle src = {0.0f, 0.0f, (float)slot_tex->width, (float)slot_tex->height};
			DrawTexturePro(*slot_tex, src, r, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
		} else {
			GuiPanel(r, NULL);
		}

		// Slot number in the top-left corner
		GuiSetStyle(LABEL, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
		GuiLabel((Rectangle){r.x + gap * 0.5f, r.y, slot, bar_h}, TextFormat("%u", i + 1));

		// Item name centred (raygui adds "..." if it doesn't fit)
		const struct ItemPrototype *item = item_proto_get(player->active_inventory.hotbar[i]);
		if(item && item->name){
			GuiSetStyle(LABEL, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
			GuiLabel(r, item->name);
		}
	}

	// Name and description of the hovered item, above the bars
	if(hovered_slot >= 0){
		const struct ItemPrototype *item = item_proto_get(player->active_inventory.hotbar[hovered_slot]);
		if(item && item->name){
			Rectangle info = {hotbar_x, hp_y - bar_gap - info_h, hotbar_w, info_h};
			GuiPanel(info, NULL);
			GuiSetStyle(LABEL, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
			Rectangle line = {info.x + gap, info.y, info.width - gap * 2.0f, info_h * 0.5f};
			GuiLabel(line, item->name);
			line.y += info_h * 0.5f;
			GuiLabel(line, item->description ? item->description : "");
		}
	}

	GuiSetStyle(LABEL, TEXT_ALIGNMENT, prev_label_align);
	GuiSetStyle(DEFAULT, TEXT_SIZE, prev_text_size);

	// The whole HUD block (bars + hotbar) counts as UI for click blocking
	Rectangle hud_bounds = {hotbar_x, hp_y, hotbar_w, sh - hp_y};
	return CheckCollisionPointRec(mouse, hud_bounds);
}

void free_ui_player(void){
	for(u32 i = 0; i < UI_PLAYER_TEXTURE_COUNT; i++){
		if(textures[i].id != 0){UnloadTexture(textures[i]);}
		textures[i] = (Texture2D){0};
	}
	textures_loaded = false;
}

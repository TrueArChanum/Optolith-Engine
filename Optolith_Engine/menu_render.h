
//  menu_render.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef MENU_RENDER_H
#define MENU_RENDER_H

#include "game_state.h"

// 🔹 Main draw functions for each menu type
void draw_main_menu(GameState* state, int cx, int cy);
void draw_combat_menu(GameState* state, int cx, int cy);
void draw_item_submenu(GameState* state, int cx, int cy);
void draw_magic_submenu(GameState* state, int cx, int cy);
void draw_equip_menu(GameState* state, int cx, int cy);       // defined in equip_menu.c
void draw_armour_equip_menu(GameState* state, int cx, int cy);// defined in armour_menu.c
void draw_vendor_menu(GameState* state, int cx, int cy);      // defined in vendor_menu.c
void draw_shop_menu(GameState* state, int cx, int cy);        // defined in shop_menu.c
void draw_question_menu(GameState* state, int cx, int cy);    // defined in question_menu.c
void draw_dialog_box(GameState* state, const char* text);     // defined in dialog_box.c
void draw_sell_menu(GameState* state, int cx, int cy);        // defined in shop_menu.c
void draw_backpack_menu(GameState* state, int cx, int cy);    // defined in item.c

// 🔹 Shared layout helpers
void draw_diamond_menu(const char* labels[4], int selected_index, int cx, int cy);

void draw_diamond_menu_with_sprites(int sprite_indices[4],
                                    int selected_index,
                                    int cx,
                                    int cy,
                                    SDL_Point positions[4]);

int get_frame(MenuSpriteInfo info, bool is_selected);

#endif // MENU_RENDER_H

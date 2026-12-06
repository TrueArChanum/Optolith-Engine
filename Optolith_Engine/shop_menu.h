
//  shop_menu.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef SHOP_MENU_H
#define SHOP_MENU_H

#include "item.h"

// 🔧 Forward declaration to avoid circular include
typedef struct GameState GameState;

enum {  MAX_SHOP_ITEMS      =  6,
        MAX_SHOP_DISPLAY    = 10   };

// 🔹 Shop UI state
typedef struct {
    Item shop_items[MAX_SHOP_ITEMS];
    int item_count;
    int scroll_offset;
    int selected_index;
    Item* items[32];       // Pointers to active shop items
    bool is_buying;
    bool active;
} ShopMenu;

// 🔹 Selling UI state
typedef struct {
    int selected_index;
    int scroll_offset;
    bool active;
} SellMenu;

// 🔹 Shop lifecycle
void start_shop_menu(GameState* state, bool buying);

//void handle_shop_menu_input(GameState* state, SDL_Keycode key);
void handle_shop_menu_input_im(GameState* state, InputManager* input);

void draw_shop_menu(GameState* state, int cx, int cy);
void reset_vendor_shop_inventory(void);

// 🔹 Sell menu logic
void handle_sell_menu_input_im(GameState* state, InputManager* input);

void draw_sell_menu(GameState* state, int cx, int cy);

#endif // SHOP_MENU_H


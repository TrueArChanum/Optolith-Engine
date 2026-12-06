
//  vendor_menu.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef VENDOR_MENU_H
#define VENDOR_MENU_H

#include "combat_menu.h"  // ✅ For MenuOption and UI interop
#include "GameStateManager.h"

// 🔧 Forward declaration to avoid circular include
typedef struct GameState GameState;

// 🔹 Internal vendor menu actions (used for control flow)
typedef enum {
    OPTION_NONE = -1,
    OPTION_BUY,
    OPTION_DEAL,
    OPTION_SELL,
    OPTION_STOCK  // 🔄 renamed from OPTION_REPAIR
} VendorMenuOption;

// 🔹 Vendor menu UI state
typedef struct {
    VendorMenuOption options[4];  // Diamond layout
    int selected_index;
    bool active;
} VendorMenu;

// 🔹 Vendor menu lifecycle
void start_vendor_menu(GameState* state);

void handle_vendor_menu_input_im(GameState* state, InputManager* input, GameStateManager* manager);
// 🔹 Vendor menu rendering
void draw_vendor_menu(GameState* state, int cx, int cy);

#endif // VENDOR_MENU_H


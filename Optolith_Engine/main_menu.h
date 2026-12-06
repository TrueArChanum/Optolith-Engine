
// main_menu.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include "combat_menu.h"

typedef struct {
    MenuOption options[4];  // Diamond layout
    int selected_index;
    bool active;
} MainMenu;

// 🧽 Menu discard logic
typedef struct {
    bool active;
    int item_index;
} DiscardPrompt;

// 🔹 Lifecycle
void start_main_menu(GameState* state);

void handle_main_menu_input(GameState* state,
                            SDL_Keycode key,
                            GameStateManager* manager);

void draw_main_menu_ui(GameState* state, int cx, int cy);

#endif // MAIN_MENU_H

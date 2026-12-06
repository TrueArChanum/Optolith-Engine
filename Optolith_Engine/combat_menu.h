
//  combat_menu.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef COMBAT_MENU_H
#define COMBAT_MENU_H

#include "types.h"   // For Direction, Unit
#include "rules.h"   // For Waffe
#include "GameStateManager.h"
#include "InputManager.h"

typedef struct GameState GameState;
typedef enum MenuOption MenuOption;
typedef enum MenuState MenuState;

extern MenuOption active_action;

#define SOUND_OPEN "open"
#define SOUND_NAV "nav"
#define SOUND_CONFIRM "confirm"

// 🔹 Submenu State
typedef struct {
    MenuState current_submenu;
    MenuOption options[4];
    int selected_index;
    bool active;

    int selected_spell_index;
    int selected_spell_level;
    bool selecting_spell_level;

} SubMenuState;

// Spritesheet for Buttons
typedef struct {
    int frame1;      // Idle frame
    int frame2;      // Animated frame (when selected)
    int text_frame;  // Optional: extended label sprite (72x24)
} MenuSpriteInfo;

// Special targeting
typedef struct {
    Unit* unit;
    bool isBoss;
    bool isVendor;
    int index;
} TargetResult;

// 🔧 Combat Menu API
void init_combat_menu(GameState* state);
void draw_combat_menu_sdl(GameState* state, int center_x, int center_y);
void draw_target_marker_sdl(GameState* state, bool flash, int px, int py);

void update_target_dir(GameState* state, Direction dir);
Direction get_target_dir(GameState* state);

void handle_menu_input(GameState* state, InputManager* input, GameStateManager* manager);

void reset_zone_input_digits(void);
int get_zone_input_value(void);

TargetResult get_unit_in_direction(GameState* state, int px, int py, Direction dir, Waffe* weapon);

void handle_submenu_input_im(GameState* state, InputManager* input);

void handle_item_submenu_input_im(GameState* state, InputManager* input);

void open_item_submenu(GameState* state);

void handle_magic_submenu_input_im(GameState* state, InputManager* input);

void open_magic_submenu(GameState* state);

Direction get_combined_direction(void);

bool check_direction_match(Unit* unit, int px, int py, Direction dir, Waffe* weapon, Unit** best_match, int* closest_distance);

bool update_menu_selection_int(int* selected_index, int new_index);
bool update_menu_selection_enum(MenuOption* selected_index, MenuOption new_index); // C-style Function overloading
void handle_submenu_navigation_im(int* sel, InputManager* input);

void handle_spell_level_selection_input_im(GameState* state, InputManager* input);

void reset_combat_state(GameState* state);

#endif // COMBAT_MENU_H

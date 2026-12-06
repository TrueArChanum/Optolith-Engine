
//  equip_menu.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef EQUIP_MENU_H
#define EQUIP_MENU_H

#include "rules.h"
#include "item.h"
#include "InputManager.h"

// 🔧 Forward declaration to avoid circular include
struct GameState;
typedef struct GameState GameState;

// 🔹 Equip stages
typedef enum {
    EQUIP_STAGE_WEAPON,
    EQUIP_STAGE_ACCESSORY,
    EQUIP_STAGE_ARMOUR,
    EQUIP_STAGE_DONE
} EquipStage;

// 🔹 Equip menu state
typedef struct {
    EquipStage stage;
    Item* options[4];      // 💠 Diamond layout: [0]=Top, [1]=Left, [2]=Right, [3]=Bottom (always Fist in weapon stage)
    int selected_index;    // Uses hjkl style for navigation
    bool is_active;
} EquipMenu;

// 🔹 Equip menu lifecycle
void start_equip_menu(GameState* state);

void handle_equip_menu_input_im(GameState* state, InputManager* input);

void draw_equip_menu(GameState* state, int cx, int cy);

// 🔹 Equip logic helpers
void equip_item_to_slot(GameState* state, Item* item, EquipStage stage);
void unequip_slot(GameState* state, EquipStage stage);
Item** get_equip_options(GameState* state, EquipStage stage); // fills slots 0–2 from backpack + slot 3 as fallback

#endif // EQUIP_MENU_H

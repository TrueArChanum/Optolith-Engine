
//  armour_menu.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef ARMOUR_MENU_H
#define ARMOUR_MENU_H

#include "item.h"  // Needed for Item struct reference
#include "rules.h" // For Kaempfer and RuestungsElement

struct GameState;
typedef struct GameState GameState;

typedef enum {
    ARMOUR_STAGE_BACKPACK,
    ARMOUR_STAGE_EQUIPPED,
    ARMOUR_STAGE_DONE
} ArmourEquipStage;

// 🛡️ Launch armour equip stage from equip_menu
void start_armour_stage(GameState* state);

// 🔄 Input loop for selecting armour to equip or unequip
void handle_armour_equip_input_im(GameState* state, InputManager* input);

// 🎨 Draws diamond layout with armour items + Fist
void draw_armour_equip_menu(GameState* state, int cx, int cy);

#endif // ARMOUR_MENU_H



//  item.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef ITEM_H
#define ITEM_H

#include "GameStateManager.h"
#include "spell_types.h"
#include "rules.h"  // Required for RuestungsElement
#include "InputManager.h"

enum {  MAX_ITEM_NAME_LEN   = 24,   // TODO way too long! 8 max?
        MAX_BACKPACK_ITEMS  =  4 }; // 💼 Limit backpack to exactly 4 usable slots

struct Waffe;
typedef struct Waffe Waffe;

struct GameState;
typedef struct GameState GameState;

// 🔹 Backpack usage context
typedef enum {
    ITEM_MODE_NONE,
    ITEM_MODE_USE,
    ITEM_MODE_EQUIP,
    ITEM_MODE_DISCARD,
    ITEM_MODE_GIVE
} ItemUsageMode;

// 🔹 General item category
typedef enum {
    ITEM_TYPE_NONE = 0,
    ITEM_TYPE_WEAPON,
    ITEM_TYPE_ACCESSORY,
    ITEM_TYPE_ARMOUR,
    ITEM_TYPE_CODEX,
    ITEM_TYPE_CONSUMABLE,
    ITEM_TYPE_CARTRIDGE   // 🎮 NEW
} ItemType;

// 🔹 Item structure (weapon, armour, potion, etc.)
typedef struct Item {
    char name[MAX_ITEM_NAME_LEN];     // Display name
    int price;                        // Shop cost
    int id;                           // Unique identifier (optional)
    ItemType type;                    // General type
    const Waffe* weapon_ptr;          // Weapon reference
    const RuestungsElement* armor_ptr; // Armour reference
    int healing_value;                // For consumables
    bool is_sold;                     // Has this item been purchased
    int sprite_index;
    SpellType unlocks_spell;
} Item;

bool hero_has_backpack_space(GameState* state);
void add_item_to_backpack(GameState* state, const Item* item);
Item remove_item_from_backpack(GameState* state, int index);
bool is_valid_item(const Item* item);
Item clone_item(const Item* src);

// 🔹 Backpack handling API
void use_item(GameState* state, int index);

void handle_backpack_menu_input_im(GameState* state, InputManager* input, GameStateManager* manager);

void discard_item(GameState* state, int index);
void sell_item(GameState* state, int index);
void equip_item(GameState* state, int index);
void unequip_item(GameState* state);
void draw_backpack_menu(GameState* state, int cx, int cy);
bool is_armour_equipped(const RuestungsElement* r, Kaempfer* hero);

#endif // ITEM_H




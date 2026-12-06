
//  shop_data.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shop_data.h"

enum { MAX_VENDOR_ITEMS = 6  };

// 🧑‍🔧 Weapon vendor (Bourbon)
static Item weapon_items_storage[MAX_VENDOR_ITEMS];
static Item* weapon_items[MAX_VENDOR_ITEMS];
static int weapon_item_count = 0;
static bool weapon_inventory_initialized = false;

// 🛡️ Armour vendor (Franz)
static Item armour_items_storage[MAX_VENDOR_ITEMS];
static Item* armour_items[MAX_VENDOR_ITEMS];
static int armour_item_count = 0;
static bool armour_inventory_initialized = false;

// 🧪 Alchemist vendor (Priscilla)
static Item potion_items_storage[MAX_VENDOR_ITEMS];
Item* potion_items[MAX_VENDOR_ITEMS];
static int potion_item_count = 0;
static bool potion_inventory_initialized = false;

void init_vendor_shop_inventory(void) {
    if (!weapon_inventory_initialized) { // NOTE: Skip 0=Fist & 1=Fangs
        for (int i = 2; i < numWaffen && weapon_item_count < MAX_VENDOR_ITEMS; i++) {
            Item* item = &weapon_items_storage[weapon_item_count];
            memset(item, 0, sizeof(Item));
            item->weapon_ptr = &waffen[i];
            strncpy(item->name, waffen[i].name, MAX_ITEM_NAME_LEN - 1);
            item->id = i;
            item->price = 250;
            item->is_sold = false;
            item->sprite_index = waffen[i].sprite_index;
            item->type = ITEM_TYPE_WEAPON;
            weapon_items[weapon_item_count++] = item;
        }
        weapon_inventory_initialized = true;
    }

    // 🛡️ ARMOUR VENDOR — SHUFFLE ARMOR PIECES
    if (!armour_inventory_initialized) {
        int indices[numRuestung];
        for (int i = 0; i < numRuestung; i++) {
            indices[i] = i;
        }

        // Fisher-Yates shuffle
        for (int i = numRuestung - 1; i > 0; i--) {
            int j = rng_range(&world_rng, i + 1);
            int temp = indices[i];
            indices[i] = indices[j];
            indices[j] = temp;
        }

        // Select up to MAX_VENDOR_ITEMS shuffled armor pieces
        for (int i = 0; i < MAX_VENDOR_ITEMS; i++) {
            int armor_index = indices[i];
            Item* item = &armour_items_storage[i];
            memset(item, 0, sizeof(Item));
            item->armor_ptr = &ruestungsteile[armor_index];
            strncpy(item->name, ruestungsteile[armor_index].name, MAX_ITEM_NAME_LEN - 1);
            item->id = 100 + armor_index;
            item->price = 500;
            item->is_sold = false;
            item->sprite_index = ruestungsteile[armor_index].sprite_index;
            item->type = ITEM_TYPE_ARMOUR;
            armour_items[i] = item;
        }
        armour_item_count = MAX_VENDOR_ITEMS;
        armour_inventory_initialized = true;
    }

    if (!potion_inventory_initialized) {
        Item* item = &potion_items_storage[0];
        memset(item, 0, sizeof(Item));
        strncpy(item->name, "Healing Seed", MAX_ITEM_NAME_LEN - 1);
        item->sprite_index = 1;
        item->id = 200;
        item->price = 200;
        item->is_sold = false;
        item->type = ITEM_TYPE_CONSUMABLE;
        item->healing_value = 255;
        potion_items[0] = item;
        potion_item_count = 1;

        potion_inventory_initialized = true;
    }
    // Codex: Infernal Spellbook
    Item* codex_item = &potion_items_storage[1];
    memset(codex_item, 0, sizeof(Item));
    strncpy(codex_item->name, "Infernal Spellbook", MAX_ITEM_NAME_LEN - 1);
    codex_item->sprite_index = 121;  // 🔥 Book sprite
    codex_item->id = 201;
    codex_item->price = 666;
    codex_item->is_sold = false;
    codex_item->type = ITEM_TYPE_CODEX;
    codex_item->unlocks_spell = SPELL_BLAZE;

    potion_items[1] = codex_item;
    potion_item_count = 2;
    // Codex: Void Spellbook
    Item* void_codex = &potion_items_storage[2];
    memset(void_codex, 0, sizeof(Item));
    strncpy(void_codex->name, "Void Spellbook", MAX_ITEM_NAME_LEN - 1);
    void_codex->sprite_index = 121;  // 🔥 Book sprite
    void_codex->id = 202;
    void_codex->price = 800;
    void_codex->is_sold = false;
    void_codex->type = ITEM_TYPE_CODEX;
    void_codex->unlocks_spell = SPELL_FREEZE;

    potion_items[2] = void_codex;
    potion_item_count = 3;

    // 🎮 Hyperwurm Cartridge
    Item* cartridge = &potion_items_storage[potion_item_count];
    memset(cartridge, 0, sizeof(Item));

    strncpy(cartridge->name, "Hyperwurm Cartridge", MAX_ITEM_NAME_LEN - 1);
    cartridge->sprite_index = 130;
    cartridge->id = 300;             // Unique ID range for cartridges
    cartridge->price = 4000;
    cartridge->is_sold = false;
    cartridge->type = ITEM_TYPE_CARTRIDGE;

    potion_items[potion_item_count++] = cartridge;
}

// 🧑‍🔧 Bourbon
Item** get_weapon_inventory(void) {
    return weapon_items;
}
int get_weapon_inventory_count(void) {
    return weapon_item_count;
}

// 🛡️ Franz
Item** get_armour_inventory(void) {
    return armour_items;
}
int get_armour_inventory_count(void) {
    return armour_item_count;
}

// 🧪 Priscilla
Item** get_potion_inventory(void) {
    return potion_items;
}
int get_potion_inventory_count(void) {
    return potion_item_count;
}

void reset_vendor_shop_inventory(void) {
    weapon_item_count = 0;
    weapon_inventory_initialized = false;

    armour_item_count = 0;
    armour_inventory_initialized = false;

    potion_item_count = 0;
    potion_inventory_initialized = false;
}


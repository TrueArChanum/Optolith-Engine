
//  loot_container.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "terrain_types.h"
#include "item.h"
#include "types.h" // for Position

typedef enum {
    LOOT_TYPE_CHEST,
    LOOT_TYPE_LOOTBAG,
    LOOT_TYPE_CORPSE,
    LOOT_TYPE_GRAVE,
    LOOT_TYPE_GAME_CONSOLE,   // 🎮
    LOOT_TYPE_CHESS_TABLE    // ♟️
} LootContainerType;

typedef struct {
    bool active;
    LootContainerType type;
    Position pos;
    bool is_open;
    bool is_static;
    bool has_collision;
    Item item;
    TerrainType terrain_context;    // or chest_background_type; HILL atm. Used to determine chest background visuals
} LootContainer;


//  cave.h 🗿

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "game_state.h"
#include "chunk_types.h"  // ✅ Use your real Chunk definition
#include "house_editor.h"
#include "house.h"
#include <stdint.h>

// 🧱 Cave tile types
typedef enum {

    CAVE_FLOOR,
    CAVE_FLOOR_ALT,
    CAVE_WALL_LOWER_TOP,
    CAVE_WALL_LOWER_BOTTOM,
    CAVE_WALL_LOWER_BOTTOM_LEFT,
    CAVE_WALL_LOWER_BOTTOM_RIGHT,
    CAVE_WALL_UPPER_TOP,
    CAVE_WALL_UPPER_BOTTOM,
    CAVE_WALL_UPPER_PASSABLE,
    CAVE_WALL_UPPER_LEFT_OR_RIGHT,
    CAVE_WALL_UPPER_CORNER_TOP_LEFT,
    CAVE_WALL_UPPER_CORNER_TOP_RIGHT,
    CAVE_WALL_UPPER_CORNER_BOTTOM_LEFT,
    CAVE_WALL_UPPER_CORNER_BOTTOM_RIGHT,
    CAVE_ENTRANCE_IN,
    CAVE_ENTRANCE_OUT,

    CAVE_WATER,

    CAVE_ROOF_VOID_CAP

} CaveTileType;

typedef struct {
    char c;
    CaveTileType type;
    TileVisual visual;
} CaveTileMapping;

// 🧭 Warp conversion
HouseTileType cave_tile_to_warp_type(CaveTileType type);

// 🖼️ Visuals
void cave_get_default_visual(CaveTileType type, TileVisual* visual);

// 🧩 Handcrafted layout
extern const char handcrafted_cave_grid[CHUNK_SIZE][CHUNK_SIZE];
extern CaveTileMapping cave_mappings[];
extern size_t cave_mappings_size;

// 🧩 procedural Cave generation
void generate_all_cave_levels(GameState* state);


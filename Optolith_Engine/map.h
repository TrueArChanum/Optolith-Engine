
//  map.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdbool.h>
#include "terrain_types.h"

enum {
    WORLD_ORIGIN_X = 0,
    WORLD_ORIGIN_Y = 0,
    // Spawn map covers chunk (0,0)
    SPAWN_WIDTH  = 32,
    SPAWN_HEIGHT = 32,
    SPAWN_START_X = 0,
    SPAWN_START_Y = 0,
    // Kraken arena covers chunk (1,1)
    KRAKEN_WIDTH  = 32,
    KRAKEN_HEIGHT = 32
};

// Optional: center if you need it for UI, etc.
#define SPAWN_ORIGIN_X      (SPAWN_START_X + SPAWN_WIDTH / 2)   // 16
#define SPAWN_ORIGIN_Y      (SPAWN_START_Y + SPAWN_HEIGHT / 2)  // 16

// Kraken arena covers chunk (1,1)
#define KRAKEN_START_X      (1 * CHUNK_SIZE)  // 32
#define KRAKEN_START_Y      (1 * CHUNK_SIZE)  // 32
// Optional: center
#define KRAKEN_ORIGIN_X     (KRAKEN_START_X + KRAKEN_WIDTH / 2)  // 48
#define KRAKEN_ORIGIN_Y     (KRAKEN_START_Y + KRAKEN_HEIGHT / 2) // 48

// Handcrafted spawn access
bool is_spawn_tile(int world_x, int world_y);
TerrainType get_handcrafted_terrain(int world_x, int world_y);

// Expose the terrain map grid using symbolic terrain constants (G, F, etc.)
extern const TerrainType spawn_map[SPAWN_HEIGHT][SPAWN_WIDTH];

// Optional metadata access for terrain
typedef struct {
    TerrainType type;
    bool passable;
    bool fly_only;
    int movement_cost;
} TileMetadata;

// Terrain metadata functions
int get_terrain_cost(uint8_t terrain_id, bool is_flying);
TileMetadata* get_tile_metadata(uint8_t tile_id);

// Boss
bool is_kraken_arena_tile(int world_x, int world_y);
TerrainType get_kraken_arena_terrain(int world_x, int world_y);


//  tile.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "terrain_types.h"
#include "tile_types.h"
#include "chunk_types.h"  // ✅ now includes Chunk and Tile

typedef struct GameState GameState;

// Public API
Tile* get_tile(int world_x, int world_y);
Tile* get_tile_fast(Chunk* chunk, int local_x, int local_y);

TerrainType get_tile_terrain(GameState* state, int world_x, int world_y);

int get_terrain_type(int world_tile_x, int world_tile_y);

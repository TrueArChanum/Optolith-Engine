
//  tile.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "chunk_manager.h"
#include "tile.h"
#include "math_utils.h"
#include "terrain_types.h"  // for TerrainType enum
#include <string.h>

Tile* get_tile(int world_x, int world_y) {
    int cx = div_floor(world_x, CHUNK_SIZE);
    int cy = div_floor(world_y, CHUNK_SIZE);
    int lx = ((world_x % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;
    int ly = ((world_y % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;

    Chunk* chunk = find_chunk(cx, cy);
    return get_tile_fast(chunk, lx, ly);
}

Tile* get_tile_fast(Chunk* chunk, int local_x, int local_y) {
    if (!chunk || !chunk->valid) return NULL;

    if (local_x < 0 || local_x >= CHUNK_SIZE ||
        local_y < 0 || local_y >= CHUNK_SIZE) {
        return NULL;
        }

        // Optional: validate terrain pointer
        Tile* tile = &chunk->tiles[local_y][local_x];
    if (!tile) return NULL;

    return tile;
}

// NOTE: for get_effective_weapon_range() calculation
TerrainType get_tile_terrain(GameState* state, int world_x, int world_y) {

    (void)state; // explicitly mark unused

    Tile* tile = get_tile(world_x, world_y);
    if (!tile) {
        return TERRAIN_GRASS; // fallback
    }

    // Clamp to valid enum range
    if (tile->terrain_type >= TERRAIN_COUNT) {
        return TERRAIN_GRASS;
    }

    return (TerrainType)tile->terrain_type;
}

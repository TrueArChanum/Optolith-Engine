
// chunk_types.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "tile_types.h"

enum { CHUNK_SIZE = 32 };

typedef struct {
    Tile tiles[CHUNK_SIZE][CHUNK_SIZE];
    int world_chunk_x, world_chunk_y;
    bool valid;
    bool has_spawned;

    int noise_values[CHUNK_SIZE][CHUNK_SIZE];
    bool noise_initialized;
    bool terrain_initialized;

    bool is_handcrafted;
    bool suppress_outside_rendering;  // 🚫 Skip terrain rendering outside defined bounds

} Chunk;

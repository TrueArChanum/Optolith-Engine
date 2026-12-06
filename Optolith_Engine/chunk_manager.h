
//  chunk_manager.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef CHUNK_MANAGER_H
#define CHUNK_MANAGER_H

#include "chunk_types.h"  // ✅ now includes Chunk and Tile
#include "tile_types.h"  // ✅ instead of tile.h

enum { CHUNK_POOL_SIZE = 64 }; //NOTE: total number of chunk structs the game will keep around in memory at once before it starts reusing them; was 9 before...

#define NOISE_CACHE_SIZE CHUNK_SIZE * CHUNK_SIZE

extern Chunk chunk_pool[CHUNK_POOL_SIZE];
extern int chunk_pool_count;

struct GameState;
typedef struct GameState GameState;

typedef struct {
    int forest;
    int hill;
    int mountain;
    int water;
    int road;
    int desert;
} TerrainWeights;

void init_chunk_manager(void);
void update_chunks_around_player(GameState* state, int world_tile_x, int world_tile_y);
Chunk* find_chunk(int cx, int cy);
void mark_tiles_dirty_in_area(int origin_x, int origin_y, int width, int height);
void unload_all_chunks(void);
bool is_tile_passable(int x, int y);
void generate_chunk(Chunk* c, int cx, int cy, GameState* state, TerrainWeights weights);
TerrainWeights calculate_weights_for_position(int cx, int cy);

#endif

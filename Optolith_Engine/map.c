
//  map.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "map.h"
#include "chunk_manager.h" // IWYU pragma: keep
// used for CHUNK_SIZE, etc.

#undef G
#undef F
#undef H
#undef M
#undef D
#undef W
#undef R

#define G TERRAIN_GRASS
#define F TERRAIN_FOREST
#define H TERRAIN_HILL
#define M TERRAIN_MOUNTAIN
#define D TERRAIN_DESERT
#define W TERRAIN_WATER
#define R TERRAIN_ROAD

// 🟩 symbolic terrain layout
const TerrainType spawn_map[SPAWN_HEIGHT][SPAWN_WIDTH] = {

    { G, G, G, H, H, H, G, G, W, W, W, W, G, G, G, G, G, G, G, F, F, F, G, G, G, G, W, W, G, G, G, G },
    { G, G, H, H, H, H, H, W, W, W, W, W, W, G, G, G, H, H, F, F, F, F, G, G, G, W, W, W, W, W, G, G },
    { G, H, H, H, G, G, G, W, W, W, W, W, W, G, G, H, H, H, H, F, F, G, G, G, W, W, W, W, W, W, W, G },
    { G, H, H, H, G, G, G, G, G, W, W, W, G, G, M, H, H, H, H, H, F, G, G, G, W, W, W, W, W, W, W, W },
    { G, F, F, F, F, G, G, G, G, G, G, G, G, M, M, M, H, H, H, H, H, G, G, G, G, W, W, W, W, W, W, W },
    { G, F, F, F, F, F, G, G, G, G, G, G, G, M, M, M, H, H, H, H, H, H, G, G, G, G, W, W, W, W, W, G },
    { F, F, F, F, F, G, G, G, F, F, F, F, F, F, M, M, M, H, H, H, H, H, H, F, F, G, W, W, W, G, G, G },
    { F, F, F, F, G, G, G, F, F, F, F, F, F, F, F, M, H, H, H, M, M, H, H, F, F, G, G, W, G, G, G, G },
    { F, F, F, G, G, G, F, F, F, M, M, M, F, F, F, F, F, H, M, M, M, M, H, H, F, F, G, G, G, G, G, H },
    { G, F, F, G, G, F, F, F, M, M, M, M, M, F, F, F, F, M, M, M, M, M, H, H, F, F, F, G, G, G, H, H },
    { G, F, G, G, F, F, F, M, M, M, M, M, M, M, F, F, F, M, M, M, M, M, M, H, F, F, F, G, G, H, H, H },
    { G, G, G, F, F, F, M, M, M, M, M, F, M, M, F, G, G, M, M, M, M, M, M, M, F, F, F, G, G, H, H, H },
    { G, G, F, F, F, M, M, M, M, M, M, G, G, G, G, G, G, M, M, M, M, M, M, M, F, F, F, G, G, H, H, H },
    { G, G, F, F, F, H, M, M, M, M, G, G, G, G, G, G, G, M, M, M, M, M, M, M, F, F, F, G, G, G, H, H },
    { G, G, F, F, F, H, H, M, M, G, G, G, D, D, D, G, G, M, M, M, M, M, M, H, H, H, H, G, G, G, G, H },
    { G, G, G, F, M, H, H, H, H, G, G, D, D, D, D, G, G, G, G, G, G, H, H, H, H, H, H, H, G, G, G, G },
    { G, G, G, G, M, M, M, M, M, G, G, D, D, D, G, G, G, G, G, G, G, M, M, H, H, H, H, H, H, H, G, G },
    { G, G, G, G, G, M, M, M, M, G, G, G, G, G, G, G, G, G, G, G, G, M, M, M, H, H, H, H, H, H, H, G },
    { G, G, G, G, G, G, M, M, M, G, G, G, G, G, G, G, G, G, G, G, G, M, M, M, H, H, H, H, H, H, H, H },
    { G, G, G, G, G, G, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, H, H, G, G, G, G, H, H },
    { G, H, G, G, G, G, G, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, H, H, G, G, G, G, G, G, H },
    { H, H, H, G, G, G, G, G, M, M, M, M, M, G, G, M, M, M, H, M, M, M, G, G, G, G, G, D, G, G, G, G },
    { H, H, H, H, G, G, G, G, G, M, M, M, G, G, G, H, M, H, H, H, M, G, G, G, G, G, D, D, D, G, G, H },
    { H, H, H, H, G, G, G, G, G, G, M, G, G, G, G, H, H, H, H, H, H, G, G, D, D, D, D, D, G, G, H, H },
    { F, H, H, F, F, G, G, G, G, G, G, G, G, G, G, G, H, H, H, H, H, G, D, D, D, D, D, D, G, H, H, H },
    { F, F, F, F, F, F, G, G, G, G, G, G, D, D, G, G, G, H, H, H, G, G, D, D, D, D, D, D, G, W, H, H },
    { F, F, F, F, F, F, F, G, G, G, G, D, D, D, D, G, G, G, G, G, G, D, D, D, G, D, D, D, W, W, W, H },
    { H, F, F, F, F, F, G, G, G, G, G, D, D, D, D, D, G, G, G, G, D, D, D, G, G, G, D, W, W, W, W, W },
    { H, F, F, F, F, G, G, G, G, G, G, D, D, D, D, D, G, G, G, G, D, D, G, G, H, G, W, W, W, W, W, W },
    { H, H, G, G, G, G, G, G, G, G, G, G, D, D, D, G, G, H, G, G, G, D, G, H, H, H, W, W, W, W, W, H },
    { H, H, H, H, G, G, G, G, F, G, G, G, G, G, G, G, H, H, H, G, G, G, G, H, H, H, H, W, W, W, H, H },
    { G, G, H, H, G, G, G, F, F, F, G, G, G, G, G, H, H, H, H, H, G, G, G, G, H, H, G, G, W, H, H, H }

};

// 🐙 Boss
const char kraken_boss_map[32][32] = {

    { G, G, G, H, H, G, G, G, W, W, W, G, G, G, G, G, F, F, F, F, G, G, W, W, W, G, G, G, F, F, G, G },
    { G, G, H, H, H, G, G, W, W, W, W, W, G, G, G, G, F, F, F, G, G, W, W, W, W, W, G, G, F, F, F, G },
    { G, H, H, H, W, W, W, W, W, W, W, W, W, W, W, G, G, G, G, G, W, W, W, W, W, W, W, G, G, F, W, G },
    { H, H, H, W, W, W, W, W, W, W, W, W, W, W, W, W, W, G, G, W, W, W, W, W, W, W, W, W, G, W, W, W },
    { H, H, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W },
    { G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, G },
    { G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, G, G },
    { G, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, G, G },
    { G, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, G, G, G },
    { G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, H, H, W, W, W, G, G, G },
    { G, H, M, H, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, H, H, H, G, H, M, M, G, G },
    { H, M, M, H, G, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, H, H, G, G, H, M, M, M, G },
    { H, M, M, H, H, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, H, G, G, H, H, M, M, M, G },
    { H, H, M, M, H, G, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, G, G, G, H, M, M, M, M, G },
    { G, H, M, M, H, H, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, G, G, H, H, M, M, M, F, G },
    { G, H, M, M, M, H, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, G, G, H, M, M, M, F, F, F },
    { G, H, M, M, M, H, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, G, G, H, M, M, M, F, F, F },
    { G, H, H, M, M, H, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, G, G, H, M, M, M, F, F, F },
    { G, H, H, M, M, H, G, G, G, W, W, W, W, W, W, W, W, W, W, W, W, W, G, G, G, H, M, M, M, F, F, G },
    { G, H, H, M, M, H, G, G, G, G, W, W, W, W, W, W, W, W, W, W, W, G, G, G, G, H, M, M, F, F, F, G },
    { H, H, H, M, M, H, H, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, H, H, M, M, F, F, G, G },
    { H, H, H, M, M, M, H, H, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, H, H, M, M, M, G, G, G, G },
    { G, H, H, H, M, M, M, H, H, H, H, H, H, H, G, G, G, H, H, H, H, H, H, H, H, M, M, G, G, G, G, G },
    { G, H, H, H, H, M, M, M, M, M, M, M, M, H, H, G, H, H, M, M, M, M, M, M, M, M, M, G, G, G, G, G },
    { G, G, H, H, H, H, M, M, M, M, M, M, M, M, H, G, H, M, M, M, M, M, M, M, M, M, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, F, F, F, M, M, M, M, H, G, H, M, M, M, M, H, M, M, M, H, G, G, G, G, G, G },
    { G, G, G, G, G, G, F, F, F, F, F, M, M, M, M, G, M, M, M, M, M, H, H, M, H, H, G, G, G, G, G, G },
    { G, G, H, G, G, F, F, F, F, F, F, G, M, M, G, G, H, H, H, M, H, H, H, H, H, H, H, G, G, G, F, G },
    { G, H, H, H, G, F, F, F, F, F, F, G, G, G, G, G, G, H, H, H, H, H, H, H, H, H, H, G, G, F, F, F },
    { H, H, H, H, G, F, F, F, F, F, F, G, G, G, G, G, G, G, H, H, H, H, H, H, H, H, G, G, F, F, F, F },
    { H, H, H, G, G, G, F, F, F, F, G, G, G, G, G, G, G, G, G, H, H, H, H, H, H, H, G, G, F, F, F, F },
    { G, H, H, G, G, G, G, F, F, F, G, G, G, G, G, G, G, G, G, G, G, G, G, H, H, G, G, G, G, F, F, G }

};

#undef G
#undef F
#undef H
#undef M
#undef D
#undef W
#undef R

bool is_spawn_tile(int world_x, int world_y) {
    return (world_x >= SPAWN_START_X &&
    world_x <  SPAWN_START_X + SPAWN_WIDTH &&
    world_y >= SPAWN_START_Y &&
    world_y <  SPAWN_START_Y + SPAWN_HEIGHT);
}

TerrainType get_handcrafted_terrain(int world_x, int world_y) {
    int local_x = world_x - SPAWN_START_X;
    int local_y = world_y - SPAWN_START_Y;
    if (local_x < 0 || local_x >= SPAWN_WIDTH ||
        local_y < 0 || local_y >= SPAWN_HEIGHT)
        return TERRAIN_GRASS;
    return spawn_map[local_y][local_x];
}

bool is_kraken_arena_tile(int world_x, int world_y) {
    return (world_x >= KRAKEN_START_X &&
    world_x <  KRAKEN_START_X + KRAKEN_WIDTH &&
    world_y >= KRAKEN_START_Y &&
    world_y <  KRAKEN_START_Y + KRAKEN_HEIGHT);
}

TerrainType get_kraken_arena_terrain(int world_x, int world_y) {
    int local_x = world_x - KRAKEN_START_X;
    int local_y = world_y - KRAKEN_START_Y;

    if (local_x < 0 || local_x >= KRAKEN_WIDTH ||
        local_y < 0 || local_y >= KRAKEN_HEIGHT)
        return TERRAIN_GRASS;

    return kraken_boss_map[local_y][local_x];
}

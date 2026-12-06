
//  shaia_tile_types.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdint.h>

//TODO Add slope ceilings; Add crumbling slopes?

typedef enum {

    TILE_EMPTY      = 0,
    TILE_SOLID      = 1,
    TILE_CRUMBLE    = 2,
    TILE_SLASHABLE  = 3,
    TILE_BASHABLE   = 4,
    TILE_RESPAWN    = 5,

    TILE_SLOPE_L1   = 6,    // NOTE: one full Slope is a two-TILE piece (e.g. L1+L2)
    TILE_SLOPE_L2   = 7,

    TILE_SLOPE_R1   = 8,
    TILE_SLOPE_R2   = 9,

    TILE_MONSTER_SHAIA_CLONE = 10,   // 🧌 Monster spawner TILE
    TILE_MONSTER_SKELETON    = 11,   // 💀

} ShaiaTileType;

typedef struct {

    ShaiaTileType type;
    uint8_t  state;   // 0 = normal, 1 = cracking, 2 = destroyed, etc.
    float    timer;   // crumble timer, respawn timer, animation timer

} ShaiaTile;

typedef struct {

    int width;
    int height;
    ShaiaTile* tiles;      // width * height array

} ShaiaTileMap;

static inline ShaiaTile* tile_at(ShaiaTileMap* m, int x, int y) {

    return &m->tiles[y * m->width + x];

}

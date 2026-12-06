
//  shaia_slopes.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

// After many battles, countless warp bugs, and a painful amount of debugging,
// this module finally contains a stable slope system.
// Me: 1 <----> Slopes&Bugs: 0

#include "shaia_slopes.h"
#include "SDL.h"

const uint8_t slope_full_L[32] = {
    32, 31, 30, 29, 28, 27, 26, 25,
    24, 23, 22, 21, 20, 19, 18, 17,
    16, 15, 14, 13, 12, 11, 10,  9,
    8,  7,  6,  5,  4,  3,  2,  1
};

// bottom half: 32 → 16
const uint8_t slope_L1[32] = {
    32, 31, 30, 29, 28, 27, 26, 25,
    24, 23, 22, 21, 20, 19, 18, 17,
    16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16
};

// top half: 16 → 0
const uint8_t slope_L2[32] = {
    16, 15, 14, 13, 12, 11, 10,  9,
    8,  7,  6,  5,  4,  3,  2,  1,
    0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0
};

// RIGHT SLOPES (non-const)
uint8_t slope_full_R[32];
uint8_t slope_R1[32];
uint8_t slope_R2[32];

void init_slope_right_variants(void) {
    for (int i = 0; i < 32; i++) {
        slope_full_R[i] = slope_full_L[31 - i];
        slope_R1[i]     = slope_L1[31 - i];
        slope_R2[i]     = slope_L2[31 - i];
    }
}

float slope_height(ShaiaTileType type, int ix) {
    if (ix < 0)   ix = 0;
    if (ix > 31)  ix = 31;

    switch (type) {
        case TILE_SLOPE_L1: return (float)slope_L1[ix];
        case TILE_SLOPE_L2: return (float)slope_L2[ix];
        case TILE_SLOPE_R1: return (float)slope_R1[ix];
        case TILE_SLOPE_R2: return (float)slope_R2[ix];
        default:            return 32.0f;
    }
}

bool is_slope(ShaiaTileType t) {
    return t == TILE_SLOPE_L1 ||
    t == TILE_SLOPE_L2 ||
    t == TILE_SLOPE_R1 ||
    t == TILE_SLOPE_R2;
}

bool is_flat_ground(ShaiaTileType t) {
    return t == TILE_SOLID ||
    t == TILE_CRUMBLE ||
    t == TILE_RESPAWN ||
    t == TILE_SLASHABLE ||
    t == TILE_BASHABLE;
}

bool is_adjacent_slope_allowed(Entity* e, ShaiaTile* slope_tile, int slope_tx) {
    if (!slope_tile || !is_slope(slope_tile->type))
        return false;

    float feet_x_left  = e->position.x;
    float feet_x_right = e->position.x + e->position.width;

    // Local X relative to the slope tile
    float local_x_left  = feet_x_left - slope_tx * TILE_SIZE;
    float local_x_right = feet_x_right - slope_tx * TILE_SIZE;

    // Allow half-tile tolerance around the slope
    const float TOLERANCE = TILE_SIZE * 0.5f;

    if ((local_x_left  >= -TOLERANCE && local_x_left  <= TILE_SIZE + TOLERANCE) ||
        (local_x_right >= -TOLERANCE && local_x_right <= TILE_SIZE + TOLERANCE))
        return true;

    return false;
}



//  shaia_slopes.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "shaia_tile_types.h"
#include "shaia_game.h"
#include <stdint.h>
#include <stdbool.h>

extern const uint8_t slope_full_L[32];
extern const uint8_t slope_L1[32];
extern const uint8_t slope_L2[32];

// RIGHT SLOPES ARE GENERATED → NOT CONST
extern uint8_t slope_full_R[32];
extern uint8_t slope_R1[32];
extern uint8_t slope_R2[32];

void init_slope_right_variants(void);

float slope_height(ShaiaTileType type, int ix);
bool is_slope(ShaiaTileType t);
bool is_flat_ground(ShaiaTileType t);
bool is_adjacent_slope_allowed(Entity* e, ShaiaTile* slope_tile, int slope_tx);

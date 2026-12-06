
//  stairs.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "house.h"

// 🚪 Warp the player when stepping on stairs or cave entrances
void start_warp_delay(GameState* state, HouseTileType stair_type, int from_x, int from_y);
void trigger_stair_warp_final(GameState* state);

void spawn_cave_entrance(GameState* game, int world_x, int world_y);

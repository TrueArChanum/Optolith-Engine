
//  shaia_map.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "shaia_game.h"

typedef struct {
    int width;
    int height;
    const ShaiaTileType* tiles;

    int spawn_left_tx;
    int spawn_left_ty;

    int spawn_right_tx;
    int spawn_right_ty;

    int spawn_center_tx;
    int spawn_center_ty;
} ShaiaMapData;

// Dungeon 0–99
#define DUNGEON_STAGE_000 0
#define DUNGEON_STAGE_001 1
#define DUNGEON_STAGE_002 2
#define DUNGEON_STAGE_003 3
#define DUNGEON_STAGE_004 4
#define DUNGEON_STAGE_005 5

// Forest 100–199
#define FOREST_STAGE_000 100
#define FOREST_STAGE_001 101
#define FOREST_STAGE_002 102

//ShaiaTileType* shaia_load_stage(int stage);
const ShaiaMapData* shaia_load_stage(int stage);

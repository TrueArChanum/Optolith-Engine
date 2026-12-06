
//  terrain_types.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {  TERRAIN_COUNT = 7   };
enum {  SUBTILE_GRID  = 3   };

typedef enum {
    TERRAIN_GRASS,
    TERRAIN_FOREST,
    TERRAIN_HILL,
    TERRAIN_MOUNTAIN,
    TERRAIN_ROAD,
    TERRAIN_WATER,
    TERRAIN_DESERT
} TerrainType;

typedef struct {
    uint8_t subtiles[SUBTILE_GRID][SUBTILE_GRID];
    bool vflip[SUBTILE_GRID][SUBTILE_GRID];
    bool hflip[SUBTILE_GRID][SUBTILE_GRID];
} TileTemplate;

extern const int MOVEMENT_COSTS[TERRAIN_COUNT];
extern const TileTemplate terrain_templates[TERRAIN_COUNT];


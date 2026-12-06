
//  tile_types.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t terrain_type;
    uint8_t movement_cost;
    bool dirty;
} Tile;

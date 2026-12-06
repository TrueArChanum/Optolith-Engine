
// terrain_blending.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "terrain_types.h"

// 🚀 Initializes blend templates
void load_blend_templates(void);

// 🎨 Dispatcher to select correct blend for a terrain tile
const TileTemplate* get_blend_template(TerrainType center, TerrainType context[3][3]);

// 🟩 Specialized blend logic for GRASS terrain
const TileTemplate* get_grass_blend_template(TerrainType context[3][3]);

// 🌲 Specialized blend logic for FOREST terrain
const TileTemplate* get_forest_blend_template(TerrainType context[3][3]);

// ⛰️ Specialized blend logic for HILL terrain
const TileTemplate* get_hill_blend_template(TerrainType context[3][3]);

// ⛰️ Specialized blend logic for ROAD terrain
const TileTemplate* get_desert_blend_template(TerrainType context[3][3]);

// Future: Add MOUNTAIN, WATER, DESERT blend functions as needed


// terrain_render.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "loot_container.h"
#include "house.h"

/*
Atlas.png 256x256 layout:

+----------------+----------------+
|  Terrain_0     |  Terrain_1     |
|  (offset 0)    |  (offset 256)  |
+----------------+----------------+
|  House         |  Cave          |
|  (offset 512)  |  (offset 768)  |
+----------------+----------------+
*/

enum {
    SECTOR_TERRAIN_0_X = 0,
    SECTOR_TERRAIN_0_Y = 0,
    SECTOR_TERRAIN_1_X = 1,
    SECTOR_TERRAIN_1_Y = 0,
    SECTOR_HOUSE_X     = 0,
    SECTOR_HOUSE_Y     = 1,
    SECTOR_CAVE_X      = 1,
    SECTOR_CAVE_Y      = 1
};

// 🧭 Returns the 3x3 terrain context around a tile
void get_terrain_context(TerrainType out[3][3], int tile_x, int tile_y);

// 🖼️ Renders a single tile with optional flipping based on template data
void render_tile_gl(TerrainType type,
               int screen_x, int screen_y,
               int tile_x, int tile_y);

void render_house_tile_gl(int sector_x,
                          int sector_y,
                          const TileVisual* visual,
                          int screen_x,
                          int screen_y);

void render_house_tile_filtered_gl(const House* house,
                                   int world_x,
                                   int world_y,
                                   bool roof_visible,
                                   bool render_upper,
                                   bool render_lower);

void render_loot_container_gl(LootContainer* container);

void render_game_console_gl(LootContainer* container);

void render_chess_table_gl(LootContainer* container);

void render_tiletemplate_rows_gl(const TileTemplate* tmpl,
                                 int screen_x, int screen_y,
                                 int row_start, int row_end);

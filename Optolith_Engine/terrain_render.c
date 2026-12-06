
//  terrain_render.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "terrain_render.h"
#include "SDL_colors.h"
#include "camera.h"
#include "terrain_blending.h"
#include "tile.h"
#include "chunk_manager.h"
#include "OpenGL_sprite_batch.h"
#include "sprite_renderer.h"

static inline int atlas_sector_index(int subtile_id, int sector_x, int sector_y) {
    int local_x = subtile_id % 16;
    int local_y = subtile_id / 16;
    return (sector_y * 16 + local_y) * 32 + (sector_x * 16 + local_x);
}

void get_terrain_context(TerrainType out[3][3], int tile_x, int tile_y) {
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int wx = tile_x + dx;
            int wy = tile_y + dy;

            int cx = div_floor(wx, CHUNK_SIZE);
            int cy = div_floor(wy, CHUNK_SIZE);
            int lx = (wx % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;
            int ly = (wy % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;

            Chunk* chunk = find_chunk(cx, cy);
            Tile* t = get_tile_fast(chunk, lx, ly);

            if (t) {
                out[dy + 1][dx + 1] = (TerrainType)t->terrain_type;
            } else {
                out[dy + 1][dx + 1] = TERRAIN_GRASS; // 🌿 Fallback
            }
        }
    }
}

/* NOTE: unused
// Optional helper to flip the top row vertically
static void flip_top_row_vert(TileTemplate* tmpl) {
    for (int i = 0; i < SUBTILE_GRID; i++) {
        tmpl->vflip[0][i] = true;
    }
}

// Optional helper to zero flip flags safely
static void clear_flips(TileTemplate* tmpl) {
    memset(tmpl->vflip, 0, sizeof(tmpl->vflip));
    memset(tmpl->hflip, 0, sizeof(tmpl->hflip));
}
*/

void render_tile_gl(TerrainType type,
                    int world_x, int world_y,
                    int tile_x, int tile_y) {

    if ((int)type >= TERRAIN_COUNT)
        return;

    TerrainType context[3][3];
    get_terrain_context(context, tile_x, tile_y);

    const TileTemplate* tmpl = get_blend_template(type, context);
    if (!tmpl) tmpl = &terrain_templates[type];

    for (int sy = 0; sy < SUBTILE_GRID; sy++) {
        for (int sx = 0; sx < SUBTILE_GRID; sx++) {

            uint8_t subtile_id = tmpl->subtiles[sy][sx];
            int atlas_index = atlas_sector_index(subtile_id,
                                                 SECTOR_TERRAIN_1_X,
                                                 SECTOR_TERRAIN_1_Y);

            int src_x = (atlas_index % 32) * SUBTILE_SIZE;
            int src_y = (atlas_index / 32) * SUBTILE_SIZE;

            float u0 = src_x / (float)atlas_terrain_width;
            float v0 = src_y / (float)atlas_terrain_height;
            float u1 = (src_x + SUBTILE_SIZE) / (float)atlas_terrain_width;
            float v1 = (src_y + SUBTILE_SIZE) / (float)atlas_terrain_height;

            int dst_x = world_x + sx * SUBTILE_SIZE;
            int dst_y = world_y + sy * SUBTILE_SIZE;

            if (tmpl->hflip[sy][sx]) { float t = u0; u0 = u1; u1 = t; }
            if (tmpl->vflip[sy][sx]) { float t = v0; v0 = v1; v1 = t; }

            if (type == TERRAIN_WATER) {
                SDL_Color bounds = {
                    (Uint8)(u0 * 255.0f),
                    (Uint8)(v0 * 255.0f),
                    (Uint8)(u1 * 255.0f),
                    (Uint8)(v1 * 255.0f)
                };
                // 1) 🚰 Static filler goes into terrain_batch_gl
                batch_add_quad_gl(&terrain_batch_gl,
                                  dst_x, dst_y,
                                  SUBTILE_SIZE, SUBTILE_SIZE,
                                  u0, v0, u1, v1,
                                  COLOR_WHITE);
                // 2) 🚰 Animated overlay goes into water_batch_gl
                batch_add_quad_gl(&water_batch_gl,
                                  dst_x, dst_y,
                                  SUBTILE_SIZE, SUBTILE_SIZE,
                                  u0, v0, u1, v1,
                                  bounds);
            }
            else {
                // 3) 🧱 Normal terrain
                batch_add_quad_gl(&terrain_batch_gl,
                                  dst_x, dst_y,
                                  SUBTILE_SIZE, SUBTILE_SIZE,
                                  u0, v0, u1, v1,
                                  COLOR_WHITE);
            }
        }
    }
}

static TileTemplate chest_closed_template = {
    .subtiles = {
        {136, 137, 136},
        {152, 153, 152},
        {168, 169, 168}
    },
    .vflip = {
        {false, false, false},
        {false, false, false},
        {false, false, false}
    },
    .hflip = {
        {false, false, true},
        {false, false, true},
        {false, false, true}
    }
};

static TileTemplate chest_open_template = {
    .subtiles = {
        {67, 68, 67},
        {66, 82, 66},
        {168, 169, 168}
    },
    .vflip = {
        {false, false, false},
        {false, false, false},
        {false, false, false}
    },
    .hflip = {
        {false, false, true},
        {false, false, true},
        {false, false, true}
    }
};

// Loot container: world-space only
void render_loot_container_gl(LootContainer* container) {
    if (!container->active) return;

    int world_x = container->pos.x * TILE_SIZE;
    int world_y = container->pos.y * TILE_SIZE;

    const TileTemplate* tmpl = container->is_open
    ? &chest_open_template
    : &chest_closed_template;

    for (int sy = 0; sy < SUBTILE_GRID; sy++) {
        for (int sx = 0; sx < SUBTILE_GRID; sx++) {
            uint8_t subtile_id = tmpl->subtiles[sy][sx];
            int atlas_index = atlas_sector_index(subtile_id, SECTOR_HOUSE_X, SECTOR_HOUSE_Y);

            int src_x = (atlas_index % 32) * SUBTILE_SIZE;
            int src_y = (atlas_index / 32) * SUBTILE_SIZE;

            float u0 = src_x / (float)atlas_terrain_width;
            float v0 = src_y / (float)atlas_terrain_height;
            float u1 = (src_x + SUBTILE_SIZE) / (float)atlas_terrain_width;
            float v1 = (src_y + SUBTILE_SIZE) / (float)atlas_terrain_height;

            if (tmpl->hflip[sy][sx]) { float tmp = u0; u0 = u1; u1 = tmp; }
            if (tmpl->vflip[sy][sx]) { float tmp = v0; v0 = v1; v1 = tmp; }

            batch_add_quad_gl(&terrain_batch_gl,
                              world_x + sx * SUBTILE_SIZE,
                              world_y + sy * SUBTILE_SIZE,
                              SUBTILE_SIZE, SUBTILE_SIZE,
                              u0, v0, u1, v1,
                              COLOR_WHITE);
        }
    }
}

void render_house_tile_gl(int sector_x,
                          int sector_y,
                          const TileVisual* visual,
                          int world_x,
                          int world_y) {

    for (int sy = 0; sy < 3; sy++) {
        for (int sx = 0; sx < 3; sx++) {

            SubTile st = visual->sub_tiles[sy][sx];
            int atlas_index = atlas_sector_index(st.atlas_index, sector_x, sector_y);

            int src_x = (atlas_index % 32) * SUBTILE_SIZE;
            int src_y = (atlas_index / 32) * SUBTILE_SIZE;

            float u0 = src_x / (float)atlas_terrain_width;
            float v0 = src_y / (float)atlas_terrain_height;
            float u1 = (src_x + SUBTILE_SIZE) / (float)atlas_terrain_width;
            float v1 = (src_y + SUBTILE_SIZE) / (float)atlas_terrain_height;

            if (st.flip_horizontal) { float t = u0; u0 = u1; u1 = t; }
            if (st.flip_vertical)   { float t = v0; v0 = v1; v1 = t; }

            batch_add_quad_gl(&terrain_batch_gl,
                              world_x + sx * SUBTILE_SIZE,
                              world_y + sy * SUBTILE_SIZE,
                              SUBTILE_SIZE, SUBTILE_SIZE,
                              u0, v0, u1, v1,
                              COLOR_WHITE);
        }
    }
}

void render_house_tile_filtered_gl(const House* house,
                                   int world_x,
                                   int world_y,
                                   bool roof_visible,
                                   bool render_upper,
                                   bool render_lower) {

    (void)roof_visible;

    // WORLD-SPACE CULLING
    float cam_x = camera_get_x();
    float cam_y = camera_get_y();

    int cam_left   = (int)(-cam_x);
    int cam_top    = (int)(-cam_y);
    int cam_right  = cam_left + WINDOW_WIDTH;
    int cam_bottom = cam_top  + WINDOW_HEIGHT;

    if (world_x + TILE_SIZE < cam_left  ||
        world_x > cam_right             ||
        world_y + TILE_SIZE < cam_top   ||
        world_y > cam_bottom)
        return;

    HouseTile* tile = find_tile(house, world_x / TILE_SIZE, world_y / TILE_SIZE);
    if (!tile) return;

    const TileVisual* visual = &tile->visual;
    HouseTileType type = tile->type;

    int sector_x = (tile->source == VISUAL_SOURCE_CAVE) ? 1 : 0;
    int sector_y = 1;

    // LOWER
    if (render_lower &&
        (type == HOUSE_FLOOR || type == HOUSE_FLOOR_ALT ||
        type == HOUSE_WALL_LOWER_TOP || type == HOUSE_WALL_LOWER_BOTTOM ||
        type == HOUSE_WALL_LOWER_BOTTOM_LEFT || type == HOUSE_WALL_LOWER_BOTTOM_RIGHT ||
        type == HOUSE_DOOR || type == STAIR_UP || type == STAIR_DOWN ||
        type == HOUSE_WATER))
    {
        render_house_tile_gl(sector_x, sector_y, visual, world_x, world_y);
        return;
    }

    // UPPER (independent of roof visibility)
    if (render_upper &&
        (type == HOUSE_WALL_UPPER_TOP || type == HOUSE_WALL_UPPER_BOTTOM ||
        type == HOUSE_WALL_UPPER_PASSABLE || type == HOUSE_WALL_UPPER_LEFT_OR_RIGHT ||
        type == HOUSE_WALL_UPPER_CORNER_TOP_LEFT || type == HOUSE_WALL_UPPER_CORNER_TOP_RIGHT ||
        type == HOUSE_WALL_UPPER_CORNER_BOTTOM_LEFT || type == HOUSE_WALL_UPPER_CORNER_BOTTOM_RIGHT))
    {
        render_house_tile_gl(sector_x, sector_y, visual, world_x, world_y);
        return;
    }
}

// NOTE Console is (1 + (2/3)) TILEs "high"
static TileTemplate console_lower_closed_template = {
    .subtiles = {
        {250, 251, 220},
        {187, 223, 236},
        {254, 238, 239}
    },
    .vflip = {
        {false, false, false},
        {false, false, false},
        {false, false, false}
    },
    .hflip = {
        {false, false, false},
        {false, false, false},
        {false, false, false}
    }
};

TileTemplate console_upper_closed_template = {   //TODO create "active" SCR Monitor sprite?
    .subtiles = {
        {100, 100, 100}, // NOTE: Dummy, will be skipped in render_tiletemplate_rows_gl()
        {218, 219, 211},
        {234, 235, 204}
    },
    .vflip = {
        {false, false, false},
        {false, false, false},
        {false, false, false}
    },
    .hflip = {
        {false, false, false},
        {false, false, true},
        {false, false, false}
    }
};

static TileTemplate console_lower_open_template = {
    .subtiles = {
        {250, 251, 220},
        {187, 223, 236},
        {254, 238, 239}
    },
    .vflip = {
        {false, false, false},
        {false, false, false},
        {false, false, false}
    },
    .hflip = {
        {false, false, false},
        {false, false, false},
        {false, false, false}
    }
};

TileTemplate console_upper_open_template = {
    .subtiles = {
        {100, 100, 100}, // NOTE: Dummy, will be skipped in render_tiletemplate_rows_gl()
        {218, 219, 211},
        {234, 235, 204}
    },
    .vflip = {
        {false, false, false},
        {false, false, false},
        {false, false, false}
    },
    .hflip = {
        {false, false, false},
        {false, false, true},
        {false, false, false}
    }
};

static void render_tiletemplate_gl(const TileTemplate* tmpl,
                                   int world_x, int world_y) {

    for (int sy = 0; sy < SUBTILE_GRID; sy++) {
        for (int sx = 0; sx < SUBTILE_GRID; sx++) {

            uint8_t subtile_id = tmpl->subtiles[sy][sx];
            int atlas_index = atlas_sector_index(subtile_id,
                                                 SECTOR_TERRAIN_0_X,
                                                 SECTOR_TERRAIN_0_Y);

            int src_x = (atlas_index % 32) * SUBTILE_SIZE;
            int src_y = (atlas_index / 32) * SUBTILE_SIZE;

            float u0 = src_x / (float)atlas_terrain_width;
            float v0 = src_y / (float)atlas_terrain_height;
            float u1 = (src_x + SUBTILE_SIZE) / (float)atlas_terrain_width;
            float v1 = (src_y + SUBTILE_SIZE) / (float)atlas_terrain_height;

            if (tmpl->hflip[sy][sx]) { float t = u0; u0 = u1; u1 = t; }
            if (tmpl->vflip[sy][sx]) { float t = v0; v0 = v1; v1 = t; }

            batch_add_quad_gl(&terrain_batch_gl,
                              world_x + sx * SUBTILE_SIZE,
                              world_y + sy * SUBTILE_SIZE,
                              SUBTILE_SIZE, SUBTILE_SIZE,
                              u0, v0, u1, v1,
                              COLOR_WHITE);
        }
    }
}

// Game console: world-space only
void render_game_console_gl(LootContainer* container) {

    if (!container->active) return;
    if (container->type != LOOT_TYPE_GAME_CONSOLE) return;

    int base_x = container->pos.x * TILE_SIZE;
    int base_y = container->pos.y * TILE_SIZE;

    const TileTemplate* lower = container->is_open
    ? &console_lower_open_template
    : &console_lower_closed_template;

    const TileTemplate* upper = container->is_open
    ? &console_upper_open_template
    : &console_upper_closed_template;

    int y_offset = 8;

    // LOWER tile (world space)
    render_tiletemplate_gl(lower, base_x, base_y + y_offset);

    // Upper tile rows 1–2 (middle + bottom)
    render_tiletemplate_rows_gl(upper,
                                base_x,
                                base_y - TILE_SIZE + y_offset,
                                1, 2);
}

//TODO maybe create a "shader glow" if "closed"? (Closed=loaded)
void render_tiletemplate_rows_gl(const TileTemplate* tmpl,
                                        int screen_x, int screen_y,
                                        int row_start, int row_end) {
    for (int sy = row_start; sy <= row_end; sy++) {
        for (int sx = 0; sx < SUBTILE_GRID; sx++) {

            uint8_t subtile_id = tmpl->subtiles[sy][sx];
            if (subtile_id == 100) continue;

            int atlas_index = atlas_sector_index(subtile_id,
                                                 SECTOR_TERRAIN_0_X,
                                                 SECTOR_TERRAIN_0_Y);

            int src_x = (atlas_index % 32) * SUBTILE_SIZE;
            int src_y = (atlas_index / 32) * SUBTILE_SIZE;

            float u0 = src_x / (float)atlas_terrain_width;
            float v0 = src_y / (float)atlas_terrain_height;
            float u1 = (src_x + SUBTILE_SIZE) / (float)atlas_terrain_width;
            float v1 = (src_y + SUBTILE_SIZE) / (float)atlas_terrain_height;

            // ⭐ flip ⭐
            if (tmpl->hflip[sy][sx]) { float t = u0; u0 = u1; u1 = t; }
            if (tmpl->vflip[sy][sx]) { float t = v0; v0 = v1; v1 = t; }

            batch_add_quad_gl(&terrain_batch_gl,
                              screen_x + sx * SUBTILE_SIZE,
                              screen_y + sy * SUBTILE_SIZE,
                              SUBTILE_SIZE, SUBTILE_SIZE,
                              u0, v0, u1, v1,
                              COLOR_WHITE);
        }
    }
}

static TileTemplate chess_closed_template = {
    .subtiles = {
        {134, 117, 134},
        {150, 133, 150},
        {166, 167, 166}
    },
    .vflip = {
        {false, false, false},
        {false, false, false},
        {false, false, false}
    },
    .hflip = {
        {false, false, true},
        {false, false, true},
        {false, false, true}
    }
};

static TileTemplate chess_open_template = {
    .subtiles = {
        {134, 117, 134},
        {150, 133, 150},
        {166, 167, 166}
    },
    .vflip = {
        {false, false, false},
        {false, false, false},
        {false, false, false}
    },
    .hflip = {
        {false, false, true},
        {false, false, true},
        {false, false, true}
    }
};

// Loot container: world-space only
void render_chess_table_gl(LootContainer* container) {
    if (!container->active) return;

    int world_x = container->pos.x * TILE_SIZE;
    int world_y = container->pos.y * TILE_SIZE;

    const TileTemplate* tmpl = container->is_open
    ? &chess_open_template
    : &chess_closed_template;

    for (int sy = 0; sy < SUBTILE_GRID; sy++) {
        for (int sx = 0; sx < SUBTILE_GRID; sx++) {
            uint8_t subtile_id = tmpl->subtiles[sy][sx];
            int atlas_index = atlas_sector_index(subtile_id, SECTOR_HOUSE_X, SECTOR_HOUSE_Y);

            int src_x = (atlas_index % 32) * SUBTILE_SIZE;
            int src_y = (atlas_index / 32) * SUBTILE_SIZE;

            float u0 = src_x / (float)atlas_terrain_width;
            float v0 = src_y / (float)atlas_terrain_height;
            float u1 = (src_x + SUBTILE_SIZE) / (float)atlas_terrain_width;
            float v1 = (src_y + SUBTILE_SIZE) / (float)atlas_terrain_height;

            if (tmpl->hflip[sy][sx]) { float tmp = u0; u0 = u1; u1 = tmp; }
            if (tmpl->vflip[sy][sx]) { float tmp = v0; v0 = v1; v1 = tmp; }

            batch_add_quad_gl(&terrain_batch_gl,
                              world_x + sx * SUBTILE_SIZE,
                              world_y + sy * SUBTILE_SIZE,
                              SUBTILE_SIZE, SUBTILE_SIZE,
                              u0, v0, u1, v1,
                              COLOR_WHITE);
        }
    }
}



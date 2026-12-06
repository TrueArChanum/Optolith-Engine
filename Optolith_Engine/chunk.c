
// chunk.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "sprite_renderer.h"
#include "game_state.h"
#include "chunk.h"
#include "chunk_manager.h"
#include "SDL.h"
#include "tile.h"
#include "frame_time.h"

enum { GRID_SIZE = 3 };

static int center_chunk_x = -999;
static int center_chunk_y = -999;

void reset_chunk_center(void) {
    center_chunk_x = -999;
    center_chunk_y = -999;
}

void update_chunk_grid(GameState* state) {
    static Uint32 last_update_time = 0;
    Uint32 now = g_frame_time.ticks;   // ✅ use cached frame time

    // Throttle to once every 250ms
    if (now - last_update_time < 250) return;
    last_update_time = now;

    int player_tile_x = state->player->position.x / TILE_SIZE;
    int player_tile_y = state->player->position.y / TILE_SIZE;

    int new_cx = div_floor(player_tile_x, CHUNK_SIZE);
    int new_cy = div_floor(player_tile_y, CHUNK_SIZE);

    if (new_cx == center_chunk_x && new_cy == center_chunk_y) return;

    center_chunk_x = new_cx;
    center_chunk_y = new_cy;

    update_chunks_around_player(state, player_tile_x, player_tile_y);
}

// BUG Not used?
void update_chunks_if_needed(GameState* state,
                             int center_tile_x,
                             int center_tile_y,
                             int* last_chunk_x,
                             int* last_chunk_y) {
    int buffer = CHUNK_SIZE / 4;
    int biased_x = center_tile_x > 0 ? center_tile_x - buffer : center_tile_x + buffer;
    int biased_y = center_tile_y > 0 ? center_tile_y - buffer : center_tile_y + buffer;

    int current_chunk_x = div_floor(biased_x, CHUNK_SIZE);
    int current_chunk_y = div_floor(biased_y, CHUNK_SIZE);

    if (current_chunk_x != *last_chunk_x || current_chunk_y != *last_chunk_y) {
        update_chunk_grid(state);
        *last_chunk_x = current_chunk_x;
        *last_chunk_y = current_chunk_y;
    }
}

void draw_chunk_grid_gl(float cam_x, float cam_y) {

    if (!atlas_terrain_texture.id) {
        SDL_Log("Terrain atlas not loaded, skipping draw_chunk_grid");
        return;
    }

    // WORLD-SPACE camera rectangle
    float cam_left   = -cam_x;
    float cam_top    = -cam_y;
    float cam_right  = cam_left + WINDOW_WIDTH;
    float cam_bottom = cam_top  + WINDOW_HEIGHT;

    // Convert to TILE coordinates
    int tile_left   = div_floor((int)cam_left,   TILE_SIZE) - 1;
    int tile_right  = div_floor((int)cam_right,  TILE_SIZE) + 1;
    int tile_top    = div_floor((int)cam_top,    TILE_SIZE) - 1;
    int tile_bottom = div_floor((int)cam_bottom, TILE_SIZE) + 1;

    for (int y = tile_top; y <= tile_bottom; y++) {
        for (int x = tile_left; x <= tile_right; x++) {

            int cx = div_floor(x, CHUNK_SIZE);
            int cy = div_floor(y, CHUNK_SIZE);

            int lx = (x % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;
            int ly = (y % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;

            Chunk* chunk = find_chunk(cx, cy);
            if (!chunk) continue;
            if (chunk->suppress_outside_rendering) continue;

            Tile* tile = get_tile_fast(chunk, lx, ly);
            if (!tile) continue;

            // WORLD-SPACE tile position
            int world_x = x * TILE_SIZE;
            int world_y = y * TILE_SIZE;

            render_ground_tile_gl(tile->terrain_type, world_x, world_y, x, y);
        }
    }
}

void* get_chunk_at(int world_tile_x, int world_tile_y) {
    int chunk_x = div_floor(world_tile_x, CHUNK_SIZE);
    int chunk_y = div_floor(world_tile_y, CHUNK_SIZE);
    return (void*)find_chunk(chunk_x, chunk_y);
}

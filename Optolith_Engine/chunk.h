
// chunk.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "game_state.h"

void update_chunk_grid(GameState* state);

void update_chunks_if_needed(GameState* state,
                             int center_tile_x,
                             int center_tile_y,
                             int* last_chunk_x,
                             int* last_chunk_y);

void draw_chunk_grid_gl(float cam_x, float cam_y);

void* get_chunk_at(int world_tile_x, int world_tile_y);

void reset_chunk_center(void);


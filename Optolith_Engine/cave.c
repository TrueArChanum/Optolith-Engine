
//  cave.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "cave.h"
#include "math_utils.h"  // for world_rng and rng_range
#include "chunk_manager.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#undef E
#undef o
#undef I
#undef i
#undef k
#undef m
#undef N
#undef n
#undef P
#undef p
#undef q
#undef t
#undef u
#undef v
#undef c
#undef y
#undef x

// 🗿 Handcrafted cave layout
#define E 'E'  // Cave Floor
#define o 'o'  // Cave Floor alt
#define I 'I'  // Wall lower top
#define i 'i'  // Wall lower bottom
#define k 'k'  // Wall lower bottom left
#define m 'm'  // Wall lower bottom right
#define N 'N'  // Wall upper top
#define n 'n'  // Wall upper bottom
#define P 'P'  // Wall upper passable
#define p 'p'  // Wall upper left/right
#define q 'q'  // Wall upper corner TL
#define t 't'  // Wall upper corner TR
#define u 'u'  // Wall upper corner BL
#define v 'v'  // Wall upper corner BR
#define c 'c'  // Stairs up, ENTRANCE_OUT
#define y 'y'  // Stairs down, ENTRANCE_IN
#define x 'x'  // Water (fallback)

CaveTileMapping cave_mappings[] = {

    { 'E', CAVE_FLOOR, {
        {
            { { 102, false, false }, { 103, false, false }, { 104, false, false } },
            { { 102, false, false }, { 103, false, false }, { 104, false, false } },
            { { 102, false, false }, { 103, false, false }, { 104, false, false } }
        }
    }},
    { 'o', CAVE_FLOOR_ALT, {  // TODO more floor types!
        {
            { { 54, false, false }, { 55, false, false }, { 56, false, false } },
            { { 70, false, false }, { 71, false, false }, { 72, false, false } },
            { { 86, false, false }, { 87, false, false }, { 88, false, false } }
        }
    }},
    { 'I', CAVE_WALL_LOWER_TOP, {   // TODO ... rename all Walls? and fill out....
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'i', CAVE_WALL_LOWER_BOTTOM, {
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'k', CAVE_WALL_LOWER_BOTTOM_LEFT, {
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'm', CAVE_WALL_LOWER_BOTTOM_RIGHT, {
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'N', CAVE_WALL_UPPER_TOP, {
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'n', CAVE_WALL_UPPER_BOTTOM, {
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'P', CAVE_WALL_UPPER_PASSABLE, {  // NOTE: "Doorbeam?"
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'p', CAVE_WALL_UPPER_LEFT_OR_RIGHT, {
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'q', CAVE_WALL_UPPER_CORNER_TOP_LEFT, {
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 't', CAVE_WALL_UPPER_CORNER_TOP_RIGHT, {
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'u', CAVE_WALL_UPPER_CORNER_BOTTOM_LEFT, {
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'v', CAVE_WALL_UPPER_CORNER_BOTTOM_RIGHT, {
        {
            { { 220, false, false }, { 221, false, false }, { 222, false, false } },
            { { 236, false, false }, { 237, false, false }, { 238, false, false } },
            { { 252, false, false }, { 253, false, false }, { 254, false, false } }
        }
    }},
    { 'c', CAVE_ENTRANCE_OUT, {
        {
            { { 6, false, false }, { 7, false, false }, { 6, true, false } },
            { { 22, false, false }, { 23, false, false }, { 22, true, false } },
            { { 38, false, false }, { 39, false, false }, { 38, true, false } }
        }
    }},
    { 'y', CAVE_ENTRANCE_IN, {
        {
            { { 6, false, false }, { 7, false, false }, { 6, true, false } },
            { { 22, false, false }, { 23, false, false }, { 22, true, false } },
            { { 38, false, false }, { 39, false, false }, { 38, true, false } }
        }
    }},
    { 'x', CAVE_WATER, { // TODO more water types...
        {
            { { 20, false, false }, { 21, false, false }, { 20, false, false } },
            { { 20, false, false }, { 21, false, false }, { 20, false, false } },
            { { 20, false, false }, { 21, false, false }, { 20, false, false } }
        }
    }},
};

size_t cave_mappings_size = sizeof(cave_mappings) / sizeof(cave_mappings[0]);

// 🗿 Handcrafted cave layout
const char handcrafted_cave_grid[CHUNK_SIZE][CHUNK_SIZE] = {

    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, q, N, N, N, N, N, t, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, p, I, I, c, I, I, p, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, p, E, E, E, E, E, p, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, p, E, E, E, E, E, p, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, p, E, E, E, E, E, p, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, p, E, E, y, E, E, p, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, p, E, E, E, E, E, p, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, u, i, i, E, i, i, v, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, k, n, n, E, n, n, m, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x },
    { x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x }

};

#undef E
#undef o
#undef I
#undef i
#undef k
#undef m
#undef N
#undef n
#undef P
#undef p
#undef q
#undef t
#undef u
#undef v
#undef c
#undef y
#undef x

void cave_get_default_visual(CaveTileType type, TileVisual* visual) {
    for (size_t idx = 0; idx < sizeof(cave_mappings) / sizeof(cave_mappings[0]); idx++) {
        if (cave_mappings[idx].type == type) {
            *visual = cave_mappings[idx].visual;
            return;
        }
    }

    // Fallback: empty tile
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            visual->sub_tiles[row][col] = (SubTile){
                .atlas_index = 0,
                .flip_horizontal = false,
                .flip_vertical = false
            };
        }
    }
}

HouseTileType cave_tile_to_warp_type(CaveTileType type) {
    switch (type) {
        // 🚪 Entrances
        case CAVE_ENTRANCE_IN:  return STAIR_DOWN;
        case CAVE_ENTRANCE_OUT: return STAIR_UP;

        // 🧱 Lower walls
        case CAVE_WALL_LOWER_TOP:          return HOUSE_WALL_LOWER_TOP;
        case CAVE_WALL_LOWER_BOTTOM:       return HOUSE_WALL_LOWER_BOTTOM;
        case CAVE_WALL_LOWER_BOTTOM_LEFT:  return HOUSE_WALL_LOWER_BOTTOM_LEFT;
        case CAVE_WALL_LOWER_BOTTOM_RIGHT: return HOUSE_WALL_LOWER_BOTTOM_RIGHT;

        // 🧱 Upper walls
        case CAVE_WALL_UPPER_TOP:               return HOUSE_WALL_UPPER_TOP;
        case CAVE_WALL_UPPER_BOTTOM:            return HOUSE_WALL_UPPER_BOTTOM;
        case CAVE_WALL_UPPER_PASSABLE:          return HOUSE_WALL_UPPER_PASSABLE;
        case CAVE_WALL_UPPER_LEFT_OR_RIGHT:     return HOUSE_WALL_UPPER_LEFT_OR_RIGHT;
        case CAVE_WALL_UPPER_CORNER_TOP_LEFT:   return HOUSE_WALL_UPPER_CORNER_TOP_LEFT;
        case CAVE_WALL_UPPER_CORNER_TOP_RIGHT:  return HOUSE_WALL_UPPER_CORNER_TOP_RIGHT;
        case CAVE_WALL_UPPER_CORNER_BOTTOM_LEFT:return HOUSE_WALL_UPPER_CORNER_BOTTOM_LEFT;
        case CAVE_WALL_UPPER_CORNER_BOTTOM_RIGHT:return HOUSE_WALL_UPPER_CORNER_BOTTOM_RIGHT;

        // 🌊 Water and floor
        //case CAVE_WATER:        return HOUSE_FLOOR;
        case CAVE_WATER:          return HOUSE_WATER;

        case CAVE_FLOOR:        return HOUSE_FLOOR;
        case CAVE_FLOOR_ALT:    return HOUSE_FLOOR_ALT;

        // 🕳️ Visual-only roof masking
        case CAVE_ROOF_VOID_CAP:return HOUSE_ROOF_VOID_CAP;

        default: return HOUSE_FLOOR;  // fallback
    }
}

static void generate_cave_level(EditorChunk* chunk, CaveLevelMeta* meta, int level, int max_level) {
    // 🧱 Fill entire chunk with walls
    for (int y = 0; y < CHUNK_SIZE; y++) {
        for (int x = 0; x < CHUNK_SIZE; x++) {
            chunk->tiles[y][x].kind = TILE_HOUSE;
            chunk->tiles[y][x].data.house.house_type = cave_tile_to_warp_type(CAVE_WALL_LOWER_TOP);
            cave_get_default_visual(CAVE_WALL_LOWER_TOP, &chunk->tiles[y][x].data.house.tagged_visual.visual);
            chunk->tiles[y][x].data.house.tagged_visual.source = VISUAL_SOURCE_CAVE;
        }
    }

    // 🕳️ Carve out a random walk floor path
    int px = CHUNK_SIZE / 2;
    int py = CHUNK_SIZE / 2;
    for (int i = 0; i < 300; i++) {
        chunk->tiles[py][px].data.house.house_type = cave_tile_to_warp_type(CAVE_FLOOR);
        cave_get_default_visual(CAVE_FLOOR, &chunk->tiles[py][px].data.house.tagged_visual.visual);
        chunk->tiles[py][px].data.house.tagged_visual.source = VISUAL_SOURCE_CAVE;

        int dir = rng_range(&world_rng, 4);
        if (dir == 0 && px > 1) px--;
        if (dir == 1 && px < CHUNK_SIZE - 2) px++;
        if (dir == 2 && py > 1) py--;
        if (dir == 3 && py < CHUNK_SIZE - 2) py++;
    }

    // 🪜 Place STAIR_UP at last carved position
    chunk->tiles[py][px].data.house.house_type = cave_tile_to_warp_type(CAVE_ENTRANCE_OUT);
    cave_get_default_visual(CAVE_ENTRANCE_OUT, &chunk->tiles[py][px].data.house.tagged_visual.visual);
    chunk->tiles[py][px].data.house.tagged_visual.source = VISUAL_SOURCE_CAVE;
    meta->up.x = px;
    meta->up.y = py;

    // 📏 Conditionally place STAIR_DOWN if not deepest level
    if (level < max_level - 1) {
        int max_dist_sq = -1;
        int best_x = -1;
        int best_y = -1;

        for (int y = 0; y < CHUNK_SIZE; y++) {
            for (int x = 0; x < CHUNK_SIZE; x++) {
                HouseTileType type = chunk->tiles[y][x].data.house.house_type;
                if (type == HOUSE_FLOOR || type == HOUSE_FLOOR_ALT) {
                    int dx = x - px;
                    int dy = y - py;
                    int dist_sq = dx * dx + dy * dy;
                    if (dist_sq > max_dist_sq) {
                        max_dist_sq = dist_sq;
                        best_x = x;
                        best_y = y;
                    }
                }
            }
        }

        if (best_x != -1 && best_y != -1) {
            chunk->tiles[best_y][best_x].data.house.house_type = cave_tile_to_warp_type(CAVE_ENTRANCE_IN);
            cave_get_default_visual(CAVE_ENTRANCE_IN, &chunk->tiles[best_y][best_x].data.house.tagged_visual.visual);
            chunk->tiles[best_y][best_x].data.house.tagged_visual.source = VISUAL_SOURCE_CAVE;
            meta->down.x = best_x;
            meta->down.y = best_y;
        }
    } else {
        // 🚫 No STAIR_DOWN in deepest level
        meta->down.x = -1;
        meta->down.y = -1;
    }
}

void generate_all_cave_levels(GameState* state) {
    for (int i = 1; i < MAX_CAVE_LEVELS; i++) {
        EditorChunk chunk = {0};
        generate_cave_level(&chunk, &state->cave_meta[i], i, MAX_CAVE_LEVELS);  // ✅ Pass level info

        House* cave = house_create();
        int chunk_x = 200 + i;  // Reserve chunks 201, 202, 203
        int chunk_y = 200;
        int base_x = chunk_x * CHUNK_SIZE;
        int base_y = chunk_y * CHUNK_SIZE;

        // Apply chunk to house at world offset
        chunk_apply_to_house(&chunk, cave, base_x, base_y);
        house_enable_darkness(cave);  // Optional: enable darkness rendering

        Chunk* cave_chunk = find_chunk(chunk_x, chunk_y);
        if (!cave_chunk) {
            for (int j = 0; j < CHUNK_POOL_SIZE; j++) {
                Chunk* candidate = &chunk_pool[j];
                if (!candidate->valid) {
                    generate_chunk(candidate, chunk_x, chunk_y, state, calculate_weights_for_position(chunk_x, chunk_y));
                    candidate->valid = true;
                    candidate->world_chunk_x = chunk_x;
                    candidate->world_chunk_y = chunk_y;
                    cave_chunk = candidate;
                    break;
                }
            }
        }
        if (cave_chunk) {
            cave_chunk->is_handcrafted = true;
        }

        // Offset stair positions to world coordinates
        state->cave_meta[i].up.x += base_x;
        state->cave_meta[i].up.y += base_y;
        state->cave_meta[i].down.x += base_x;
        state->cave_meta[i].down.y += base_y;

        state->cave_levels[i] = cave;

        printf("🕳️ Generated procedural cave level %d at chunk (%d, %d)\n", i, chunk_x, chunk_y);
    }
}

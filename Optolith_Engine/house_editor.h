
// house_editor.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "house.h"
#include "chunk_types.h"  // ✅ Use your real Chunk definition
#include "terrain_types.h"

#define HOUSE_EDITOR_CHUNK_SIZE CHUNK_SIZE  // Use your global chunk size

typedef enum {
    TILE_TERRAIN,  // Use TerrainType inside
    TILE_HOUSE     // 🏠 Special marker for house tiles
} EditorTileKind;

typedef struct {
    EditorTileKind kind;
    union {
        TerrainType terrain;
        struct {
            HouseTileType house_type;
            TaggedVisual tagged_visual;
        } house;
    } data;
} EditorTile;

// 🔠 Mapping of characters to house tile types and visuals
typedef struct {
    char c;
    HouseTileType type;
    TileVisual visual;
} HouseTileMapping;

// 🧱 Editor chunk wrapper (only used during editing)
typedef struct {
    EditorTile tiles[HOUSE_EDITOR_CHUNK_SIZE][HOUSE_EDITOR_CHUNK_SIZE];
} EditorChunk;

extern const char handcrafted_house_grid[HOUSE_EDITOR_CHUNK_SIZE][HOUSE_EDITOR_CHUNK_SIZE];
extern const char handcrafted_basement_grid[HOUSE_EDITOR_CHUNK_SIZE][HOUSE_EDITOR_CHUNK_SIZE];

// 🖼️ Visual helpers
void chunk_get_default_house_visual(HouseTileType type, TileVisual* visual);

// 🧩 Load/save from char grid
bool chunk_load_from_chars(EditorChunk* chunk, const char grid[HOUSE_EDITOR_CHUNK_SIZE][HOUSE_EDITOR_CHUNK_SIZE]);
void chunk_save_to_chars(const EditorChunk* chunk, char grid[HOUSE_EDITOR_CHUNK_SIZE][HOUSE_EDITOR_CHUNK_SIZE]);

// 🏗️ Apply to runtime House object
void chunk_apply_to_house(const EditorChunk* chunk, House* house, int offset_x, int offset_y);
void chunk_apply_to_terrain(const EditorChunk* editor_chunk, int offset_x, int offset_y);

// ✅ Validation
bool chunk_validate_house(const EditorChunk* chunk);

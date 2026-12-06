
// house.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {  HOUSE_SUBTILE_GRID      =   3};

// Forward declaration to avoid circular include
typedef struct GameState GameState;

typedef enum {

    HOUSE_FLOOR,
    HOUSE_FLOOR_ALT,
    HOUSE_WALL_LOWER_TOP,
    HOUSE_WALL_LOWER_BOTTOM,
    HOUSE_WALL_LOWER_BOTTOM_LEFT,
    HOUSE_WALL_LOWER_BOTTOM_RIGHT,
    HOUSE_WALL_UPPER_TOP,
    HOUSE_WALL_UPPER_BOTTOM,
    HOUSE_WALL_UPPER_PASSABLE,
    HOUSE_WALL_UPPER_LEFT_OR_RIGHT,
    HOUSE_WALL_UPPER_CORNER_TOP_LEFT,
    HOUSE_WALL_UPPER_CORNER_TOP_RIGHT,
    HOUSE_WALL_UPPER_CORNER_BOTTOM_LEFT,
    HOUSE_WALL_UPPER_CORNER_BOTTOM_RIGHT,
    HOUSE_DOOR,

    STAIR_UP,
    STAIR_DOWN,

    HOUSE_ROOF_CENTRE,
    HOUSE_ROOF_TOP,
    HOUSE_ROOF_BOTTOM,
    HOUSE_ROOF_LEFT,
    HOUSE_ROOF_RIGHT,
    HOUSE_ROOF_CORNER_TOP_LEFT,
    HOUSE_ROOF_CORNER_TOP_RIGHT,
    HOUSE_ROOF_CORNER_BOTTOM_LEFT,
    HOUSE_ROOF_CORNER_BOTTOM_RIGHT,

    HOUSE_WATER,  // 🌊 Visual-only, non-warpable

    HOUSE_ROOF_VOID_CAP // 🕳️ for visual-only masking

} HouseTileType;

typedef struct {
    uint8_t atlas_index;       // Index in 16x16 atlas grid (0-255)
    bool flip_horizontal;
    bool flip_vertical;
} SubTile;

typedef struct {
    SubTile sub_tiles[HOUSE_SUBTILE_GRID][HOUSE_SUBTILE_GRID]; // 3x3 grid for 24x24 tile
} TileVisual;

typedef enum {
    VISUAL_SOURCE_HOUSE,
    VISUAL_SOURCE_CAVE
} VisualSource;

typedef struct {
    TileVisual visual;
    VisualSource source;
} TaggedVisual;

typedef struct {
    int x, y;
    HouseTileType type;
    TileVisual visual;
    VisualSource source;
} HouseTile;

struct House {
    HouseTile* tiles;
    int num_tiles;
    int tiles_capacity;

    HouseTile* roof_tiles;
    int num_roof_tiles;
    int roof_tiles_capacity;

    bool roof_visible;
    bool player_inside;
    int last_player_x;
    int last_player_y;

    bool enable_darkness;  // 🌑 Enables darkness mask rendering

};

typedef struct House House;

// 🧱 House lifecycle
House* house_create(void);
void house_destroy(House* house);

// 🧱 Tile placement
void house_add_tiles(House* house, int count, const int* x, const int* y,
                     const HouseTileType* types, const TaggedVisual* tagged_visuals);

bool house_add_tile(House* house, int x, int y, HouseTileType type, const TileVisual* visual, VisualSource source);

bool house_add_roof_tile(House* house, int x, int y, HouseTileType type, const TileVisual* visual);
void house_generate_roof_fixed(House* house, int center_x, int center_y);

HouseTile* find_tile(const House* house, int x, int y);
HouseTile* find_roof_tile(const House* house, int x, int y);

void house_generate_void_roof_cap(House* house, int center_x, int center_y);

// 🧭 Player interaction
void house_update(House* house, GameState* state, int px, int py);

bool house_is_door_unopened(const House* house, int x, int y);

bool house_is_roof_visible(const House* house);
bool house_is_player_inside(const House* house);

bool is_position_inside(const House* house, int x, int y);

// 🚧 Collision and logic
bool house_is_blocking(const House* house, int world_x, int world_y);

// 🖼️ Rendering support
const TileVisual* house_get_visual(const House* house, int world_x, int world_y);
void house_get_default_visual(TileVisual* visual);

void house_enable_darkness(House* house);

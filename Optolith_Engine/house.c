// 🧠 nasty BUG: Cosmetic roof & day_n_night bug after warp
// When warping into a house with a roof, the roof doesn't hide immediately.
// It only turns off after the player moves once.
// Tried force_roof_override, suppress_transition_once, skip_next_house_update — none worked reliably.
// Likely caused by timing mismatch between manual update and scheduled tick.
// Doesn't break gameplay, just blocks vision for a moment.
// Future me: if you're feeling brave (or bored), try syncing last_player_x/y more aggressively or refactor roof logic.
// Or just accept it as a charming quirk of the engine 😎
// Removed get_active_house() for now — not used after roof logic cleanup
// Easy to re-add if needed for future features (e.g. context-aware UI, music, etc.)
// Also tried forcing house_update() immediately after warp and resetting last_player_x/y — still no effect.
// Even render-time sync via force_house_sync flag failed to resolve it reliably.


// BUG flip order lower wall TOP; need ALT art for that! (90° flipped?)

// BUG Walls -> should block Projectiles/Targeting!
// BUG @renderer: Walls should NOT block HUD & zeigeZustand NOTE big issue! kinda need to "split" the renderer into two parts: Units & HUD?

// TODO Shadow FX inside the House (near Doorbeam / right Wall)
// TODO add furniture... :O

// house.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "game_state.h"
#include "house.h"
#include "house_editor.h"
#include "SDL.h"
#include "stairs.h"

// 🖼️ Default visual: all sub-tiles use atlas_index 0
void house_get_default_visual(TileVisual* visual) {
    for (int y = 0; y < HOUSE_SUBTILE_GRID; y++) {
        for (int x = 0; x < HOUSE_SUBTILE_GRID; x++) {
            visual->sub_tiles[y][x] = (SubTile){
                .atlas_index = 0,
                .flip_horizontal = false,
                .flip_vertical = false
            };
        }
    }
}

// ✅ Validate visual; kinda redundant with 256 Atlas...
static bool is_valid_visual(const TileVisual* visual) {
    (void)visual;  // suppress unused parameter warning
    return true;   // trust the input, no validation needed
}

// 🔍 Compare tiles by position
static int tile_compare(const void* a, const void* b) {
    const HouseTile* ta = (const HouseTile*)a;
    const HouseTile* tb = (const HouseTile*)b;
    if (ta->x != tb->x) return ta->x - tb->x;
    return ta->y - tb->y;
}


// 🔍 Binary search for tile
HouseTile* find_tile(const House* house, int x, int y) {
    if (!house || !house->tiles || house->num_tiles <= 0) return NULL;
    HouseTile key = { .x = x, .y = y };
    return bsearch(&key, house->tiles, (size_t)house->num_tiles,
                   sizeof(HouseTile), tile_compare);
}

HouseTile* find_roof_tile(const House* house, int x, int y) {
    if (!house || house->num_roof_tiles == 0) return NULL;
    for (int i = 0; i < house->num_roof_tiles; i++) {
        if (house->roof_tiles[i].x == x && house->roof_tiles[i].y == y) {
            return &house->roof_tiles[i];
        }
    }
    return NULL;
}

static bool is_tile_warp_trigger(HouseTileType type) {
    return type == STAIR_UP || type == STAIR_DOWN;
}

// 🧭 Position logic
bool is_position_inside(const House* house, int x, int y) {
    HouseTile* tile = find_tile(house, x, y);
    if (!tile) return false;

    switch (tile->type) {
        case HOUSE_FLOOR:
        case HOUSE_FLOOR_ALT:
        case HOUSE_WALL_UPPER_PASSABLE:
        case HOUSE_DOOR:
            return true;
        default:
            return is_tile_warp_trigger(tile->type);
    }
}

static bool is_in_handcrafted_cave_area(GameState* state, int x, int y) {
    return state->is_in_handcrafted_cave &&
    x >= 255 * CHUNK_SIZE && x < 256 * CHUNK_SIZE &&
    y >= 254 * CHUNK_SIZE && y < 255 * CHUNK_SIZE;
}

static bool is_in_procedural_cave_area(GameState* state, int x, int y) {
    if (!state->is_in_cave || state->current_cave_level < 1 || state->current_cave_level >= MAX_CAVE_LEVELS) {
        return false;
    }

    int chunk_x = 200 + state->current_cave_level;
    int chunk_y = 200;

    int min_x = chunk_x * CHUNK_SIZE;
    int max_x = (chunk_x + 1) * CHUNK_SIZE;
    int min_y = chunk_y * CHUNK_SIZE;
    int max_y = (chunk_y + 1) * CHUNK_SIZE;

    return x >= min_x && x < max_x && y >= min_y && y < max_y;
}

// 🏗️ Create house
House* house_create(void) {
    House* house = malloc(sizeof(House));
    if (!house) return NULL;

    house->tiles = NULL;
    house->num_tiles = 0;
    house->tiles_capacity = 0;

    house->roof_tiles = NULL;
    house->num_roof_tiles = 0;
    house->roof_tiles_capacity = 0;

    house->roof_visible = true;
    house->player_inside = false;
    house->last_player_x = -1;
    house->last_player_y = -1;

    return house;
}

// 🧹 Destroy house and free all tile memory
void house_destroy(House* house) {
    if (!house) return;
    free(house->tiles);
    free(house->roof_tiles);
    free(house);
}

// ➕ Add single tile with source tagging
bool house_add_tile(House* house, int x, int y, HouseTileType type, const TileVisual* visual, VisualSource source) {
    if (!house) return false;

    TileVisual valid_visual;
    if (!visual || !is_valid_visual(visual)) {
        house_get_default_visual(&valid_visual);
    } else {
        valid_visual = *visual;
    }

    HouseTile* existing = find_tile(house, x, y);
    if (existing) {
        existing->type = type;
        existing->visual = valid_visual;
        existing->source = source;
        return true;
    }

    if (house->num_tiles >= house->tiles_capacity) {
        int new_cap = house->tiles_capacity == 0 ? 16 : house->tiles_capacity * 2;
        HouseTile* new_tiles = realloc(house->tiles, new_cap * sizeof(HouseTile));
        if (!new_tiles) return false;
        house->tiles = new_tiles;
        house->tiles_capacity = new_cap;
    }

    house->tiles[house->num_tiles++] = (HouseTile){
        .x = x,
        .y = y,
        .type = type,
        .visual = valid_visual,
        .source = source
    };

    qsort(house->tiles, house->num_tiles, sizeof(HouseTile), tile_compare);
    return true;
}

// ➕ Add multiple tiles with source tagging
void house_add_tiles(House* house, int count, const int* x, const int* y,
                     const HouseTileType* types, const TaggedVisual* tagged_visuals) {
    if (!house || count <= 0) return;
    for (int i = 0; i < count; i++) {
        const TileVisual* visual = tagged_visuals ? &tagged_visuals[i].visual : NULL;
        VisualSource source = tagged_visuals ? tagged_visuals[i].source : VISUAL_SOURCE_HOUSE;
        house_add_tile(house, x[i], y[i], types[i], visual, source);
    }
}

static HouseTileType determine_roof_type(const House* house, int x, int y) {
    bool has_north = find_tile(house, x, y - 1);
    bool has_south = find_tile(house, x, y + 1);
    bool has_west  = find_tile(house, x - 1, y);
    bool has_east  = find_tile(house, x + 1, y);

    if (has_north && has_south && has_east && has_west) return HOUSE_ROOF_CENTRE;
    if (!has_north && has_east && has_west) return HOUSE_ROOF_TOP;
    if (!has_south && has_east && has_west) return HOUSE_ROOF_BOTTOM;
    if (!has_west && has_north && has_south) return HOUSE_ROOF_LEFT;
    if (!has_east && has_north && has_south) return HOUSE_ROOF_RIGHT;

    if (!has_north && !has_west) return HOUSE_ROOF_CORNER_TOP_LEFT;
    if (!has_north && !has_east) return HOUSE_ROOF_CORNER_TOP_RIGHT;
    if (!has_south && !has_west) return HOUSE_ROOF_CORNER_BOTTOM_LEFT;
    if (!has_south && !has_east) return HOUSE_ROOF_CORNER_BOTTOM_RIGHT;

    return HOUSE_ROOF_CENTRE; // fallback
}

bool house_add_roof_tile(House* house, int x, int y, HouseTileType type, const TileVisual* visual) {
    if (!house) return false;

    if (house->num_roof_tiles >= house->roof_tiles_capacity) {
        int new_cap = house->roof_tiles_capacity == 0 ? 16 : house->roof_tiles_capacity * 2;
        HouseTile* new_tiles = realloc(house->roof_tiles, new_cap * sizeof(HouseTile));
        if (!new_tiles) return false;
        house->roof_tiles = new_tiles;
        house->roof_tiles_capacity = new_cap;
    }

    house->roof_tiles[house->num_roof_tiles++] = (HouseTile){
        .x = x, .y = y, .type = type, .visual = *visual
    };

    return true;
}

static void get_roof_blend_left(TileVisual* visual) {
    *visual = (TileVisual){
        .sub_tiles = {
            { {138, false, false}, {139, false, false}, {138, false, false} },  //TODO make roof prettier...
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {201, true, false}, {69, false, false}, {69, false, false} }
        }
    };
}

static void get_roof_blend_right(TileVisual* visual) {
    *visual = (TileVisual){
        .sub_tiles = {
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {69, false, false}, {69, false, false}, {201, false, false} }
        }
    };
}

static void get_roof_blend_middle(TileVisual* visual) {
    *visual = (TileVisual){
        .sub_tiles = {
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {69, false, false}, {69, false, false}, {69, false, false} }
        }
    };
}

void house_generate_roof_fixed(House* house, int center_x, int center_y) {
    if (!house) return;

    const int roof_half_width = 3;   // 7 tiles wide → radius 3
    const int roof_half_height = 3;  // 8 tiles tall → radius 3 + 1

    for (int dy = -roof_half_height; dy <= roof_half_height + 1; dy++) {
        for (int dx = -roof_half_width; dx <= roof_half_width; dx++) {
            int x = center_x + dx;
            int y = center_y + dy;

            if (find_roof_tile(house, x, y)) continue;

            HouseTileType roof_type = determine_roof_type(house, x, y);
            TileVisual visual;

            if (dy == roof_half_height + 1) {
                // bottom row: assign corner or middle blend
                if (dx == -roof_half_width) {
                    get_roof_blend_left(&visual);
                } else if (dx == roof_half_width) {
                    get_roof_blend_right(&visual);
                } else {
                    get_roof_blend_middle(&visual);
                }
            } else {
                chunk_get_default_house_visual(roof_type, &visual);
            }

            house_add_roof_tile(house, x, y, roof_type, &visual);
        }
    }

    printf("✅ 7×8 roof generation complete — added %d roof tiles\n", house->num_roof_tiles);
}

static bool house_is_door_at(const House* house, int x, int y) {
    HouseTile* tile = find_tile(house, x, y);
    return tile && tile->type == HOUSE_DOOR;
}

static void house_open_door(House* house, int x, int y) {
    if (!house) return;

    HouseTile* tile = find_tile(house, x, y);
    if (!tile || tile->type != HOUSE_DOOR) return;

    tile->type = HOUSE_FLOOR;

    // Optional: update visual to match floor
    TileVisual floor_visual;
    chunk_get_default_house_visual(HOUSE_FLOOR, &floor_visual);
    tile->visual = floor_visual;
}

bool house_is_door_unopened(const House* house, int x, int y) {
    HouseTile* tile = find_tile(house, x, y);
    return tile && tile->type == HOUSE_DOOR;
}

// 🧭 Update player position
void house_update(House* house, GameState* state, int px, int py) {
    if (!house) return;

    // 🚪 Door trigger logic
    if (house_is_door_at(house, px, py)) {
        house_open_door(house, px, py);
        play_sound("fist_punch");
        play_sound("door");
    }

    // 🧭 Stair logic
    HouseTile* tile = find_tile(house, px, py);
    bool is_stair = tile && is_tile_warp_trigger(tile->type);

    if (is_stair) {
        if (!state->stair_cooldown ||
            px != state->last_stair_x || py != state->last_stair_y) {

            // ✅ Set cooldown before triggering sound or warp
            state->stair_cooldown = true;
        state->last_stair_x = px;
        state->last_stair_y = py;

        // ✅ Only play sound if warp is not already active
        if (!state->warp_active) {
            play_sound("stairs");
        }

        // 🧭 Debug cave context
        if (is_in_handcrafted_cave_area(state, px, py)) {
            printf("🧭 Player is in handcrafted cave at (%d, %d)\n", px, py);
        } else if (is_in_procedural_cave_area(state, px, py)) {
            printf("🧭 Player is in procedural cave level %d at (%d, %d)\n", state->current_cave_level, px, py);
        }

        // ✅ Start warp delay (non-blocking)
        start_warp_delay(state, tile->type, px, py);
            }
    } else {
        state->stair_cooldown = false;
    }

    // 🏠 Roof visibility logic
    bool old_inside = is_position_inside(house, house->last_player_x, house->last_player_y);
    bool new_inside = is_position_inside(house, px, py);

    if (!old_inside && new_inside) {
        house->roof_visible = false;
    } else if (old_inside && !new_inside) {
        house->roof_visible = true;
    }

    house->player_inside = new_inside;
    house->last_player_x = px;
    house->last_player_y = py;
}

// 🚧 Logic
bool house_is_roof_visible(const House* house) {
    return house ? house->roof_visible : true;
}

bool house_is_player_inside(const House* house) {
    return house ? house->player_inside : false;
}

bool house_is_blocking(const House* house, int x, int y) {
    if (!house) return false;

    HouseTile* tile = find_tile(house, x, y);
    if (!tile) return false;

    switch (tile->type) {
        // 🧱 Lower walls
        case HOUSE_WALL_LOWER_TOP:
        case HOUSE_WALL_LOWER_BOTTOM:
        case HOUSE_WALL_LOWER_BOTTOM_LEFT:
        case HOUSE_WALL_LOWER_BOTTOM_RIGHT:

            // 🧱 Upper walls
        case HOUSE_WALL_UPPER_TOP:
        case HOUSE_WALL_UPPER_BOTTOM:
        case HOUSE_WALL_UPPER_LEFT_OR_RIGHT:
        case HOUSE_WALL_UPPER_CORNER_TOP_LEFT:
        case HOUSE_WALL_UPPER_CORNER_TOP_RIGHT:
        case HOUSE_WALL_UPPER_CORNER_BOTTOM_LEFT:
        case HOUSE_WALL_UPPER_CORNER_BOTTOM_RIGHT:

            return true;

            // 🌊 Optional: block water if needed
            case HOUSE_WATER:
                 return true;

        default:
            return false;
    }
}

// 🖼️ Visual lookup
const TileVisual* house_get_visual(const House* house, int x, int y) {
    static TileVisual fallback;
    house_get_default_visual(&fallback);
    if (!house) return &fallback;

    // ✅ Only return roof visual if roof is visible
    if (house->roof_visible) {
        HouseTile* roof_tile = find_roof_tile(house, x, y);
        if (roof_tile) return &roof_tile->visual;
    }

    HouseTile* tile = find_tile(house, x, y);
    return tile ? &tile->visual : &fallback;
}

static void get_void_tile_visual(TileVisual* visual) {
    *visual = (TileVisual){
        .sub_tiles = {
            { {70, false, false}, {70, false, false}, {70, false, false} },
            { {70, false, false}, {70, false, false}, {70, false, false} },
            { {70, false, false}, {70, false, false}, {70, false, false} }
        }
    };
}

void house_generate_void_roof_cap(House* house, int center_x, int center_y) {
    const int cap_half_width = 3;

    for (int dx = -cap_half_width; dx <= cap_half_width; dx++) {
        int x = center_x + dx;
        int y = center_y;

        TileVisual visual;
        get_void_tile_visual(&visual);  // uses sprite index 70

        house_add_roof_tile(house, x, y, HOUSE_ROOF_VOID_CAP, &visual);
    }
}

void house_enable_darkness(House* house) {
    if (house) {
        house->enable_darkness = true;
    }
}


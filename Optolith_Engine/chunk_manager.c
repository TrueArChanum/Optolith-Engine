

//TODO
// 🧠 CHUNK REUSE & DIRTY FLAG SYSTEM — READ ME, FUTURE SELF
// When reusing a chunk from chunk_pool[], make sure to:
// 1. Fully reinitialize the chunk (terrain, flags, noise, etc).
// 2. Always call register_chunk() to update the hash table.
// 3. Mark all tiles dirty so they render at least once.
// 4. Reset tile->dirty = false only after rendering.
// 5. If terrain flickers or disappears, it's likely due to dirty flags being cleared too early or not set after reuse.
// 6. If chunk_pool is exhausted, log a warning — otherwise terrain may silently fail to generate.
// Stay sharp, and may your chunks never collide 🧱✨



/*
🧼 Cleanup on RIP
Ensure:

unload_all_chunks() is called.

chunk_pool_count is reset.

chunk_hash_table is cleared.

GameState stack is properly popped or replaced.
*/





/*
// TODO later... Terrain generation RULES:
e.g. delete ROAD TILE, if spawns near WATER, HILL, FOREST, MOUNTAIN. DESERT & GRASS = fine!
      delete WATER, if spawns near ROAD, HILL, FOREST, MOUNTAIN. DESERT & GRASS = fine!

Optimization:
🧮 Math Optimizations
Upgrade	                                          Status	            Notes
🧮 Replace float falloff with fixed-point	      Not yet done	        Still using float falloff = 1.0f - dist / (radius + 1)
🧠 SIMD or integer approximations	              Not yet done	        Could be added later for performance-critical loops

📦 Chunk Pool Improvements
Upgrade	Status	Notes
🔁 Circular buffer or LRU cache	                  Not yet done	        Still using fixed-size chunk_pool[] with linear reuse
📉 Evict least-used chunks	                      Not yet done	        Eviction is based on distance only, not usage frequency

🧵 Multithreading Readiness
Upgrade	Status	Notes
🔄 Background chunk generation	                  Not yet implemented	update_chunks_around_player() is still single-threaded
🔒 Thread safety for chunk pool	                  Not yet needed	    Safe for now, but mutexes will be required if threaded
🧠 Thread-safe noise or terrain access	          Not yet needed	    Your current design is deterministic and single-threaded — good foundation
*/

//  chunk_manager.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "boulder.h"
#include "chunk_types.h"
#include "game_state.h"
#include "chunk_manager.h"
#include "terrain_types.h"
#include "monster_spawner.h"
#include "map.h"
#include "boss.h"
#include "tile.h"
#include "house.h"
#include "house_editor.h"
#include "cave.h"

enum {  MAX_CHUNK_COORD                 = 255,   //NOTE: basically determines the maximum "Map Size"? ~21 min Traveltime in each direction (Assumption: 5sec needed to cross a CHUNK)
        CHUNK_UPDATE_COOLDOWN_FRAMES    = 240,   // ~4s at 60fps
        MAX_CHUNK_GENERATIONS_PER_FRAME =   9 }; // 3x3
enum {  MONSTER_SALT = 9001 };   // it's over 9000!
enum {  HASH_SIZE    = 4096 };   // fixed-size hash table (HASH_SIZE = 4096) with open addressing.
enum {  PATH_LENGTH  =   32,
        PATH_WIDTH   =    1 };

#define TOMBSTONE ((Chunk*)-1)

extern const char handcrafted_house_grid[HOUSE_EDITOR_CHUNK_SIZE][HOUSE_EDITOR_CHUNK_SIZE];

extern SpriteSheet* enemy_sheet;

//open-addressed hash table with linear probing
typedef struct {
    int cx, cy;
    Chunk* chunk;
} ChunkEntry;

static ChunkEntry chunk_hash_table[HASH_SIZE];

Chunk chunk_pool[CHUNK_POOL_SIZE];
int chunk_pool_count = 0;

// Global session seed
extern unsigned int worldSeed;

// 🧭 for directionally biased Terrain Generation  NOTE: numbers need tweaking; e.g. lower all?
TerrainWeights calculate_weights_for_position(int cx, int cy) {
    TerrainWeights weights = {
        .forest   = 20,
        .hill     = 15,
        .mountain = 10,
        .water    = 5,
        .road     = 0,
        .desert   = 0
    };

    // 🌍 Directional Bias
    if (cy < 0) { // North → Ocean
        weights.water       += SDL_clamp(-cy * 4, 0, 100);
        weights.forest      -= SDL_clamp(-cy * 3, 0,  20);
        weights.hill        -= SDL_clamp(-cy * 3, 0,  15);
        weights.mountain    -= SDL_clamp(-cy * 3, 0,  10);
    }

    if (cy > 0) { // South → Desert
        weights.desert      += SDL_clamp(cy * 3, 0,  20);
        weights.road        += SDL_clamp(cy * 1, 0,  10);
        weights.water       += SDL_clamp(cy * 3, 0,  10);
        weights.forest      -= SDL_clamp(cy * 2, 0,  20);
        weights.hill        -= SDL_clamp(cy * 2, 0,  15);
        weights.mountain    -= SDL_clamp(cy * 2, 0,  10);
    }

    if (cx < 0) { // West → Hills, Forests & Mountains
        weights.hill        += SDL_clamp(-cx * 2, 0, 20);
        weights.mountain    += SDL_clamp(-cx * 2, 0, 15);
        weights.forest      += SDL_clamp(-cx * 2, 0, 25);
        weights.water       -= SDL_clamp(-cx * 2, 0,  5);
        weights.road        -= SDL_clamp(-cx * 2, 0,  5);
    }

    // 🌊 Ocean Border Fadeout
    int distance_to_edge = MAX_CHUNK_COORD - SDL_max(abs(cx), abs(cy));
    if (distance_to_edge < 55) {
        int fade_step = 55 - distance_to_edge;

        weights.water    += 5 * fade_step;
        weights.forest   -= fade_step;
        weights.hill     -= fade_step;
        weights.mountain -= fade_step;
        weights.road     -= fade_step;
        weights.desert   -= fade_step;
    }

    // 🧽 Clamp all values to avoid overflow or negative terrain weights
    weights.forest   = SDL_clamp(weights.forest,   0, 100);
    weights.hill     = SDL_clamp(weights.hill,     0, 100);
    weights.mountain = SDL_clamp(weights.mountain, 0, 100);
    weights.water    = SDL_clamp(weights.water,    0, 100);
    weights.road     = SDL_clamp(weights.road,     0, 100);
    weights.desert   = SDL_clamp(weights.desert,   0, 100);

    return weights;
}

// Fully mixed hash based on chunk coords and salt
static unsigned int chunk_rand(int chunk_x, int chunk_y, int salt) {
    unsigned int n = worldSeed;
    n ^= chunk_x * 0x27d4eb2dU;
    n ^= chunk_y * 0x165667b1U;
    n ^= salt     * 0x9e3779b9U;
    n = (n ^ (n >> 15)) * 0x85ebca6bU;
    n = (n ^ (n >> 13)) * 0xc2b2ae35U;
    n ^= (n >> 16);
    return n;
}

// Get an integer in [min,max] inclusive
static int chunk_rand_range(int chunk_x, int chunk_y, int salt, int min, int max) {
    return min + (chunk_rand(chunk_x, chunk_y, salt) % (max - min + 1));
}

void init_chunk_manager(void) {
    memset(chunk_pool, 0, sizeof(chunk_pool));
    chunk_pool_count = 0;
    memset(chunk_hash_table, 0, sizeof(chunk_hash_table));
}

static uint32_t hash_coords(int cx, int cy) {
    int64_t h = ((int64_t)cx + 10000) * 73856093 ^ ((int64_t)cy + 10000) * 19349663;
    return (uint32_t)(h % HASH_SIZE);
}

Chunk* find_chunk(int cx, int cy) {
    uint32_t h = hash_coords(cx, cy);
    for (uint32_t i = 0; i < HASH_SIZE; i++) {
        uint32_t index = (h + i) % HASH_SIZE;
        ChunkEntry* entry = &chunk_hash_table[index];

        if (!entry->chunk) return NULL;
        if (entry->chunk == TOMBSTONE) continue;
        if (entry->cx == cx && entry->cy == cy) return entry->chunk;
    }

    // Debug log for missing chunk
    printf("⚠️ find_chunk failed for (%d, %d)\n", cx, cy);
    return NULL;
}

static void register_chunk(Chunk* chunk) {
    uint32_t h = hash_coords(chunk->world_chunk_x, chunk->world_chunk_y);
    int tombstone_index = -1;

    for (uint32_t i = 0; i < HASH_SIZE; i++) {
        uint32_t index = (h + i) % HASH_SIZE;
        ChunkEntry* entry = &chunk_hash_table[index];

        // Track first tombstone for fallback
        if (entry->chunk == TOMBSTONE && tombstone_index == -1) {
            tombstone_index = index;
        }

        // If slot is empty or matches coordinates, insert here
        if (!entry->chunk || (entry->cx == chunk->world_chunk_x && entry->cy == chunk->world_chunk_y)) {
            entry->cx = chunk->world_chunk_x;
            entry->cy = chunk->world_chunk_y;
            entry->chunk = chunk;
            return;
        }
    }

    // Use tombstone slot if available
    if (tombstone_index != -1) {
        ChunkEntry* entry = &chunk_hash_table[tombstone_index];
        entry->cx = chunk->world_chunk_x;
        entry->cy = chunk->world_chunk_y;
        entry->chunk = chunk;
        return;
    }

    // Hash table full or collision unresolved
    printf("❌ Chunk registration failed — hash table full or collision unresolved for (%d, %d)\n",
           chunk->world_chunk_x, chunk->world_chunk_y);
}


static int count_similar_neighbors(int x, int y, int terrain_type) {
    int count = 0;

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;

            int nx = x + dx;
            int ny = y + dy;

            int chunk_x = div_floor(nx, CHUNK_SIZE);
            int chunk_y = div_floor(ny, CHUNK_SIZE);
            int local_x = (nx % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;
            int local_y = (ny % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;

            Chunk* chunk = find_chunk(chunk_x, chunk_y);
            Tile* neighbor = get_tile_fast(chunk, local_x, local_y);

            if (neighbor && neighbor->terrain_type == terrain_type) {
                count++;
            }
        }
    }

    return count;
}

static int noise(int x, int y) {
    int cx = div_floor(x, CHUNK_SIZE);
    int cy = div_floor(y, CHUNK_SIZE);
    int lx = (x % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;
    int ly = (y % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;

    Chunk* chunk = find_chunk(cx, cy);
    if (!chunk) return 0;

    if (!chunk->noise_initialized) {
        for (int iy = 0; iy < CHUNK_SIZE; iy++) {
            for (int ix = 0; ix < CHUNK_SIZE; ix++) {
                int wx = cx * CHUNK_SIZE + ix;
                int wy = cy * CHUNK_SIZE + iy;

                uint32_t n = (uint32_t)(wx + wy * 57 + worldSeed * 131u);
                n ^= (n << 13);

                uint64_t nn = (uint64_t)n;
                uint64_t acc = nn * (nn * nn * 15731u + 789221u) + 1376312589u;

                chunk->noise_values[iy][ix] = (int)((acc & 0x7fffffffULL) % 100);
            }
        }
        chunk->noise_initialized = true;
    }
    return chunk->noise_values[ly][lx];
}

static void generate_clusters(int terrain_type, int cluster_count,
                              int chunk_x, int chunk_y) {
    int base_salt = terrain_type * 1000;

    for (int i = 0; i < cluster_count; i++) {
        int cx = (chunk_x * CHUNK_SIZE) +
        chunk_rand_range(chunk_x, chunk_y, base_salt + i * 3 + 0, 0, CHUNK_SIZE - 1);
        int cy = (chunk_y * CHUNK_SIZE) +
        chunk_rand_range(chunk_x, chunk_y, base_salt + i * 3 + 1, 0, CHUNK_SIZE - 1);
        int radius = 4 +
        chunk_rand_range(chunk_x, chunk_y, base_salt + i * 3 + 2, 0, 7);

        for (int y = cy - radius; y <= cy + radius; y++) {
            for (int x = cx - radius; x <= cx + radius; x++) {
                int dist = abs(x - cx) + abs(y - cy);
                if (dist > radius) continue;

                float falloff = 1.0f - (float)dist / (float)(radius + 1);
                int noise_value = noise(x, y + terrain_type * 17);
                int similar_neighbors = count_similar_neighbors(x, y, terrain_type);

                if (dist == 0 || (noise_value * falloff > 30 &&
                    (dist == 1 || similar_neighbors >= 1))) {

                    int tile_chunk_x = div_floor(x, CHUNK_SIZE);
                    int tile_chunk_y = div_floor(y, CHUNK_SIZE);
                    int local_x = (x % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;
                    int local_y = (y % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;

                    Chunk* chunk = find_chunk(tile_chunk_x, tile_chunk_y);
                    Tile* tile = get_tile_fast(chunk, local_x, local_y);

                    /* shadow BUG
                    int chunk_x = div_floor(x, CHUNK_SIZE);
                    int chunk_y = div_floor(y, CHUNK_SIZE);
                    int local_x = (x % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;
                    int local_y = (y % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;

                    Chunk* chunk = find_chunk(chunk_x, chunk_y);
                    Tile* tile = get_tile_fast(chunk, local_x, local_y);*/

                    if (tile) {
                        tile->terrain_type = terrain_type;
                        tile->movement_cost = MOVEMENT_COSTS[terrain_type];
                        tile->dirty = true;
                    }
                }
            }
        }
    }
}

static void generate_path(int terrain_type, int chunk_x, int chunk_y, int salt_offset) {
    int x   = chunk_x * CHUNK_SIZE + chunk_rand_range(chunk_x, chunk_y, salt_offset + 0, 0, CHUNK_SIZE - 1);
    int y   = chunk_y * CHUNK_SIZE + chunk_rand_range(chunk_x, chunk_y, salt_offset + 1, 0, CHUNK_SIZE - 1);
    int dir = chunk_rand_range(chunk_x, chunk_y, salt_offset + 2, 0, 3);

    for (int i = 0; i < PATH_LENGTH; i++) {
        for (int w = 0; w < PATH_WIDTH; w++) {
            int tx = x + ((dir == 0 || dir == 2) ? w : 0);
            int ty = y + ((dir == 1 || dir == 3) ? w : 0);

            int cx = div_floor(tx, CHUNK_SIZE);
            int cy = div_floor(ty, CHUNK_SIZE);
            int lx = (tx % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;
            int ly = (ty % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;

            Chunk* chunk = find_chunk(cx, cy);
            Tile* tile = get_tile_fast(chunk, lx, ly);

            if (tile) {
                tile->terrain_type = terrain_type;
                tile->movement_cost = MOVEMENT_COSTS[terrain_type];
                tile->dirty = true;
            }
        }

        switch (dir) {
            case 0: y--; break;
            case 1: x++; break;
            case 2: y++; break;
            case 3: x--; break;
        }

        if (chunk_rand_range(chunk_x, chunk_y, salt_offset + 1000 + i, 0, 9) < 4) {
            dir = chunk_rand_range(chunk_x, chunk_y, salt_offset + 2000 + i, 0, 3);
        }
    }
}

void mark_tiles_dirty_in_area(int origin_x, int origin_y, int width, int height) {
    for (int y = origin_y - 1; y <= origin_y + height; y++) {
        for (int x = origin_x - 1; x <= origin_x + width; x++) {
            int cx = div_floor(x, CHUNK_SIZE);
            int cy = div_floor(y, CHUNK_SIZE);
            int lx = (x % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;
            int ly = (y % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;

            Chunk* chunk = find_chunk(cx, cy);
            Tile* tile = get_tile_fast(chunk, lx, ly);
            if (tile) tile->dirty = true;
        }
    }
}

void generate_chunk(Chunk* c, int cx, int cy, GameState* state, TerrainWeights weights) {
    c->world_chunk_x = cx;
    c->world_chunk_y = cy;
    c->valid = true;
    c->has_spawned = false;
    c->noise_initialized = false;
    register_chunk(c);

    const int chunk_base_x = cx * CHUNK_SIZE;
    const int chunk_base_y = cy * CHUNK_SIZE;

    // ✅ Mark procedural cave chunks and surrounding buffer as handcrafted
    if (cy >= 199 && cy <= 201 && cx >= 200 && cx <= 204) {
        c->is_handcrafted = true;
        c->suppress_outside_rendering = true;
        printf("🕳️ Marked procedural cave buffer chunk (%d, %d) as handcrafted\n", cx, cy);
    }

    // 🌱 Initialize with default GRASS
    for (int y = 0; y < CHUNK_SIZE; y++) {
        for (int x = 0; x < CHUNK_SIZE; x++) {
            Tile* tile = get_tile_fast(c, x, y);
            tile->terrain_type = TERRAIN_GRASS;
            tile->movement_cost = MOVEMENT_COSTS[TERRAIN_GRASS];
            tile->dirty = true;
        }
    }

    // 🏕️ Handcrafted spawn map replaces chunk (0,0)
    if (cx == 0 && cy == 0) {
        for (int y = 0; y < SPAWN_HEIGHT; y++) {
            for (int x = 0; x < SPAWN_WIDTH; x++) {
                int world_x = SPAWN_START_X + x;
                int world_y = SPAWN_START_Y + y;
                int local_x = world_x - chunk_base_x;
                int local_y = world_y - chunk_base_y;

                if (local_x >= 0 && local_x < CHUNK_SIZE &&
                    local_y >= 0 && local_y < CHUNK_SIZE) {
                    Tile* tile = get_tile_fast(c, local_x, local_y);
                TerrainType tt = get_handcrafted_terrain(world_x, world_y);
                tile->terrain_type = tt;
                tile->movement_cost = MOVEMENT_COSTS[tt];
                tile->dirty = true;
                    }
            }
        }

        mark_tiles_dirty_in_area(SPAWN_START_X, SPAWN_START_Y, SPAWN_WIDTH, SPAWN_HEIGHT);
    }

    // 🏠 Handcrafted house
    if (cx == -1 && cy == 0 && c->is_handcrafted) {
        EditorChunk editor_chunk;
        chunk_load_from_chars(&editor_chunk, handcrafted_house_grid);
        chunk_apply_to_terrain(&editor_chunk, -CHUNK_SIZE, 0);
        printf("🏠 Injected handcrafted terrain inside generate_chunk for (-1,0)\n");
    }

    // 🕳️ Basement
    if (cx == 255 && cy == 255 && c->is_handcrafted) {
        EditorChunk editor_chunk;
        if (chunk_load_from_chars(&editor_chunk, handcrafted_basement_grid)) {
            chunk_apply_to_terrain(&editor_chunk, 255 * CHUNK_SIZE, 255 * CHUNK_SIZE);
            printf("🕳️ Injected handcrafted terrain inside generate_chunk for (255,255)\n");
        } else {
            printf("❌ Failed to load handcrafted_basement_grid — terrain not injected\n");
        }
        c->suppress_outside_rendering = true;
    }

    // 🕳️ Handcrafted cave
    if (cx == 255 && cy == 254 && c->is_handcrafted) {
        EditorChunk editor_chunk;
        if (chunk_load_from_chars(&editor_chunk, handcrafted_cave_grid)) {
            chunk_apply_to_terrain(&editor_chunk, 255 * CHUNK_SIZE, 254 * CHUNK_SIZE);
            printf("🕳️ Injected handcrafted terrain inside generate_chunk for (255,254)\n");
        } else {
            printf("❌ Failed to load handcrafted_cave_grid — terrain not injected\n");
        }
        c->suppress_outside_rendering = true;
    }

    // 🐙 Kraken Boss Arena
    if (cx == 1 && cy == 1) {
        for (int y = 0; y < KRAKEN_HEIGHT; y++) {
            for (int x = 0; x < KRAKEN_WIDTH; x++) {
                int world_x = KRAKEN_START_X + x;
                int world_y = KRAKEN_START_Y + y;
                int local_x = world_x - chunk_base_x;
                int local_y = world_y - chunk_base_y;

                if (local_x >= 0 && local_x < CHUNK_SIZE &&
                    local_y >= 0 && local_y < CHUNK_SIZE) {
                    Tile* tile = get_tile_fast(c, local_x, local_y);
                TerrainType tt = get_kraken_arena_terrain(world_x, world_y);
                tile->terrain_type = tt;
                tile->movement_cost = MOVEMENT_COSTS[tt];
                tile->dirty = true;
                    }
            }
        }

        mark_tiles_dirty_in_area(KRAKEN_START_X, KRAKEN_START_Y, KRAKEN_WIDTH, KRAKEN_HEIGHT);

        if (!state->kraken_defeated && !state->bosses[0].active) {
            int kraken_tile_x = KRAKEN_START_X + KRAKEN_WIDTH / 2;
            int kraken_tile_y = KRAKEN_START_Y + KRAKEN_HEIGHT / 2;
            activate_kraken(state, kraken_tile_x, kraken_tile_y);
        }
    }

    // 🌍 Procedural terrain for normal chunks
    if (!c->is_handcrafted &&
        !(cx == 0 && cy == 0) && !(cx == 1 && cy == 1)) {
        generate_clusters(TERRAIN_FOREST,   weights.forest,   cx, cy);
    generate_clusters(TERRAIN_HILL,     weights.hill,     cx, cy);
    generate_clusters(TERRAIN_MOUNTAIN, weights.mountain, cx, cy);
    generate_clusters(TERRAIN_WATER,    weights.water,    cx, cy);
    generate_clusters(TERRAIN_ROAD,     weights.road,     cx, cy);
    generate_clusters(TERRAIN_DESERT,   weights.desert,   cx, cy);
    generate_path(TERRAIN_WATER, cx, cy, 5000);
    //printf("🌱 Injected procedural terrain for chunk (%d, %d)\n", cx, cy);
        }

        c->terrain_initialized = true;
}

bool is_tile_passable(int x, int y) {
    int cx = div_floor(x, CHUNK_SIZE);
    int cy = div_floor(y, CHUNK_SIZE);
    int lx = (x % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;
    int ly = (y % CHUNK_SIZE + CHUNK_SIZE) % CHUNK_SIZE;

    Chunk* chunk = find_chunk(cx, cy);
    Tile* tile = get_tile_fast(chunk, lx, ly);

    if (!tile) {
        //printf("⚠️ NULL tile at (%d, %d)\n", x, y);
        return false;
    }

    return tile->movement_cost < 255;
}

static void unregister_chunk(Chunk* chunk) {
    uint32_t h = hash_coords(chunk->world_chunk_x, chunk->world_chunk_y);
    for (uint32_t i = 0; i < HASH_SIZE; i++) {
        uint32_t index = (h + i) % HASH_SIZE;
        ChunkEntry* entry = &chunk_hash_table[index];

        if (!entry->chunk) return;
        if (entry->chunk == chunk) {
            entry->chunk = TOMBSTONE;
            return;
        }
    }
}

static void unload_distant_chunks(int center_cx, int center_cy, int protected_count, int protected_coords[][2]) {
    for (int i = 0; i < CHUNK_POOL_SIZE; i++) {
        Chunk* chunk = &chunk_pool[i];

        if (!chunk->valid || chunk->is_handcrafted) continue;

        // 🛡️ Skip protected chunks
        bool is_protected = false;
        for (int j = 0; j < protected_count; j++) {
            if (chunk->world_chunk_x == protected_coords[j][0] &&
                chunk->world_chunk_y == protected_coords[j][1]) {
                is_protected = true;
            break;
                }
        }

        if (is_protected) continue;

        if (abs(chunk->world_chunk_x - center_cx) > 1 ||
            abs(chunk->world_chunk_y - center_cy) > 1) {
            chunk->valid = false;
        chunk->is_handcrafted = false;
        chunk->suppress_outside_rendering = false;
        chunk->has_spawned = false;
        chunk->terrain_initialized = false;
        unregister_chunk(chunk);
            }
    }
}

void unload_all_chunks(void) {
    for (int i = 0; i < CHUNK_POOL_SIZE; i++) {
        Chunk* chunk = &chunk_pool[i];
        chunk->valid = false;
        chunk->is_handcrafted = false;
        chunk->suppress_outside_rendering = false;
        chunk->has_spawned = false;
        chunk->terrain_initialized = false;
        unregister_chunk(chunk);
    }
}

// NOTE: used in update_chunks_around_player()
static inline int setup_protected_coords(int center_cx, int center_cy, int protected_coords[10][2]) {
    int count = 0;
    protected_coords[count][0] = center_cx;
    protected_coords[count][1] = center_cy;
    count++;
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            protected_coords[count][0] = center_cx + dx;
            protected_coords[count][1] = center_cy + dy;
            count++;
        }
    }
    return count;
}
// Handles loading handcrafted structures into a chunk if coordinates match special cases.
// Assumes chunk->is_handcrafted has already been set before calling generate_chunk().
static void load_handcrafted_chunk(GameState* state, Chunk* chunk, int cx, int cy) {
    if (!chunk->is_handcrafted) {
        return; // Nothing to do
    }

    // Village house
    if (cx == -1 && cy == 0 && !state->village_house) {
        state->village_house = house_create();
        EditorChunk editor_chunk;
        chunk_load_from_chars(&editor_chunk, handcrafted_house_grid);
        chunk_apply_to_house(&editor_chunk, state->village_house, -CHUNK_SIZE, 0);
        house_generate_roof_fixed(state->village_house, -CHUNK_SIZE + 14, 14);
        printf("🏠 Loaded handcrafted house into chunk (%d,%d)\n", cx, cy);
    }

    // Basement
    else if (cx == 255 && cy == 255 && !state->basement_house) {
        state->basement_house = house_create();
        EditorChunk editor_chunk;
        chunk_load_from_chars(&editor_chunk, handcrafted_basement_grid);
        chunk_apply_to_house(&editor_chunk, state->basement_house,
                             255 * CHUNK_SIZE, 255 * CHUNK_SIZE);
        house_generate_void_roof_cap(state->basement_house,
                                     255 * CHUNK_SIZE + 14, 255 * CHUNK_SIZE + 19);
        house_enable_darkness(state->basement_house);
        printf("🕳️ Loaded handcrafted basement into chunk (%d,%d)\n", cx, cy);
    }

    // Cave
    else if (cx == 255 && cy == 254 && !state->cave) {
        state->cave = house_create(); // Cave stored as House* for rendering compatibility
        EditorChunk editor_chunk;
        chunk_load_from_chars(&editor_chunk, handcrafted_cave_grid);
        chunk_apply_to_house(&editor_chunk, state->cave,
                             255 * CHUNK_SIZE, 254 * CHUNK_SIZE);
        house_enable_darkness(state->cave);
        printf("🕳️ Loaded handcrafted cave into chunk (%d,%d)\n", cx, cy);
    }
}
// Attempts to reuse an existing chunk slot or generate a new chunk. True if a chunk was successfully created/reused, false otherwise.
static bool try_reuse_or_generate_chunk(GameState* state, int cx, int cy,
                                        TerrainWeights weights,
                                        int protected_coords[][2],
                                        int protected_count,
                                        int* chunks_generated) {
    Chunk* chunk = find_chunk(cx, cy);
    if (!chunk) {
        bool found = false;

        // First pass: look for reusable candidates
        for (int i = 0; i < CHUNK_POOL_SIZE; i++) {
            Chunk* candidate = &chunk_pool[i];

            // Check if candidate is protected
            bool is_protected = false;
            for (int j = 0; j < protected_count; j++) {
                if (candidate->world_chunk_x == protected_coords[j][0] &&
                    candidate->world_chunk_y == protected_coords[j][1]) {
                    is_protected = true;
                break;
                    }
            }

            bool reusable = !candidate->valid ||
            (!candidate->is_handcrafted &&
            !is_protected &&
            abs(candidate->world_chunk_x - cx) > 1 &&
            abs(candidate->world_chunk_y - cy) > 1);

            if (reusable) {
                unregister_chunk(candidate);
                chunk = candidate;

                // ✅ Set handcrafted flag BEFORE generate_chunk
                chunk->is_handcrafted =
                (cx == -1 && cy == 0) ||
                (cx == 255 && cy == 255) ||
                (cx == 255 && cy == 254) ||
                (cy == 200 && cx >= 201 && cx <= 203);

                generate_chunk(chunk, cx, cy, state, weights);
                chunk->valid = true;
                chunk->world_chunk_x = cx;
                chunk->world_chunk_y = cy;

                // Load handcrafted structures (House*, Cave*, etc.)
                load_handcrafted_chunk(state, chunk, cx, cy);

                //printf("🌍 Generated chunk (%d, %d)\n", cx, cy);
                (*chunks_generated)++;
                found = true;
                break;
            }
        }

        // Second pass: forced fallback reuse if nothing found
        if (!found) {
            for (int i = 0; i < CHUNK_POOL_SIZE; i++) {
                Chunk* candidate = &chunk_pool[i];
                if (candidate->is_handcrafted) continue;

                bool is_protected = false;
                for (int j = 0; j < protected_count; j++) {
                    if (candidate->world_chunk_x == protected_coords[j][0] &&
                        candidate->world_chunk_y == protected_coords[j][1]) {
                        is_protected = true;
                    break;
                        }
                }

                if (!is_protected) {
                    unregister_chunk(candidate);
                    chunk = candidate;

                    // ✅ Set handcrafted flag BEFORE generate_chunk
                    chunk->is_handcrafted =
                    (cx == -1 && cy == 0) ||
                    (cx == 255 && cy == 255) ||
                    (cx == 255 && cy == 254) ||
                    (cy == 200 && cx >= 201 && cx <= 203);

                    generate_chunk(chunk, cx, cy, state, weights);
                    chunk->valid = true;
                    chunk->world_chunk_x = cx;
                    chunk->world_chunk_y = cy;

                    load_handcrafted_chunk(state, chunk, cx, cy);

                    printf("🌍 Reused chunk slot for (%d, %d) — forced fallback\n", cx, cy);
                    (*chunks_generated)++;
                    return true;
                }
            }
        }

        return found;
    } else {
        // Chunk already exists: mark tiles dirty and init terrain if needed
        for (int y = 0; y < CHUNK_SIZE; y++) {
            for (int x = 0; x < CHUNK_SIZE; x++) {
                Tile* tile = get_tile_fast(chunk, x, y);
                if (tile) tile->dirty = true;
            }
        }

        if (!chunk->terrain_initialized) {
            chunk->terrain_initialized = true;
        }
        return true;
    }
}

// Spawns monsters and boulders in chunks around the player. Only runs if spawn cooldown is inactive.
static void spawn_entities(GameState* state, int center_cx, int center_cy, int radius_max) {
    bool spawn_cooldown_active =
    (state->frame > 0 &&
    state->frame < state->last_chunk_update_frame + CHUNK_UPDATE_COOLDOWN_FRAMES);

    if (spawn_cooldown_active) {
        //printf("⏳ Spawn cooldown active — skipping entity spawn\n");
        return;
    }

    // Update cooldown marker
    state->last_chunk_update_frame = state->frame;

    // Iterate over chunks in radius
    for (int dy = -radius_max; dy <= radius_max; dy++) {
        for (int dx = -radius_max; dx <= radius_max; dx++) {
            if (dx == 0 && dy == 0) continue; // skip center

            int cx = center_cx + dx;
            int cy = center_cy + dy;

            // Bounds check
            if (abs(cx) > MAX_CHUNK_COORD || abs(cy) > MAX_CHUNK_COORD) continue;

            Chunk* chunk = find_chunk(cx, cy);
            if (chunk && !chunk->has_spawned) {
                // Decide spawn count and type
                int spawn_count = chunk_rand_range(cx, cy, MONSTER_SALT, 0, 8);
                MonsterType type = rng_range(&world_rng, MONSTER_TYPE_COUNT);

                // Queue monster spawns
                enqueue_monster_spawn(cx, cy, spawn_count, type);

                // Spawn boulders
                spawn_boulders_in_chunk_area(state, cx, cy, is_tile_passable);

                chunk->has_spawned = true;
            }
        }
    }
}

static void generate_chunks_in_radius(GameState* state, int center_cx, int center_cy,
                                      TerrainWeights weights,
                                      int protected_coords[][2], int protected_count,
                                      int radius_max, int* chunks_generated) {
    for (int r = 0; r <= radius_max && *chunks_generated < MAX_CHUNK_GENERATIONS_PER_FRAME; r++) {
        for (int dy = -r; dy <= r && *chunks_generated < MAX_CHUNK_GENERATIONS_PER_FRAME; dy++) {
            for (int dx = -r; dx <= r && *chunks_generated < MAX_CHUNK_GENERATIONS_PER_FRAME; dx++) {
                if (r > 0 && abs(dx) < r && abs(dy) < r) continue;
                int cx = center_cx + dx;
                int cy = center_cy + dy;
                if (abs(cx) > MAX_CHUNK_COORD || abs(cy) > MAX_CHUNK_COORD) continue;
                try_reuse_or_generate_chunk(state, cx, cy, weights,
                                            protected_coords, protected_count,
                                            chunks_generated);
            }
        }
    }
}
// NOTE: God function
void update_chunks_around_player(GameState* state, int world_tile_x, int world_tile_y) {
    int center_cx = div_floor(world_tile_x, CHUNK_SIZE);
    int center_cy = div_floor(world_tile_y, CHUNK_SIZE);
    printf("📍 Updating chunks around player at chunk (%d, %d)\n", center_cx, center_cy);

    TerrainWeights weights = calculate_weights_for_position(center_cx, center_cy);

    // Setup protected coordinates
    int protected_coords[10][2];
    int protected_count = setup_protected_coords(center_cx, center_cy, protected_coords);

    // Cleanup distant chunks/entities
    unload_distant_chunks(center_cx, center_cy, protected_count, protected_coords);
    cleanup_monsters_in_distant_chunks(state, center_cx, center_cy);
    cleanup_boulders_in_distant_chunks(state, center_cx, center_cy);
    cleanup_loot_in_distant_chunks(state, center_cx, center_cy);

    int chunks_generated = 0;
    const int radius_max = 1;

    // Generate or reuse chunks in radius
    generate_chunks_in_radius(state, center_cx, center_cy, weights,
                              protected_coords, protected_count,
                              radius_max, &chunks_generated);

    // Spawn entities around player
    spawn_entities(state, center_cx, center_cy, radius_max);

    // Report
    if (chunks_generated > 0) {
        //printf("✅ Chunk update complete (generated %d new chunks)\n", chunks_generated);
    } else {
        printf("⚠️ No new chunks generated this frame\n");
    }
}


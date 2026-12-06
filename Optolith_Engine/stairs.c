
//  stairs.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "stairs.h"
#include "chunk_manager.h"
#include "cave.h"  // for cave_mappings[]
#include "fade_system.h"
#include "frame_time.h"

void start_warp_delay(GameState* state, HouseTileType stair_type, int from_x, int from_y) {

    if (state->warp_active) return;  // ✅ Already warping — ignore

    play_sound("stairs");
    start_fade_to_black();

    state->warp_active = true;
    state->warp_pending = true;
    state->warp_timer = g_frame_time.ticks;

    // 🧩 Enable transition mask
    state->warp_transition_mask = true;
    state->warp_transition_start = g_frame_time.ticks;

    state->pending_stair_type = stair_type;
    state->pending_from_x = from_x;
    state->pending_from_y = from_y;
}

void trigger_stair_warp_final(GameState* state) {

    int from_x = state->pending_from_x;
    int from_y = state->pending_from_y;
    HouseTileType stair_type = state->pending_stair_type;

    int dest_x = 0;
    int dest_y = 0;

    if (stair_type == STAIR_DOWN &&
        from_x == 11 && from_y == 11 &&
        !state->is_in_cave && !state->is_in_handcrafted_cave) {
        dest_x = 255 * CHUNK_SIZE + 14;
    dest_y = 254 * CHUNK_SIZE + 13;
    state->is_in_handcrafted_cave = true;
    state->is_in_cave = false;
    state->current_cave_level = -1;
    printf("🕳️ Entering handcrafted cave at (%d, %d)\n", dest_x, dest_y);

        } else if (stair_type == STAIR_DOWN &&
            from_x == 255 * CHUNK_SIZE + 14 &&
            from_y == 254 * CHUNK_SIZE + 16 &&
            state->is_in_handcrafted_cave) {
            if (!state->cave_levels[1]) {
                generate_all_cave_levels(state);
            }
            state->is_in_handcrafted_cave = false;
        state->is_in_cave = true;
        state->current_cave_level = 1;
        dest_x = state->cave_meta[1].up.x;
        dest_y = state->cave_meta[1].up.y;
        printf("🕳️ Entering procedural cave level 1 at (%d, %d)\n", dest_x, dest_y);

            } else if (stair_type == STAIR_UP && state->is_in_cave) {
                CaveLevelMeta* meta = &state->cave_meta[state->current_cave_level];
                if (from_x == meta->up.x && from_y == meta->up.y) {
                    if (state->current_cave_level == 1) {
                        dest_x = 255 * CHUNK_SIZE + 14;
                        dest_y = 254 * CHUNK_SIZE + 16;
                        state->is_in_cave = false;
                        state->is_in_handcrafted_cave = true;
                        state->current_cave_level = -1;
                        printf("⬆️ Returning to handcrafted cave at (%d, %d)\n", dest_x, dest_y);
                    } else {
                        int prev = state->current_cave_level - 1;
                        state->current_cave_level = prev;
                        dest_x = state->cave_meta[prev].down.x;
                        dest_y = state->cave_meta[prev].down.y;
                        printf("⬆️ Ascending to cave level %d at (%d, %d)\n", prev, dest_x, dest_y);
                    }
                }

            } else if (stair_type == STAIR_DOWN && state->is_in_cave) {
                CaveLevelMeta* meta = &state->cave_meta[state->current_cave_level];
                if (from_x == meta->down.x && from_y == meta->down.y) {
                    int next = state->current_cave_level + 1;
                    if (next < MAX_CAVE_LEVELS && state->cave_meta[next].up.x != -1) {
                        state->current_cave_level = next;
                        dest_x = state->cave_meta[next].up.x;
                        dest_y = state->cave_meta[next].up.y;
                        printf("⬇️ Descending to cave level %d at (%d, %d)\n", next, dest_x, dest_y);
                    } else {
                        printf("🚫 Already at deepest cave level — no further descent\n");
                        state->stair_cooldown = true;
                        state->last_stair_x = from_x;
                        state->last_stair_y = from_y;
                        start_fade_from_black();
                        return;
                    }
                }

            } else if (stair_type == STAIR_UP &&
                from_x == 255 * CHUNK_SIZE + 14 &&
                from_y == 254 * CHUNK_SIZE + 12 &&
                state->is_in_handcrafted_cave) {
                dest_x = 11;
            dest_y = 12;
            state->is_in_handcrafted_cave = false;
            printf("🌄 CAVE_ENTRANCE_OUT: Warping to overworld at (%d, %d)\n", dest_x, dest_y);

                } else if (stair_type == STAIR_UP &&
                    from_x == 255 * CHUNK_SIZE + 15 &&
                    from_y == 255 * CHUNK_SIZE + 15) {
                    dest_x = -CHUNK_SIZE + 13;
                dest_y = 13;
                state->is_in_cave = false;
                state->is_in_handcrafted_cave = false;
                printf("🪜 STAIR_UP: Returning to house at (%d, %d)\n", dest_x, dest_y);

                    } else if (stair_type == STAIR_DOWN &&
                        from_x == -CHUNK_SIZE + 13 &&
                        from_y == 13) {
                        dest_x = 255 * CHUNK_SIZE + 15;
                    dest_y = 255 * CHUNK_SIZE + 15;
                    state->is_in_cave = false;
                    state->is_in_handcrafted_cave = false;
                    printf("🪜 STAIR_DOWN: Warping to basement at (%d, %d)\n", dest_x, dest_y);

                        } else if (stair_type == STAIR_DOWN) {
                            dest_x = 255 * CHUNK_SIZE + 15;
                            dest_y = 255 * CHUNK_SIZE + 15;
                            state->is_in_cave = false;
                            state->is_in_handcrafted_cave = false;
                            printf("🪜 STAIR_DOWN: Warping to basement (fallback) at (%d, %d)\n", dest_x, dest_y);

                        } else if (stair_type == STAIR_UP) {
                            dest_x = -CHUNK_SIZE + 13;
                            dest_y = 13;
                            state->is_in_cave = false;
                            state->is_in_handcrafted_cave = false;
                            printf("🪜 STAIR_UP: Warping to house (fallback) at (%d, %d)\n", dest_x, dest_y);

                        } else {
                            printf("⚠️ Unknown warp type or location: %u at (%d, %d)\n", stair_type, from_x, from_y);
                            start_fade_from_black();
                            return;
                        }

                        update_chunks_around_player(state, dest_x, dest_y);

                        state->player->position.x = dest_x;
                        state->player->position.y = dest_y;

                        Movement* m = state->player_unit.movement;
                        m->render_x = dest_x * TILE_SIZE;
                        m->render_y = dest_y * TILE_SIZE;
                        m->start_x = m->render_x;
                        m->start_y = m->render_y;
                        m->target_x = m->render_x;
                        m->target_y = m->render_y;
                        m->logical_x = dest_x;
                        m->logical_y = dest_y;
                        m->step = 0;
                        m->state = MOVE_IDLE;

                        state->stair_cooldown = true;
                        state->last_stair_x = dest_x;
                        state->last_stair_y = dest_y;

                        start_fade_from_black();

                        state->warp_active = false;  // ✅ Allow future warps
}

void spawn_cave_entrance(GameState* game, int world_x, int world_y) {
    if (!game || !game->village_house) return;

    // Find the visual for CAVE_ENTRANCE_IN
    TileVisual visual;
    bool found = false;

    for (size_t i = 0; i < cave_mappings_size; i++) {
        if (cave_mappings[i].type == CAVE_ENTRANCE_IN) {
            visual = cave_mappings[i].visual;
            found = true;
            break;
        }
    }

    if (!found) {
        printf("⚠️ spawn_cave_entrance: No visual found for CAVE_ENTRANCE_IN — using fallback\n");
        cave_get_default_visual(CAVE_ENTRANCE_IN, &visual);
    }

    // ✅ FIXED: Pass source tag for cave visuals
    house_add_tile(game->village_house, world_x, world_y, STAIR_DOWN, &visual, VISUAL_SOURCE_CAVE);
    printf("✅ Cave entrance placed at (%d, %d)\n", world_x, world_y);
}

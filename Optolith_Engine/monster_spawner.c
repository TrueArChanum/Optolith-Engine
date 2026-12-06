
//  monster_spawner.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "input.h"
#include "monster_spawner.h"
#include "rules.h"
#include "chunk_manager.h"
#include "types.h"
#include "movement.h"
#include "boulder.h"
#include "monster.h"
#include "memguard.h"

MonsterSpawnTask spawn_queue[MAX_SPAWN_TASKS];
int spawn_queue_count = 0;

void enqueue_monster_spawn(int chunk_x, int chunk_y, int count, MonsterType type) {
    if (spawn_queue_count >= MAX_SPAWN_TASKS) return;
    spawn_queue[spawn_queue_count++] = (MonsterSpawnTask){chunk_x, chunk_y, count, type};
}

static void spawn_single_monster(GameState* state,
                          int chunk_x,
                          int chunk_y,
                          MonsterType type,
                          bool (*is_passable_cb)(int tx, int ty)) {

    if (state->enemy_count >= MAX_ENEMIES) return;

    Kaempfer* enemy = NULL;
    Unit* unit = NULL;

    // 🔍 Find a reusable slot for the new monster
    for (uint8_t j = 0; j < MAX_ENEMIES; j++) {
        Unit* u = &state->enemy_units[j];
        Kaempfer* e = &state->enemies[j];

        bool movement_invalid = !u->movement || is_poisoned_ptr(u->movement);
        bool kaempfer_invalid = !u->kaempfer_ptr || is_poisoned_ptr(u->kaempfer_ptr);

        if (!e->active && movement_invalid && kaempfer_invalid) {
            enemy = e;
            unit = u;
            break;
        }
    }

    if (!enemy || !unit) return;

    int attempts = 0, tx, ty;
    bool valid = false;

    do {
        int tile_x = rng_range(&world_rng, CHUNK_SIZE);
        int tile_y = rng_range(&world_rng, CHUNK_SIZE);
        tx = chunk_x * CHUNK_SIZE + tile_x;
        ty = chunk_y * CHUNK_SIZE + tile_y;

        // 🚫 Keep-away from player (tile-based)
        Movement* player_move = state->player_unit.movement;
        if (!player_move || is_poisoned_ptr(player_move)) return;

        int player_tx = player_move->logical_x;
        int player_ty = player_move->logical_y;

        if (abs(tx - player_tx) <= 8 && abs(ty - player_ty) <= 8) {
            attempts++;
            continue;
        }

        // 🛡️ Check if chunk is valid before accessing tile
        Chunk* chunk = find_chunk(tx / CHUNK_SIZE, ty / CHUNK_SIZE);
        if (!chunk || !chunk->valid) {
            attempts++;
            continue;
        }

        // 🧱 Check tile passability and unit blocking
        valid = is_passable_cb(tx, ty) &&
        !is_tile_blocked_by_units(tx, ty,
                                  state->enemy_units,
                                  state->enemy_count,
                                  &state->player_unit);

        // 🧍‍♂️ Check for NPC collision
        if (valid) {
            for (int i = 0; i < MAX_INTERACTABLES; i++) {
                InteractableNPC* npc = &state->interactables[i];
                Movement* npc_move = npc->unit.movement;

                if (!npc->active || npc->type != INTERACTABLE_VENDOR ||
                    !npc_move || is_poisoned_ptr(npc_move)) continue;

                if (npc_move->logical_x == tx && npc_move->logical_y == ty) {
                    valid = false;
                    break;
                }
            }
        }

        attempts++;
    } while (!valid && attempts < 3);

    if (!valid) return;

    // 🧼 Clear memory before setup
    memset(enemy, 0, sizeof(Kaempfer));
    memset(unit, 0, sizeof(Unit));

    setup_monster(state, enemy, unit, tx, ty, type);

    // ✅ Only count if setup succeeded
    if (enemy->active &&
        unit->movement && !is_poisoned_ptr(unit->movement) &&
        unit->sprite_sheet) {
        state->enemy_count++;
    //printf("🧟 Spawned monster type=%d at (%d,%d)", type, tx, ty);
        } else {
            //printf("⚠️ Monster setup failed: type=%d at (%d,%d)", type, tx, ty);
        }
}

void process_monster_spawns(GameState* state, bool (*is_passable_cb)(int, int)) {

    const int MAX_MONSTERS_PER_FRAME = 2;

    int monsters_spawned = 0;
    for (int i = 0; i < spawn_queue_count && monsters_spawned < MAX_MONSTERS_PER_FRAME; ) {
        MonsterSpawnTask* task = &spawn_queue[i];

        int spawn_this_frame = (task->monsters_remaining > (MAX_MONSTERS_PER_FRAME - monsters_spawned))
        ? (MAX_MONSTERS_PER_FRAME - monsters_spawned)
        : task->monsters_remaining;

        //printf("✅ Attempting to spawn %d monsters in chunk (%d, %d)", spawn_this_frame, task->chunk_x, task->chunk_y);

        //int spawned_in_chunk = 0;

        for (int j = 0; j < spawn_this_frame; j++) {
            int before_count = state->enemy_count;

            spawn_single_monster(state, task->chunk_x, task->chunk_y, task->type, is_passable_cb);

            int after_count = state->enemy_count;

            if (after_count > before_count) {
                //spawned_in_chunk++;
                monsters_spawned++;
                task->monsters_remaining--;
            } else {
                // spawn_single_monster already logs failure reasons
                task->monsters_remaining--;
            }
        }

        //printf("🧟 Spawned %d monsters in chunk (%d, %d)", spawned_in_chunk, task->chunk_x, task->chunk_y);

        if (task->monsters_remaining <= 0) {
            //printf("✅ Finished spawn task for chunk (%d, %d)", task->chunk_x, task->chunk_y);
            for (int k = i + 1; k < spawn_queue_count; k++) {
                spawn_queue[k - 1] = spawn_queue[k];
            }
            spawn_queue_count--;
        } else {
            i++;
        }
    }

    if (monsters_spawned > 0) {
        //printf("🧟 Monsters spawned this frame: %d", monsters_spawned);
    }
}

void cleanup_monsters_in_distant_chunks(GameState* state, int center_cx, int center_cy) {
    int active_count = 0;
    //int cleaned_count = 0;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        Kaempfer* enemy = &state->enemies[i];
        Unit* unit = &state->enemy_units[i];

        if (!enemy->active) continue;

        int tx = enemy->position.x / TILE_SIZE;
        int ty = enemy->position.y / TILE_SIZE;
        int chunk_x = div_floor(tx, CHUNK_SIZE);
        int chunk_y = div_floor(ty, CHUNK_SIZE);

        bool is_distant = abs(chunk_x - center_cx) > 3 || abs(chunk_y - center_cy) > 3;

        if (is_distant) {
            // 🧹 Free Kaempfer if owned and valid
            if (unit->owns_kaempfer && unit->kaempfer_ptr && !is_poisoned_ptr(unit->kaempfer_ptr)) {
                free_kaempfer(unit->kaempfer_ptr);
            }
            unit->kaempfer_ptr = POISON_PTR;

            // 🧹 Free Movement if owned and valid
            if (unit->movement) {
                if (unit->owns_movement && !is_poisoned_ptr(unit->movement)) {
                    unit->movement->owner = POISON_PTR;
                    safe_free((void**)&unit->movement);
                } else {
                    unit->movement = NULL;
                }
            }
            unit->movement = POISON_PTR;

            // 🧼 Clear other fields to prevent reuse
            unit->sprite_sheet = NULL;

            // 🧼 Mark enemy as inactive
            enemy->active = false;
            //cleaned_count++;
        } else {
            active_count++;
        }
    }

    // ✅ Update enemy count to reflect only active monsters
    state->enemy_count = active_count;

    //printf("🧹 Cleaned up %d distant monsters", cleaned_count);
    printf("🧟 Active monsters remaining: %d\n", active_count);
}

void spawn_boulders_in_chunk_area(GameState* state,
                                  int chunk_x,
                                  int chunk_y,
                                  bool (*is_passable_cb)(int tx, int ty)) {

    const int MAX_BOULDERS_PER_FRAME = 5;
    const int MIN_TILE_DIST_FROM_PLAYER = 8;

    int boulders_spawned = 0;
    int num_boulders = rng_range(&world_rng, 8) + 4;

    for (int i = 0; i < num_boulders && boulders_spawned < MAX_BOULDERS_PER_FRAME; ++i) {
        int tx, ty, attempts = 0;
        bool valid = false;

        do {
            tx = chunk_x * CHUNK_SIZE + rng_range(&world_rng, CHUNK_SIZE);
            ty = chunk_y * CHUNK_SIZE + rng_range(&world_rng, CHUNK_SIZE);

            int player_tx = state->player_unit.movement->logical_x;
            int player_ty = state->player_unit.movement->logical_y;
            if (abs(tx - player_tx) <= MIN_TILE_DIST_FROM_PLAYER &&
                abs(ty - player_ty) <= MIN_TILE_DIST_FROM_PLAYER) {
                attempts++;
            continue;
                }

                MovementMode mode = MOVE_MODE_DEFAULT;
                valid = is_passable_cb(tx, ty) &&
                !is_tile_blocked(tx, ty, state, mode);

                attempts++;
        } while (!valid && attempts < 2);

        if (!valid) continue;

        // 🆕 Find a free slot instead of incrementing blindly
        for (int j = 0; j < MAX_BOULDERS; j++) {
            Boulder* b = &state->boulders[j];
            if (!b->active) {
                init_boulder(b, tx, ty, DOWN, NULL, 5);
                b->active = true;
                boulders_spawned++;
                state->boulder_count++; // keep count consistent
                break;
            }
        }
    }

    //printf("🪨 Spawned %d boulders in chunk (%d,%d)\n", boulders_spawned, chunk_x, chunk_y);
}

void cleanup_boulders_in_distant_chunks(GameState* state, int center_cx, int center_cy) {
    int active_count = 0;

    for (int i = 0; i < MAX_BOULDERS; i++) {
        Boulder* b = &state->boulders[i];
        Unit* unit = &b->render_unit;

        if (!b->active) continue;

        int tx = b->position.x / TILE_SIZE;
        int ty = b->position.y / TILE_SIZE;
        int chunk_x = div_floor(tx, CHUNK_SIZE);
        int chunk_y = div_floor(ty, CHUNK_SIZE);

        bool too_far = (abs(chunk_x - center_cx) > 4 || abs(chunk_y - center_cy) > 4);

        if (too_far) {
            // 🧹 Mark boulder inactive and reset state
            b->active = false;
            b->is_rolling = false;
            b->roll_range = 0;
            b->position.x = b->position.y = 0;

            // Reset render unit safely
            unit->anim_state   = STATE_FROZEN;
            unit->sprite_sheet = NULL;
            unit->movement     = &b->movement;   // keep valid pointer
            unit->kaempfer_ptr = NULL;           // will be re‑init in init_boulder
        } else {
            active_count++;
        }
    }

    state->boulder_count = active_count;
    printf("📦 Active boulders remaining: %d\n", active_count);
}

void cleanup_loot_in_distant_chunks(GameState* state, int center_cx, int center_cy) {
    int active_count = 0;

    for (int chest_index = 0; chest_index < MAX_LOOT_CONTAINERS; ++chest_index) {
        LootContainer* chest = &state->loot_containers[chest_index];

        // 🚫 Always keep consoles / chess tables — BEFORE checking active flag
        if (chest->type == LOOT_TYPE_GAME_CONSOLE || chest->type == LOOT_TYPE_CHESS_TABLE) {
            active_count++;
            continue;
        }

        if (!chest->active) continue;

        int chest_cx = div_floor(chest->pos.x, CHUNK_SIZE);
        int chest_cy = div_floor(chest->pos.y, CHUNK_SIZE);

        // Skip chests that are closed and still contain an item
        if (!chest->is_open && chest->item.type != ITEM_TYPE_NONE) {
            active_count++;
            continue;
        }

        bool too_far = (abs(chest_cx - center_cx) > 2 || abs(chest_cy - center_cy) > 2);
        if (too_far) {
            // Reset chest state
            chest->active = false;
            chest->is_open = false;
            chest->has_collision = false;
            chest->item.type = ITEM_TYPE_NONE;
            chest->pos.x = chest->pos.y = 0;

            int chest_id = 192 + chest_index;

            // Free associated InteractableNPC
            for (int i = 0; i < MAX_INTERACTABLES; ++i) {
                InteractableNPC* npc = &state->interactables[i];
                if (!npc->active || npc->type != INTERACTABLE_CONTAINER) continue;

                if (npc->unit.kaempfer_ptr && npc->unit.kaempfer_ptr->id == chest_id) {
                    if (npc->unit.owns_kaempfer && npc->unit.kaempfer_ptr) {
                        free_kaempfer(npc->unit.kaempfer_ptr);
                    }
                    npc->unit.kaempfer_ptr = NULL;

                    if (npc->unit.owns_movement && npc->unit.movement) {
                        safe_free((void**)&npc->unit.movement);
                    }
                    npc->unit.movement = NULL;

                    npc->active = false;
                    npc->unit.type = UNIT_TYPE_UNKNOWN;
                    npc->unit.owns_movement = false;
                    npc->unit.owns_kaempfer = false;
                    npc->interacted = false;
                    npc->inventory_count = 0;

                    if (state->active_interactable_index == i) {
                        state->active_interactable_index = -1;
                    }
                    break;
                }
            }
        } else {
            active_count++;
        }
    }

    state->loot_container_count = active_count;
}

void cleanup_defeated_enemies(GameState* state) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Kaempfer* k = &state->enemies[i];
        if (!k->active || !k->istTot) continue;

        Unit* u = &state->enemy_units[i];

        if (!u || u->kaempfer_ptr != k || is_poisoned_ptr(u->kaempfer_ptr)) {
            k->active = false;
            continue;
        }

        // 🛑 Stop ambient sound immediately
        if (k->ambientChannel >= 0) {
            Mix_FadeOutChannel(k->ambientChannel, 300);
            k->ambientChannel = -1;
        }

        if (!state->selected_target_is_boss &&
            state->selected_target_index == i) {
            state->selected_target_index = -1;
            }

            free_unit(u);
        u->kaempfer_ptr = POISON_PTR;
        k->active = false;
    }
}

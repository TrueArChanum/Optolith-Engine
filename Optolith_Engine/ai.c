
// ai.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "frame_time.h"
#include "movement.h"
#include "ai.h"
#include "tile.h"
#include "log.h"
#include "input.h"
#include "gold_system.h"
#include "projectile.h"
#include "push.h"
#include "chunk_manager.h"
#include "affiliation.h"
#include "effects.h"
#include "memguard.h"
#include "house.h"
#include "magic.h"
#include "game_loop.h"
#include <stdbool.h>
/*
#define AI_UPDATE_INTERVAL_FRAMES 4
#define AI_ACTIVE_RADIUS_TILES 8        // TODO pair with 7x7 A*, which is run every second (de-synch + queue up A* calls) ?
#define WANDER_RADIUS 8                 // TODO Optional: origin_x,y = current logical_x,y at the moment...
#define ALLOW_APPROACH_WHEN_STUCK 1     // NOTE: allow a one-step approach when stuck at dist==2 with minRange>=3
*/
static const uint8_t AI_UPDATE_INTERVAL_FRAMES = 4;
static const uint8_t AI_ACTIVE_RADIUS_TILES = 8;    // TODO pair with 7x7 A*, which is run every second (de-synch + queue up A* calls) ?
static const uint8_t WANDER_RADIUS          = 8;    // TODO Optional: origin_x,y = current logical_x,y at the moment...
#define ALLOW_APPROACH_WHEN_STUCK 1     // NOTE: allow a one-step approach when stuck at dist==2 with minRange>=3

// 🧭 Helper Target Selection Function
static Kaempfer* find_hostile_target(GameState* state, Kaempfer* self, Unit* self_unit, int* out_tx, int* out_ty) {
    int sx = self_unit->movement->logical_x;
    int sy = self_unit->movement->logical_y;

    Kaempfer* best_target = NULL;
    int closest_dist = 999;

    // 🧌 Check enemies
    for (int i = 0; i < state->enemy_count; i++) {
        Kaempfer* other = &state->enemies[i];
        if (other == self || !other->active || other->istTot) continue;
        if (!is_hostile_to(self, other)) continue;

        Unit* other_unit = &state->enemy_units[i];
        int ox = other_unit->movement->logical_x;
        int oy = other_unit->movement->logical_y;
        int dist = abs(sx - ox) + abs(sy - oy);

        if (dist < closest_dist) {
            closest_dist = dist;
            best_target = other;
            if (out_tx) *out_tx = ox;
            if (out_ty) *out_ty = oy;
        }
    }

    // 🧑 Check player
    if (state->player && state->player->active && !state->player->istTot) {
        if (state->player != self && is_hostile_to(self, state->player)) {
            int px = state->player_unit.movement->logical_x;
            int py = state->player_unit.movement->logical_y;
            int dist = abs(sx - px) + abs(sy - py);

            if (dist < closest_dist) {
                closest_dist = dist;
                best_target = state->player;
                if (out_tx) *out_tx = px;
                if (out_ty) *out_ty = py;
            }
        }
    }

    // 🐙 Check bosses
    for (int i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];
        Kaempfer* other = boss->kaempfer_ptr;
        if (!boss->active || !other || other == self || other->istTot) continue;

        // 🛡️ Prevent intra-faction targeting
        if (self->faction == other->faction) continue;
        if (!is_hostile_to(self, other)) continue;

        Unit* boss_unit = &boss->unit;
        int bx = boss_unit->movement->logical_x;
        int by = boss_unit->movement->logical_y;
        int dist = abs(sx - bx) + abs(sy - by);

        if (dist < closest_dist) {
            closest_dist = dist;
            best_target = other;
            if (out_tx) *out_tx = bx;
            if (out_ty) *out_ty = by;
        }
    }

    // 🛍️ Check vendors
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        Kaempfer* other = &npc->npc;
        if (!npc->active || npc->type != INTERACTABLE_VENDOR || other == self || other->istTot) continue;
        if (!is_hostile_to(self, other)) continue;

        Unit* npc_unit = &npc->unit;
        int nx = npc_unit->movement->logical_x;
        int ny = npc_unit->movement->logical_y;
        int dist = abs(sx - nx) + abs(sy - ny);

        if (dist < closest_dist) {
            closest_dist = dist;
            best_target = other;
            if (out_tx) *out_tx = nx;
            if (out_ty) *out_ty = ny;
        }
    }

    return best_target;
}

// 🧭 Helper to bridge the gap between combat logic (which uses Unit*) and affiliation/alignment system (which uses Kaempfer*).
static Unit* get_unit_for_kaempfer(GameState* state, Kaempfer* k) {
    if (!k || is_poisoned_ptr(k)) return NULL;

    if (state->player == k) {
        Unit* u = &state->player_unit;
        if (!u || !u->movement || is_poisoned_ptr(u->movement)) return NULL;
        return u;
    }

    for (int i = 0; i < state->enemy_count; i++) {
        if (&state->enemies[i] == k) {
            Unit* u = &state->enemy_units[i];
            if (!u || !u->movement || is_poisoned_ptr(u->movement)) return NULL;
            return u;
        }
    }

    for (int i = 0; i < state->boss_count; i++) {
        if (state->bosses[i].kaempfer_ptr == k) {
            Unit* u = &state->bosses[i].unit;
            if (!u || !u->movement || is_poisoned_ptr(u->movement)) return NULL;
            return u;
        }
    }

    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        if (state->interactables[i].active &&
            &state->interactables[i].npc == k) {
            Unit* u = &state->interactables[i].unit;
        if (!u || !u->movement || is_poisoned_ptr(u->movement)) return NULL;
        return u;
            }
    }

    return NULL; // Not found
}

static Direction compute_direction_away_from(int target_x, int target_y, int source_x, int source_y) {
    int dx = source_x - target_x;
    int dy = source_y - target_y;

    if (abs(dx) > abs(dy)) {
        return (dx > 0) ? RIGHT : LEFT;
    } else {
        return (dy > 0) ? DOWN : UP;
    }
}

static void run_wander_ai(GameState* state, Unit* unit,
                   int origin_x, int origin_y,
                   int radius, uint8_t* cooldown, int base_delay) {
    if (!unit->movement || unit->movement->state == MOVE_MOVING) return;

    // 🛡️ Special case: vendors freeze if player is adjacent
    Kaempfer* k = unit->kaempfer_ptr;
    if (k && k->faction == FACTION_VENDOR_GUILD) {
        Movement* playerMove = state->player_unit.movement;
        if (playerMove) {
            int px = playerMove->logical_x;
            int py = playerMove->logical_y;
            int ux = unit->movement->logical_x;
            int uy = unit->movement->logical_y;

            int dist = abs(px - ux) + abs(py - uy);
            if (dist <= 1) {
                unit->anim_state = STATE_IDLE;
                // 🧭 Helper to determine direction between two movement tiles; projectile.c
                unit->direction = compute_facing_toward(playerMove, unit->movement);
                *cooldown = base_delay; // reset cooldown so they don’t jitter
                return;
            }
        }
    }

    // 🧭 Normal wander logic
    if (*cooldown > 0) {
        (*cooldown)--;
        unit->anim_state = STATE_IDLE;
        return;
    }

    // 🎲 Shuffle directions to avoid bias
    Direction dirs[4] = {UP, DOWN, LEFT, RIGHT};
    for (int i = 0; i < 4; i++) {
        int j = rng_range(&unit->kaempfer_ptr->rng, 4);
        Direction tmp = dirs[i];
        dirs[i] = dirs[j];
        dirs[j] = tmp;
    }

    // Try shuffled directions until one succeeds
    for (int i = 0; i < 4; i++) {
        Direction dir = dirs[i];
        int new_x = unit->movement->logical_x;
        int new_y = unit->movement->logical_y;

        switch (dir) {
            case UP:    new_y--; break;
            case DOWN:  new_y++; break;
            case LEFT:  new_x--; break;
            case RIGHT: new_x++; break;
            default: continue;
        }

        int dist_x = abs(new_x - origin_x);
        int dist_y = abs(new_y - origin_y);

        if (dist_x <= radius && dist_y <= radius) {
            Tile* t = get_tile(new_x, new_y);
            bool passable = false;

            if (t && !is_tile_blocked(new_x, new_y, state, unit->movement->mode)) {
                // 🚫 AI avoids unopened doors
                if (state->village_house && house_is_door_unopened(state->village_house, new_x, new_y)) {
                    passable = false;
                } else {
                    switch (unit->movement->mode) {
                        case MOVE_MODE_AQUATIC: passable = (t->terrain_type == TERRAIN_WATER); break;
                        case MOVE_MODE_FLYING:  passable = true; break;
                        default:                passable = (t->movement_cost < 255); break;
                    }
                }
            }

            if (passable && movement_start(unit->movement, dir) == MOVE_OK) {
                unit->anim_state = STATE_MOVING;
                unit->direction = dir;
                unit->movement->move_frames *= 3;
                *cooldown = unit->movement->move_frames + base_delay
                + (rng_range(&unit->kaempfer_ptr->rng, 120) + 30);
                return;
            }
        }
    }

    // If no direction worked, idle
    unit->anim_state = STATE_IDLE;
}

// 🧌 Monster AI
static bool ai_try_cast_spell(GameState* state, Kaempfer* k, Unit* unit,
                              int ex_tile, int ey_tile, int tx, int ty)
{
    if (!k->isCaster) return false;

    for (int i = 0; i < MAX_SPELL_SLOTS; i++) {
        Spell* spell = &k->spells[i];
        if (spell->type == SPELL_NONE) continue;

        // Validate spell type
        if (spell->type < 0 || spell->type >= SPELL_COUNT) continue;

        // Shared cooldown check
        if (k->sharedSpellCooldowns[spell->type] > 0) continue;

        // Range check
        int spell_dist = abs(tx - ex_tile) + abs(ty - ey_tile);
        if (spell_dist < spell->rangeMin || spell_dist > spell->rangeMax) continue;

        // Get effect function
        SpellEffectFn effect = get_spell_effect(spell->type);
        if (!effect) continue;

        // Try casting
        bool success = effect(state, k, spell->level, tx, ty);
        if (!success) continue;

        // Log + feedback
        printf("🔥 %s casts %s (Lv %d) at (%d,%d)\n",
               k->name, spell->name, spell->level, tx, ty);

        // Apply cooldowns
        int cd = get_spell_cooldown(k, spell->level);
        k->sharedSpellCooldowns[spell->type] = cd;
        k->spellCooldowns[i] = cd;

        // AI pacing
        k->aiCooldown = 20 + rng_range(&k->rng, 10);
        unit->anim_state = STATE_IDLE;

        return true; // spell consumed turn
    }

    return false; // no spell cast
}

static bool ai_try_attack(GameState* state, Kaempfer* k, Unit* unit,
                          Kaempfer* target_k, Unit* target_unit,
                          int ex_tile, int ey_tile,
                          int px_tile, int py_tile)
{
    int dist = abs(px_tile - ex_tile) + abs(py_tile - ey_tile);
    Waffe* weapon = get_equipped_weapon(k);
    if (!weapon) return false;

    // Compute effective range
    uint8_t rangeMin, rangeMax;
    TerrainType terrain = get_tile_terrain(state, ex_tile, ey_tile);
    int darknessRadius = get_darkness_radius();
    get_effective_weapon_range(k, terrain, darknessRadius, &rangeMin, &rangeMax);

    bool valid_attack_range = (dist >= rangeMin && dist <= rangeMax);

    // Melee push chance before attack
    if (weapon && rangeMax == 1 && dist == 1 && rng_range(&k->rng, 50) == 0) {
        Direction push_dir = compute_facing_toward(target_unit->movement, unit->movement);
        if (try_push_unit(state, unit, target_unit, push_dir)) {
            k->pushCooldown = 120;
            k->aiCooldown   = 12 + rng_range(&k->rng, 8);
            return true;
        }
    }

    // Combat proper
    if (valid_attack_range) {
        // Reaction delay
        if (k->reactionDelayFrames > 0) {
            k->reactionDelayFrames--;
            unit->anim_state = STATE_IDLE;
            return true;
        }

        // Attack cooldown check
        if (is_attack_cooldown_ready(k)) {
            unit->direction = compute_facing_toward(target_unit->movement, unit->movement);
            create_projectile(k, unit, target_k, target_unit);

            uint8_t wurf = rng_range(&k->rng, 20) + 1;
            Waffe* waffe = get_equipped_weapon(k);

            AttackResult res = fuehreAngriffMitErgebnis(
                k, target_k, false, TZ_BRUST, wurf,
                waffe->typ, waffe->diceType, waffe->bonusSchaden
            );

            log_message(res.statusText);

            if (!res.getroffen) {
                push_flash(target_k->position.x, target_k->position.y, "miss!", 10);
                play_sound_near_player(state, target_k->position.x, target_k->position.y, "miss");
            } else {
                target_unit->flash_timer = res.critical ? 14 : 6;
                push_flash(target_k->position.x, target_k->position.y,
                           res.critical ? "!!!" : "*", res.critical ? 14 : 6);
                play_sound_near_player(state, target_k->position.x, target_k->position.y,
                                       res.critical ? "crit" : "hit");

                // Death check
                if (checkBesiegt(target_k, true)) {
                    if (target_k == state->player && state->player->istTot && !state->game_over) {
                        log_message("Hero was slain.");
                        state->game_over = true;
                    }
                }
            }

            // Reset cooldowns
            k->attackCooldown = get_attack_cooldown_duration_for_kaempfer(k);
            k->reactionDelayFrames = 0;
            return true;
        }
    } else {
        // Out of range → idle with delay
        k->reactionDelayFrames = 15;
        return false;
    }

    return false;
}

static bool ai_try_dash(GameState* state, Kaempfer* k, Unit* unit,
                        Direction move_dir, int ex_tile, int ey_tile, int dist)
{
    bool agile_enemy = (k->movementDelayFactor < 2.5f);   // only fast movers dash
    bool can_dash    = agile_enemy && !k->dash_on_cooldown;
    bool should_dash = can_dash && (dist > 1) && (rng_range(&k->rng, 10) < 1); // ~10% chance

    if (!should_dash) return false;
    if (!(move_dir == UP || move_dir == DOWN || move_dir == LEFT || move_dir == RIGHT))
        return false;

    // First step (one tile ahead)
    int step_x = ex_tile + direction_dx(move_dir);
    int step_y = ey_tile + direction_dy(move_dir);

    // Destination (two tiles ahead)
    int dash_x = ex_tile + 2 * direction_dx(move_dir);
    int dash_y = ey_tile + 2 * direction_dy(move_dir);

    // Check both tiles for passability and occupancy
    Tile* step_tile = get_tile(step_x, step_y);
    Tile* dash_tile = get_tile(dash_x, dash_y);

    bool step_passable = (step_tile && step_tile->movement_cost < 255);
    bool dash_passable = (dash_tile && dash_tile->movement_cost < 255);

    bool step_blocked = is_tile_blocked(step_x, step_y, state, unit->movement->mode);
    bool dash_blocked = is_tile_blocked(dash_x, dash_y, state, unit->movement->mode);

    // 🚫 Prevent dash if either tile is blocked or impassable
    if (!step_passable || step_blocked || !dash_passable || dash_blocked)
        return false;

    // ✅ Perform dash
    if (movement_start(unit->movement, move_dir) == MOVE_OK) {
        unit->movement->move_frames = MAX(3, unit->movement->move_frames / 2);
        unit->direction = move_dir;
        unit->anim_state = STATE_MOVING;

        // Queue second step
        unit->movement->queued_dash = true;
        unit->movement->dash_dir    = move_dir;

        // Flags + cooldowns
        k->isDashing = true;
        play_sound_near_player(state,
                               unit->movement->logical_x * TILE_SIZE,
                               unit->movement->logical_y * TILE_SIZE,
                               "woosh");

        k->dash_active_until   = g_frame_time.ticks + 180;
        k->aiCooldown          = unit->movement->move_frames + k->baseAiDelay;
        k->dash_on_cooldown    = true;
        k->dash_cooldown_until = g_frame_time.ticks + 800;
        return true;
    }

    return false;
}

static bool ai_try_deadzone_fallback(GameState* state, Kaempfer* k, Unit* unit,
                                     Waffe* weapon,
                                     int ex_tile, int ey_tile,
                                     int px_tile, int py_tile,
                                     int dist, uint8_t rangeMin,
                                     Direction move_dir)
{
    // Require a weapon and being inside min range (including adjacency).
    if (!weapon || dist >= rangeMin) return false;

    // Forward retreat tile (one step in move_dir)
    int next_x = ex_tile + direction_dx(move_dir);
    int next_y = ey_tile + direction_dy(move_dir);
    Tile* tile = get_tile(next_x, next_y);

    bool tile_passable = false;
    switch (unit->movement->mode) {
        case MOVE_MODE_AQUATIC: tile_passable = (tile && tile->terrain_type == TERRAIN_WATER); break;
        case MOVE_MODE_FLYING:  tile_passable = true; break;
        default:                tile_passable = (tile && tile->movement_cost < 255); break;
    }
    bool blocked = is_tile_blocked(next_x, next_y, state, unit->movement->mode);

    // Only attempt lateral if the forward step is NOT possible.
    if (tile_passable && !blocked) return false;

    // Candidate lateral directions based on basis
    Direction basis = move_dir != NONE ? move_dir : unit->direction;
    Direction candidates[2];
    int count = 0;

    if (basis == UP || basis == DOWN) {
        candidates[count++] = LEFT;
        candidates[count++] = RIGHT;
    } else if (basis == LEFT || basis == RIGHT) {
        candidates[count++] = UP;
        candidates[count++] = DOWN;
    } else {
        candidates[count++] = LEFT;
        candidates[count++] = UP;
    }

    // Prefer the candidate that increases Manhattan distance to the player
    int rx0 = ex_tile + direction_dx(candidates[0]);
    int ry0 = ey_tile + direction_dy(candidates[0]);
    int rx1 = ex_tile + direction_dx(candidates[1]);
    int ry1 = ey_tile + direction_dy(candidates[1]);
    int d0 = abs(px_tile - rx0) + abs(py_tile - ry0);
    int d1 = abs(px_tile - rx1) + abs(py_tile - ry1);

    if (d1 > d0 || (d1 == d0 && rng_range(&k->rng, 2) == 1)) {
        Direction tmp = candidates[0];
        candidates[0] = candidates[1];
        candidates[1] = tmp;
    }

    // Try lateral candidates
    for (int i = 0; i < count; ++i) {
        Direction d = candidates[i];
        int rx = ex_tile + direction_dx(d);
        int ry = ey_tile + direction_dy(d);
        Tile* rtile = get_tile(rx, ry);

        bool passable = false;
        switch (unit->movement->mode) {
            case MOVE_MODE_AQUATIC: passable = (rtile && rtile->terrain_type == TERRAIN_WATER); break;
            case MOVE_MODE_FLYING:  passable = true; break;
            default:                passable = (rtile && rtile->movement_cost < 255); break;
        }

        if (!passable || is_tile_blocked(rx, ry, state, unit->movement->mode)) continue;

        if (movement_start(unit->movement, d) == MOVE_OK) {
            unit->movement->move_frames *= k->movementDelayFactor;
            unit->direction = d;
            unit->anim_state = STATE_MOVING;
            k->aiCooldown = unit->movement->move_frames + k->baseAiDelay + rng_range(&k->rng, 8);
            return true;
        }
    }

    #if ALLOW_APPROACH_WHEN_STUCK
    // Optional: approach forward when stuck and long min-range, at dist==2
    if (weapon && rangeMin >= 3 && dist == 2) {
        Direction approach = NONE;
        if (ex_tile < px_tile) approach = RIGHT;
        else if (ex_tile > px_tile) approach = LEFT;
        else if (ey_tile < py_tile) approach = DOWN;
        else if (ey_tile > py_tile) approach = UP;

        int ax = ex_tile + direction_dx(approach);
        int ay = ey_tile + direction_dy(approach);
        Tile* atile = get_tile(ax, ay);

        bool apass = false;
        switch (unit->movement->mode) {
            case MOVE_MODE_AQUATIC: apass = (atile && atile->terrain_type == TERRAIN_WATER); break;
            case MOVE_MODE_FLYING:  apass = true; break;
            default:                apass = (atile && atile->movement_cost < 255); break;
        }

        if (approach != NONE && apass && !is_tile_blocked(ax, ay, state, unit->movement->mode)) {
            if (movement_start(unit->movement, approach) == MOVE_OK) {
                unit->movement->move_frames *= k->movementDelayFactor;
                unit->direction = approach;
                unit->anim_state = STATE_MOVING;
                k->aiCooldown = unit->movement->move_frames + k->baseAiDelay + rng_range(&k->rng, 4);
                return true;
            }
        }
    }
    #endif

    return false;
}

static bool ai_try_push(GameState* state, Kaempfer* k, Unit* unit,
                        Unit* target_unit, Direction move_dir,
                        int ex_tile, int ey_tile)
{
    int next_x = ex_tile + direction_dx(move_dir);
    int next_y = ey_tile + direction_dy(move_dir);

    // 🧍 Unit push attempt
    bool wants_to_push =
    (!k->isRetreating) &&
    (abs(target_unit->movement->logical_x - ex_tile) +
    abs(target_unit->movement->logical_y - ey_tile) == 1) &&
    (rng_range(&k->rng, 6) == 0);

    if (k->pushCooldown == 0 &&
        wants_to_push &&
        target_unit->movement->logical_x == next_x &&
        target_unit->movement->logical_y == next_y) {

        if (try_push_unit(state, unit, target_unit, move_dir)) {
            k->aiCooldown   = 12 + rng_range(&k->rng, 8);
            k->pushCooldown = 120;
            return true;
        }
        }

        // 🪨 Boulder push attempt
        if ((unit->type == UNIT_TYPE_ENEMY || unit->type == UNIT_TYPE_VENDOR) &&
            k->pushCooldown == 0) {

            for (int b = 0; b < state->boulder_count; ++b) {
                Boulder* boulder = &state->boulders[b];
                if (!boulder->active || boulder->is_rolling) continue;

                if (boulder->movement.logical_x == next_x &&
                    boulder->movement.logical_y == next_y) {

                    if (try_push_boulder(state, unit, boulder, move_dir)) {
                        k->aiCooldown   = 12 + rng_range(&k->rng, 8);
                        k->pushCooldown = 90;
                        return true;
                    }
                    }
            }
            }

            return false; // no push executed
}

static bool ai_handle_movement(GameState* state, Kaempfer* k, Unit* unit,
                               Unit* target_unit, Waffe* weapon,
                               int ex_tile, int ey_tile,
                               int px_tile, int py_tile,
                               int dist, uint8_t rangeMin, uint8_t rangeMax)
{
    // Already moving or cooling down
    if (unit->movement->state == MOVE_MOVING) return true;
    if (k->aiCooldown > 0) {
        k->aiCooldown--;
        unit->anim_state = STATE_IDLE;
        return true;
    }

    // If already in valid attack range, just idle
    if (weapon && dist >= rangeMin && dist <= rangeMax) {
        unit->anim_state = STATE_IDLE;
        return true;
    }

    // Decide retreat vs approach
    Direction move_dir = NONE;
    bool need_retreat  = (dist < rangeMin);
    bool need_approach = (dist > rangeMax);

    if (need_retreat) {
        move_dir = compute_direction_away_from(px_tile, py_tile, ex_tile, ey_tile);
        k->isRetreating = true;

        bool is_ranged_weapon = (weapon && weapon->rangeMin > 1);
        bool is_adjacent = (dist == 1);

        // 🧍 Shove attempt when adjacent
        if (is_ranged_weapon && is_adjacent && k->pushCooldown == 0) {
            if (rng_range(&k->rng, 4) == 0) { // 25% chance
                Direction push_dir = compute_facing_toward(target_unit->movement, unit->movement);
                int txp = ex_tile + direction_dx(push_dir);
                int typ = ey_tile + direction_dy(push_dir);

                if (target_unit->movement->logical_x == txp &&
                    target_unit->movement->logical_y == typ) {
                    if (try_push_unit(state, unit, target_unit, push_dir)) {
                        k->pushCooldown = 120;
                        k->aiCooldown   = 12 + rng_range(&k->rng, 8);
                        unit->direction = push_dir;
                        return true; // consumed turn with shove
                    }
                    }
            }
        }

        // 🆘 Breakout lateral escape when cornered (inside min range, including adjacency)
        if (is_ranged_weapon && dist < rangeMin) {
            if (ai_try_deadzone_fallback(state, k, unit, weapon,
                ex_tile, ey_tile, px_tile, py_tile,
                dist, rangeMin, move_dir)) {
                return true;
                }
        }
    } else if (need_approach) {
        if (ex_tile < px_tile) move_dir = RIGHT;
        else if (ex_tile > px_tile) move_dir = LEFT;
        else if (ey_tile < py_tile) move_dir = DOWN;
        else if (ey_tile > py_tile) move_dir = UP;
        k->isRetreating = false;
    } else {
        unit->anim_state = STATE_IDLE;
        return true;
    }

    // General dead-zone lateral fallback (covers non-ranged cases too)
    if (ai_try_deadzone_fallback(state, k, unit, weapon,
        ex_tile, ey_tile, px_tile, py_tile,
        dist, rangeMin, move_dir)) {
        return true;
        }

        int next_x = ex_tile + direction_dx(move_dir);
    int next_y = ey_tile + direction_dy(move_dir);

    // Push attempts (unit or boulder)
    if (ai_try_push(state, k, unit, target_unit, move_dir, ex_tile, ey_tile)) {
        return true;
    }

    // Dash attempt
    if (ai_try_dash(state, k, unit, move_dir, ex_tile, ey_tile, dist)) {
        return true;
    }

    // 🚫 Avoid unopened doors
    if (state->village_house &&
        house_is_door_unopened(state->village_house, next_x, next_y)) {
        unit->anim_state = STATE_IDLE;
    return true;
        }

        // 🚫 Blocked / passability check (includes boulders & other units)
        Tile* tile = get_tile(next_x, next_y);
        bool tile_passable = false;
        switch (unit->movement->mode) {
            case MOVE_MODE_AQUATIC: tile_passable = (tile && tile->terrain_type == TERRAIN_WATER); break;
            case MOVE_MODE_FLYING:  tile_passable = true; break;
            default:                tile_passable = (tile && tile->movement_cost < 255); break;
        }
        bool blocked = is_tile_blocked(next_x, next_y, state, unit->movement->mode);

        if (!tile_passable || blocked) {
            unit->anim_state = STATE_IDLE;
            return true;
        }

        // ✅ Normal movement
        if (movement_start(unit->movement, move_dir) == MOVE_OK) {
            unit->movement->move_frames *= k->movementDelayFactor;
            unit->direction = move_dir;
            unit->anim_state = STATE_MOVING;
            k->aiCooldown = unit->movement->move_frames + k->baseAiDelay + rng_range(&k->rng, 8);
            return true;
        }

        unit->anim_state = STATE_IDLE;
        return true;
}

static void run_ai_for_unit(GameState* state, Kaempfer* k, Unit* unit) {
    // 🛡️ Pre-checks
    if (k->istTot || !unit || !unit->movement || is_poisoned_ptr(unit->movement)) return;
    unit->kaempfer_ptr = k;

    // Tick down push cooldown (prevents permanent lockout)
    if (k->pushCooldown > 0) k->pushCooldown--;

    int ex_tile = unit->movement->logical_x;
    int ey_tile = unit->movement->logical_y;

    // 🎯 Target acquisition
    int tx = 0, ty = 0;
    Kaempfer* target_k = find_hostile_target(state, k, unit, &tx, &ty);
    if (!target_k) {
        run_wander_ai(state, unit, ex_tile, ey_tile, WANDER_RADIUS,
                      &k->aiCooldown, k->baseAiDelay);
        return;
    }

    Unit* target_unit = get_unit_for_kaempfer(state, target_k);
    if (!target_unit || !target_unit->movement || target_k->istTot) {
        run_wander_ai(state, unit, ex_tile, ey_tile, WANDER_RADIUS,
                      &k->aiCooldown, k->baseAiDelay);
        return;
    }

    int px_tile = target_unit->movement->logical_x;
    int py_tile = target_unit->movement->logical_y;
    int dist    = abs(px_tile - ex_tile) + abs(py_tile - ey_tile);

    if (dist > AI_ACTIVE_RADIUS_TILES) {
        run_wander_ai(state, unit, ex_tile, ey_tile, WANDER_RADIUS,
                      &k->aiCooldown, k->baseAiDelay);
        return;
    }

    // ⚡ Reset dash flags
    if (k->isDashing && g_frame_time.ticks > k->dash_active_until) k->isDashing = false;
    if (k->dash_on_cooldown && g_frame_time.ticks > k->dash_cooldown_until) k->dash_on_cooldown = false;

    // 🔀 Random wander chance (1%) to break oscillation loops
    Waffe* weapon = get_equipped_weapon(k);
    if (weapon && rng_range(&k->rng, 100) < 1) {
        run_wander_ai(state, unit, ex_tile, ey_tile, WANDER_RADIUS,
                      &k->aiCooldown, k->baseAiDelay);
        return;
    }

    // 🧙 Spellcasting
    if (ai_try_cast_spell(state, k, unit, ex_tile, ey_tile, tx, ty)) return;

    // ⚔️ Combat
    if (ai_try_attack(state, k, unit, target_k, target_unit,
        ex_tile, ey_tile, px_tile, py_tile)) return;

    // 🏃 Movement
    uint8_t rangeMin, rangeMax;
    TerrainType terrain = get_tile_terrain(state, ex_tile, ey_tile);
    int darknessRadius  = get_darkness_radius();
    get_effective_weapon_range(k, terrain, darknessRadius, &rangeMin, &rangeMax);

    if (ai_handle_movement(state, k, unit, target_unit, weapon,
        ex_tile, ey_tile, px_tile, py_tile,
        dist, rangeMin, rangeMax)) return;
}

void handle_enemy_ai(GameState* state) {
    // ✅ Prevent division by zero crash in WebAssembly
    if (AI_UPDATE_INTERVAL_FRAMES == 0 || state->frame % AI_UPDATE_INTERVAL_FRAMES != 0) return;

    // 🧌 Regular enemies
    for (uint8_t i = 0; i < state->enemy_count; i++) {
        Kaempfer* enemy = &state->enemies[i];
        Unit* unit = &state->enemy_units[i];
        run_ai_for_unit(state, enemy, unit);  // ✅ No tile args needed
    }

    // 🐙 Bosses (Kraken, Tentacles, Arms)
    for (int i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];
        if (!boss->active || !boss->kaempfer_ptr || boss->kaempfer_ptr->istTot) continue;

        Kaempfer* k = boss->kaempfer_ptr;
        Unit* unit = &boss->unit;
        run_ai_for_unit(state, k, unit);  // ✅ No tile args needed
    }
}

void handle_vendor_combat_ai(GameState* state) {
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (!npc->active || npc->type != INTERACTABLE_VENDOR) continue;

        Kaempfer* k = &npc->npc;
        Unit* unit = &npc->unit;

        run_ai_for_unit(state, k, unit);
    }
}

// 💰 Spawn gold on fallen enemies
void handle_enemy_deaths(GameState* state) {
    for (uint8_t i = 0; i < state->enemy_count; i++) {
        Kaempfer* e = &state->enemies[i];
        if (e->active && e->istTot && (e->position.x || e->position.y)) {
            int tile_x = e->position.x / TILE_SIZE;
            int tile_y = e->position.y / TILE_SIZE;

            if (e->gold > 0) {
                spawn_gold_drop_at(tile_x, tile_y, e->gold);
            }

            // Clear position to prevent duplicate drops
            e->position.x = 0;
            e->position.y = 0;

            // ⚠️ Do NOT free enemy->unit.movement here — handled by cleanup_defeated_enemies() which calls free_unit()
        }
    }
}

void handle_vendor_deaths(GameState* state) {
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (!npc->active || npc->type != INTERACTABLE_VENDOR) continue;

        Kaempfer* k = &npc->npc;
        if (checkBesiegt(k, true)) {
            npc->active = false;
            k->active = false;

            // 🛑 Stop ambient sound immediately
            if (k->ambientChannel >= 0) {
                Mix_FadeOutChannel(k->ambientChannel, 300);
                k->ambientChannel = -1;
            }

            if (k->gold > 0) {
                int tile_x = k->position.x / TILE_SIZE;
                int tile_y = k->position.y / TILE_SIZE;
                spawn_gold_drop_at(tile_x, tile_y, k->gold);
            }

            k->position.x = 0;
            k->position.y = 0;

            if (npc->unit.movement && npc->unit.owns_movement) {
                safe_free((void**)&npc->unit.movement);
            }

            printf("💀 Vendor '%s' has been defeated and removed\n", k->name);
        }
    }
}

// NOTE handle_boss_deaths() must run before cleanup_defeated_bosses()
void handle_boss_deaths(GameState* state) {
    for (int i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];
        Kaempfer* k = boss->kaempfer_ptr;
        if (!boss->active || !k || !k->istTot) continue;

        int tile_x = k->position.x / TILE_SIZE;
        int tile_y = k->position.y / TILE_SIZE;

        if (k->gold > 0) {
            spawn_gold_drop_at(tile_x, tile_y, k->gold);
        }

        // Prevent duplicate drops
        k->position.x = 0;
        k->position.y = 0;
        boss->active = false;

        // ⚠️ Do NOT free boss->unit.movement here — handled by cleanup_defeated_bosses() which calls free_unit()

        printf("💀 Boss '%s' has been defeated\n", k->name);
    }
}

// TEST 🧠 Temporary Boulder AI
void handle_boulder_ai(GameState* state) {

    Uint32 now = g_frame_time.ticks;

    for (int i = 0; i < MAX_BOULDERS; ++i) {
        Boulder* b = &state->boulders[i];
        Unit* unit = &b->render_unit;

        if (!b->active || !unit->movement) continue;
        if (unit->movement->state == MOVE_MOVING || b->is_rolling) continue;
        if (now < b->next_ai_time) continue;  // 🕰️ Respect cooldown

        // 🎲 Choose random cardinal direction
        Direction dir = (Direction)(rng_range(&b->rng, 4));  // UP, DOWN, LEFT, RIGHT

        int base_x = b->movement.logical_x;
        int base_y = b->movement.logical_y;
        int new_x = base_x;
        int new_y = base_y;

        switch (dir) {
            case UP:    new_y--; break;
            case DOWN:  new_y++; break;
            case LEFT:  new_x--; break;
            case RIGHT: new_x++; break;
            default:    continue;
        }

        // 🔒 Stay within roll zone
        int dist_x = abs(new_x - base_x);
        int dist_y = abs(new_y - base_y);
        if (dist_x > 2 || dist_y > 2) continue;

        Tile* t = get_tile(new_x, new_y);
        if (!t || t->movement_cost >= 255 || is_tile_blocked(new_x, new_y, state, unit->movement->mode)) continue;

        // 🚀 Trigger roll
        if (movement_start(&b->movement, dir) == MOVE_OK) {
            b->is_rolling = true;
            b->direction = dir;
            b->roll_range = rng_range(&b->rng, 4) + 1; // 1d4 tiles
            unit->direction = dir;
            unit->anim_state = STATE_MOVING;

            b->movement.move_frames *= 2;  // Adjust movement speed

            // ⏱️ Dynamic cooldown based on roll length and direction shift
            Uint32 roll_delay = b->roll_range * 350;  // e.g. 350ms per tile
            Uint32 direction_penalty = (dir != b->last_direction) ? 600 : 0;
            b->next_ai_time = now + roll_delay + direction_penalty;

            b->last_direction = dir;

            // 🆕 Play rumble once when AI starts rolling
            play_sound_near_player(state, b->movement.render_x, b->movement.render_y, "rolling_boulder");

        } else {
            unit->anim_state = STATE_IDLE;
        }
    }
}


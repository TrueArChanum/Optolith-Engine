
//  push.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "push.h"
#include "movement.h"
#include "input.h"
#include "tile.h"
#include "boulder.h"
#include "memguard.h"

// 🔁 Direction helpers for push logic
int direction_dx(Direction dir) {
    switch (dir) {
        case LEFT:  return -1;
        case RIGHT: return 1;
        default:    return 0;
    }
}

int direction_dy(Direction dir) {
    switch (dir) {
        case UP:    return -1;
        case DOWN:  return 1;
        default:    return 0;
    }
}

bool try_push_unit(GameState* state, Unit* source, Unit* target, Direction dir) {
    Kaempfer* pusher = source->kaempfer_ptr;
    Kaempfer* pushee = target->kaempfer_ptr;
    MovementMode mode = target->movement ? target->movement->mode : MOVE_MODE_DEFAULT;

    // 🧠 Validate pointers and target status
    if (!pusher || !pushee || pushee->istTot) {
        return false;
    }

    // 🪨 Detect Boulder push
    bool is_boulder_push = get_boulder_from_unit(state, source) != NULL;

    // 💪 Strength comparison — unless Boulder
    if (!is_boulder_push && pusher->Kraft <= pushee->Kraft) {
        return false;
    }

    // 🎯 Compute target destination
    int nx = target->movement->logical_x + direction_dx(dir);
    int ny = target->movement->logical_y + direction_dy(dir);

    // 🚫 Check entity collision
    if (is_tile_blocked(nx, ny, state, mode)) {
        return false;
    }

    // 🌄 Terrain check — now respects movement mode
    Tile* tile = get_tile(nx, ny);
    bool terrain_passable = false;

    switch (mode) {
        case MOVE_MODE_FLYING:
            terrain_passable = (tile != NULL);  // Flying ignores terrain cost
            break;
        case MOVE_MODE_AQUATIC:
            terrain_passable = (tile && tile->terrain_type == TERRAIN_WATER);
            break;
        case MOVE_MODE_DEFAULT:
        default:
            terrain_passable = (tile && tile->movement_cost < 255);
            break;
    }

    if (!terrain_passable) {
        return false;
    }

    // ✅ Start movement
    movement_force_start_with_speed(target->movement, dir, 36);  // very smooth push
    target->anim_state = STATE_SLOWED;

    return true;
}

void apply_knockback(GameState* state, Unit* target, Direction dir, int force) {

    MovementMode mode = target->movement ? target->movement->mode : MOVE_MODE_DEFAULT;

    for (int i = 0; i < force; i++) {
        int nx = target->movement->logical_x + direction_dx(dir);
        int ny = target->movement->logical_y + direction_dy(dir);

        if (is_tile_blocked(nx, ny, state, mode)) break;

        movement_force_start_with_speed(target->movement, dir, 12);  // smoother push

        target->anim_state = STATE_MOVING;
        //spawn_bone_particles(nx, ny);  // optional visual
    }

    //play_sound("hit");  // 🎶
}

bool try_push_boulder(GameState* state, Unit* source, Boulder* boulder, Direction dir) {
    Kaempfer* pusher = source->kaempfer_ptr;
    MovementMode mode = boulder->movement.mode;

    if (!pusher || !boulder->active || boulder->is_rolling) return false;
    if (!boulder->render_unit.movement || is_poisoned_ptr(boulder->render_unit.movement)) return false;

    // Must be stronger than boulder weight
    if (pusher->Kraft <= boulder->Kraft) return false;

    int nx = boulder->movement.logical_x + direction_dx(dir);
    int ny = boulder->movement.logical_y + direction_dy(dir);
    if (is_tile_blocked(nx, ny, state, mode)) return false;

    boulder->direction = dir;
    boulder->render_unit.direction = dir;

    // Capture current pusher Power for damage scaling
    boulder->pusherKraft = pusher->Kraft;

    // Fixed travel
    boulder->roll_range = 1;

    boulder->is_rolling = true;
    boulder->render_unit.anim_state = STATE_MOVING;
    movement_start(&boulder->movement, dir);

    play_sound_near_player(state, boulder->movement.render_x, boulder->movement.render_y, "rolling_boulder");
    return true;
}

bool try_push(GameState* state, Unit* source, Unit* target, Direction dir) {
    // 🧱 Check if this Unit is a Boulder via pointer match
    for (int i = 0; i < state->boulder_count; ++i) {
        Boulder* b = &state->boulders[i];
        if (&b->render_unit == target) {
            //printf("try_push: target is Boulder[%d]\n", i);
            return try_push_boulder(state, source, b, dir);
        }
    }

    return try_push_unit(state, source, target, dir);
}

//safely retrieves the owning Unit so you can apply knockback properly
Unit* find_unit_for_actor(GameState* state, Kaempfer* actor) {
    for (int i = 0; i < MAX_UNITS; ++i) {
        Unit* u = &state->units[i];
        if (u->kaempfer_ptr == actor) {
            return u;
        }
    }
    return NULL;
}



// movement.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef MOVEMENT_H
#define MOVEMENT_H

#include "types.h"  // for Direction
#include <SDL2/SDL_stdinc.h>

#define BASE_MOVE_FRAMES 8

typedef enum { MOVE_OK, MOVE_BLOCKED } MoveResult;
typedef enum { MOVE_IDLE, MOVE_MOVING } MoveState;

struct Unit;  // forward declaration

typedef enum {
    MOVE_MODE_DEFAULT,
    MOVE_MODE_FLYING,
    MOVE_MODE_AQUATIC
} MovementMode;

typedef struct Movement {
    int logical_x, logical_y;
    int render_x, render_y;
    int start_x, start_y;
    int target_x, target_y;
    int step;
    int move_frames;
    MoveState state;
    Direction direction;

    struct Unit* owner;  // back-reference

    MovementMode mode;

    void (*on_move_start)(struct Unit*);
    void (*on_move_end)(struct Unit*);

    bool queued_dash;     // AI flag to indicate a second dash step is waiting
    Direction dash_dir;   // direction of the AI queued dash

    int footstep_timer;   // for Movement-Sound effects
    Uint32 last_movement_sound_time;

} Movement;

void movement_init(Movement* m, int tile_x, int tile_y,
                   void (*on_start)(struct Unit*), void (*on_end)(struct Unit*));

MoveResult movement_start(Movement* m, Direction dir);

void movement_update(Movement* m);

MoveResult movement_force_start_with_speed(Movement* m, Direction dir, int frames);

#endif // MOVEMENT_H

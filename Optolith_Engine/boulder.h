
//  boulder.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef BOULDER_H
#define BOULDER_H

#include "config.h"         // For Uint32 (if it's a typedef or SDL alias)
#include "types.h"          // For Direction, Position, Unit
#include "movement.h"       // For Movement

// Forward declaration to avoid circular dependency
struct SpriteSheet;
typedef struct SpriteSheet SpriteSheet;

// Forward declaration of GameState for function signatures
struct GameState;
typedef struct GameState GameState;

typedef struct Boulder {
    Uint32 next_ai_time;
    Direction last_direction;
    Direction direction;
    Position position;
    bool active;
    int roll_range;
    uint8_t Kraft; // 💪 PUSH / COLLISION strength
    uint8_t damage;
    bool is_rolling;
    Movement movement;
    int frame_index;
    SpriteSheet* sprite_sheet;  // Render reference

    // 🆕 Each Boulder now owns its own Unit for rendering
    Unit render_unit;
    RNG rng; // 🎲 Personal RNG stream for 300 IQ Boulder AI decisions

    uint8_t pusherKraft;  // snapshot of the pusher’s Power

} Boulder;

void init_boulder(Boulder* b, int tile_x, int tile_y, Direction dir, Kaempfer* pusher, int damage);

void update_boulders(struct GameState* state);
Boulder* get_boulder_from_unit(GameState* state, Unit* u);

// 🆕 New helper to check collisions
void boulder_try_hit_target(Boulder* b, struct GameState* state);

#endif // BOULDER_H



//  push.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef PUSH_H
#define PUSH_H

#include "types.h"

typedef struct GameState GameState;
typedef struct Boulder Boulder;

// 📐 Movement helpers
int direction_dx(Direction dir);
int direction_dy(Direction dir);

bool try_push_unit(GameState* state, Unit* source, Unit* target, Direction dir);
void apply_knockback(GameState* state, Unit* target, Direction dir, int force);
void resolve_push_chain(GameState* state, Unit* source, Direction dir);
bool try_push_boulder(GameState* state, Unit* source, Boulder* boulder, Direction dir);
bool try_push(GameState* state, Unit* source, Unit* target, Direction dir);
Unit* find_unit_for_actor(GameState* state, Kaempfer* actor);

#endif


//  game_loop.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include "game_state.h"
#include "GameStateManager.h"

typedef enum {
    GAME_QUIT,
    GAME_RETURN_TO_MENU
} GameOutcome;

void game_handle_event(GameState* game, SDL_Event* event, GameStateManager* manager);

void game_update(GameState* game, Uint32 delta_time, GameStateManager* manager);

void game_render_gl(GameState* game);

int get_darkness_radius(void);

#endif // GAME_LOOP_H

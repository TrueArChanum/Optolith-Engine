
// ShaiaGameState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "GameStateManager.h"
#include "OpenGL_sprite_batch.h"
#include "shaia_game.h"


// The wrapper holds the GameStateInterface AND the actual ShaiaGame instance.
typedef struct {
    GameStateInterface base;
    ShaiaGame game;
    GameStateManager* manager;

    SpriteBatchGL shaia_batch;

    SpriteBatchGL tile_batch;

    SpriteBatchGL bg_left;
    SpriteBatchGL bg_center;
    SpriteBatchGL bg_right;

} ShaiaGameWrapper;

// Factory
GameStateInterface* create_shaia_game_state(void);
void shaia_game_set_manager(GameStateInterface* state, GameStateManager* mgr);



// GameOverState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef GAME_OVER_STATE_H
#define GAME_OVER_STATE_H

#include "GameStateManager.h"
#include "game_state.h"

GameStateInterface* create_game_over_state(bool victory, GameState* game);
bool get_last_game_victory(void);

#endif // GAME_OVER_STATE_H

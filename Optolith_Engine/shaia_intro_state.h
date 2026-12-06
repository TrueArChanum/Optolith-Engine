
//  shaia_intro_state.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "GameStateManager.h"

GameStateInterface* create_shaia_intro_state(void);

// ⭐ allow main.c to inject the manager pointer
void shaia_intro_set_manager(GameStateInterface* state, GameStateManager* mgr);

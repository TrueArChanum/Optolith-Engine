
// metzler_game.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "GameStateManager.h"
#include "InputManager.h"
#include <SDL2/SDL.h>

void Game_Init(void);
void Game_Update(InputManager* input, float dt);
void Game_Render(void);
void Game_Shutdown(void);

// Input forwarded from GameState
void Game_HandleEvent(SDL_Event* e);

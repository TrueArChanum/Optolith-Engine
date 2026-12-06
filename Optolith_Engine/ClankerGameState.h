
//  ClankerGameState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef CLANKER_GAME_STATE_H
#define CLANKER_GAME_STATE_H

#include "GameStateManager.h"
#include "clanker_coin.h"
#include "OpenGL_texture.h"

typedef struct {
    GameStateInterface base;
    ClankerState state;
    GLTexture background_gl;
    bool finished;
} ClankerWrapper;

GameStateInterface* create_clanker_game_state(GLTexture background_gl, Kaempfer* player);

bool clanker_game_finished(GameStateInterface* state);

#endif // CLANKER_GAME_STATE_H

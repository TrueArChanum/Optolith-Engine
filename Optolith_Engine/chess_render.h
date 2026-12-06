
//  chess_render.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "chess_game.h"
#include "ChessGameState.h"

// Main entry point for rendering the chess board + pieces + highlights
void chess_render_gl(const ChessGame* game, const ChessGameWrapper* wrapper);

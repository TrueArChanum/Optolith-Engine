
//  chess_intro_state.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "GameStateManager.h"

// Intro options
typedef enum {
    INTRO_MODE_VS_COMPUTER = 0,
    INTRO_MODE_VS_FRIEND
} IntroGameMode;

typedef enum {
    INTRO_TIME_UNLIMITED = 0,
    INTRO_TIME_STANDARD
} IntroTimeControl;

typedef enum {
    INTRO_SIDE_RANDOM = 0,
    INTRO_SIDE_WHITE,
    INTRO_SIDE_BLACK
} IntroSideChoice;

// Factory
GameStateInterface* create_chess_intro_state(GameStateManager* mgr);

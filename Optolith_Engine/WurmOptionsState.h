
// WurmOptionsState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "GameStateManager.h"
#include "InputManager.h"

typedef enum {
    OPT_NONE = 0,
    OPT_BACK
} WurmOptionsResult;

typedef struct {
    GameStateInterface base;
    InputManager input;

    int sound_volume;   // 0–4
    int music_volume;   // 0–4
    int scale;          // 1–10
    bool fullscreen;    // 1 or 0

    int selected;       // which row is selected
    bool done;
    bool mouse_was_down;

    float input_delay;

    WurmOptionsResult result;

} WurmOptionsState;

GameStateInterface* create_wurm_options_state(void);
WurmOptionsResult wurm_options_state_result(GameStateInterface* s);


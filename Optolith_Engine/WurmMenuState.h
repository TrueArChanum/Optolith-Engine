
// WurmMenuState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "GameStateManager.h"
#include "InputManager.h"
#include "wurm_starter_menu.h"
#include "OpenGL_texture.h"

typedef struct {
    GameStateInterface base;
    WurmStarterMenu* menu;
    GLTexture background;
    WurmMenuResult result;

    InputManager input;
    float input_delay;

} WurmMenuState;

GameStateInterface* create_wurm_menu_state(void);
WurmMenuResult wurm_menu_state_result(GameStateInterface* s);

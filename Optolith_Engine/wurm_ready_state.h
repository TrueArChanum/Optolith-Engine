
//  wurm_ready_state.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "GameStateManager.h"
#include "InputManager.h"
#include "wurm_game.h"

#define MAX_READY_LINES 6
#define MAX_READY_LINE_LEN 96

typedef struct {
    GameStateInterface base;
    WurmGame* game;   // ⭐ store the game here
    InputManager input;
    float input_delay;
    bool mouse_was_down;
} WurmReadyState;

GameStateInterface* create_wurm_ready_state(WurmGame* game);
const char* get_random_stage_message(void);
void wurm_wrap_text(const char* src,
                     char out_lines[MAX_READY_LINES][MAX_READY_LINE_LEN],
                     int max_width_px,
                     int* out_line_count);

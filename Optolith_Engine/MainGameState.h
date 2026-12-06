
// MainGameState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef MAIN_GAME_STATE_H
#define MAIN_GAME_STATE_H

#include "GameStateManager.h"
#include "game_state.h"
#include "game_loop.h"

typedef struct {
    GameStateInterface base;
    GameState* logic;           // GameState!
    GameStateManager* manager;  // ✅
    GameOutcome outcome;
    bool initialized;
    bool game_over_pushed;
    // ☕ LOGOUT via ESC:
    float esc_hold_timer;
    bool esc_hold_active;
    float esc_darkness;   // 0.0 → 1.0
    float esc_heartbeat_stage; // 0, 1, 2, 3
    // 💥 CRT SHADER COLLAPSE effect
    bool crt_collapse_active;
    float crt_collapse_timer;

} MainGameState;

// Accepts GameState*, returns GameStateInterface*
GameStateInterface* create_main_game_state(GameState* game_logic, GameStateManager* manager);
GameOutcome get_main_game_outcome(GameStateInterface* state);
GameOutcome get_last_game_outcome(void);

MainGameState* get_active_main_game_state(GameStateManager* mgr);

#endif // MAIN_GAME_STATE_H

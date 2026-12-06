
// WurmLeaderState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "GameStateManager.h"
#include "InputManager.h"

typedef enum {
    WURM_LB_NONE = 0,
    WURM_LB_BACK
} WurmLeaderResult;

#define STEAM_LB_TOP_COUNT 3 // NOTE: this needs to match steam_wrapper.h!

typedef struct {
    GameStateInterface base;

    InputManager input;
    float input_delay;

    bool lb_ready;
    bool lb_failed;

    int my_score;
    int my_rank;

    // Top‑3 leaderboard data
    int top_count;
    int top_scores[STEAM_LB_TOP_COUNT];
    int top_ranks[STEAM_LB_TOP_COUNT];
    uint64_t top_steamIDs[STEAM_LB_TOP_COUNT];

    bool mouse_was_down;
    bool done;
    WurmLeaderResult result;

} WurmLeaderState;

GameStateInterface* create_wurm_leader_state(void);
WurmLeaderResult wurm_leader_state_result(GameStateInterface* s);


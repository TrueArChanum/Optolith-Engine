
//  SlotMachineGameState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "GameStateManager.h"
#include "slot_machine.h"

typedef struct {
    GameStateInterface base;
    SlotMachineState sm;

    // Assets provided by caller (owned outside unless you decide otherwise)
    GLTexture sm_tex_symbols;
    GLTexture sm_tex_chassis;
    GLTexture sm_tex_lever;
    GLTexture sm_tex_currency;

    // Configuration chosen by caller
    const SlotConfig* cfg;

    bool finished;
} SlotMachineWrapper;

// Normal declaration — no specific argument here
GameStateInterface* create_slot_machine_game_state(const SlotConfig* cfg,
                                                   GLTexture sm_tex_symbols,
                                                   GLTexture sm_tex_chassis,
                                                   GLTexture sm_tex_lever,
                                                   GLTexture sm_tex_currency,
                                                   Kaempfer* player);

bool slot_machine_game_finished(GameStateInterface* state);

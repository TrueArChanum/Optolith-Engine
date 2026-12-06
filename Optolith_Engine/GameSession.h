
// GameSession.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef GAME_SESSION_H
#define GAME_SESSION_H

#include <stdbool.h>
#include "rules.h"
#include "item.h"

typedef struct {
    // 🧍 Preserved hero after RIP (used for CONTINUE)
    Kaempfer* preserved_hero;
    Item preserved_backpack[MAX_BACKPACK_ITEMS];
    int preserved_backpack_count;

    bool main_game_pushed;  // Tracks whether MainGameState has already been pushed
    bool last_game_victory; // Tracks whether the last game ended in victory
    int last_menu_result;
} GameSession;

extern GameSession g_session;

#endif // GAME_SESSION_H

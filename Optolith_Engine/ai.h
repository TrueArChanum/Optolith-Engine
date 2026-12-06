
// ai.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef AI_H
#define AI_H

#include "game_state.h"

void handle_enemy_ai(GameState* state);
void handle_vendor_combat_ai(GameState* state);
void handle_boulder_ai(GameState* state); //Horror TEST

void handle_enemy_deaths(GameState* state);
void handle_vendor_deaths(GameState* state);
void handle_boss_deaths(GameState* state);

#endif

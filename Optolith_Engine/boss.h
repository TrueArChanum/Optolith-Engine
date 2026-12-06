
// boss.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef BOSS_H
#define BOSS_H

#include "rules.h"

// 🐙 Boss lifecycle
void activate_kraken(GameState* state, int x, int y);
Kaempfer* create_kraken_kaempfer(void);
void cleanup_defeated_bosses(GameState* state);
void reset_bosses(GameState* state);
Kaempfer* create_tentacle_1_kaempfer(void);
Kaempfer* create_tentacle_2_kaempfer(void);
void activate_boss_unit(GameState* state, Kaempfer* k, SpriteSheet* sheet, int x, int y);
Kaempfer* create_succubus_kaempfer(void);
void activate_succubus(GameState* state, int x, int y);
Kaempfer* create_shaia_kaempfer(void);
void activate_shaia(GameState* state, int x, int y);

#endif // BOSS_H

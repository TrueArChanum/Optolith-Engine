
//  shaia_monster.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "shaia_game.h"

#define MONSTER_SHAIA_CLONE TILE_MONSTER_SHAIA_CLONE
#define MONSTER_SKELETON TILE_MONSTER_SKELETON

Entity* spawn_shaia_clone(ShaiaGame* game, float x, float y);
Entity* spawn_skeleton(ShaiaGame* game, float x, float y);


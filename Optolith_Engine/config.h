
// config.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <SDL2/SDL.h>

enum {
    // 🎯 Subtile & rendering parameters
    SUBTILE_SIZE = 8,
    // 💥 UI and FX
    MAX_FLASHES = 16,
    FLASH_SIZE = 24,
    MENU_X_OFFSET = -40,
    MENU_Y_OFFSET = 40,
    // 💠 Diamond menu layout offset
    DIAMOND_MENU_X_OFFSET = 48,     // move right by 2 tiles
    DIAMOND_MENU_Y_OFFSET = 0,
    // 🗺️ Map bounds
    MAP_WIDTH = 40,     // not used
    MAP_HEIGHT = 28,    // not used

    MOVE_COOLDOWN_MS = 125,
    SCROLL_SOUND_COOLDOWN = 125
};
// flag macro
#define WORLD_IS_UNLIMITED

// 🎮 Unit and game object sizes
#define PLAYER_SIZE     TILE_SIZE
#define ENEMY_SIZE      TILE_SIZE

#ifndef MAX
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#endif

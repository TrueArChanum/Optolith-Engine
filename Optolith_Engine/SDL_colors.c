
// SDL_colors.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "SDL_colors.h"

// 🎨 Centralized colors
const SDL_Color COLOR_WHITE       = {255, 255, 255, 255};
const SDL_Color COLOR_BLACK       = {0,   0,   0,   255};
const SDL_Color COLOR_RED         = {255, 0,   0,   255};
const SDL_Color COLOR_GREEN       = {0,   255, 0,   255};
const SDL_Color COLOR_BLUE        = {0,   0,   255, 255};
const SDL_Color COLOR_YELLOW      = {255, 255, 0,   255};
const SDL_Color COLOR_SHADOW      = {0,   0,   0,   128};
const SDL_Color COLOR_LIGHTGRAY   = {200, 200, 200, 255};

const SDL_Color COLOR_SPARK       = {255, 255,   0, 196};
const SDL_Color COLOR_DARKBLUE    = {0,   32,   64, 255};       // use 255 default alpha
const SDL_Color COLOR_GRID        = {120, 120, 120, 180};
const SDL_Color COLOR_SPIKE       = {75, 255,  75, 255};        // alpha dynamic, base 255
const SDL_Color COLOR_BUY         = {75, 255,  75, 224};
const SDL_Color COLOR_SELL        = {255, 0,   0, 224};
const SDL_Color COLOR_PULSE       = {75, 255,  75, 224};
const SDL_Color COLOR_DRAWGRAY    = {80,  80,  80, 255};
const SDL_Color COLOR_SHADOW_SOFT = {0,   0,   0, 100};
const SDL_Color COLOR_ORANGE      = {255, 128, 0, 255};
const SDL_Color COLOR_ORANGE_TRANSPARENT = {255, 128, 0, 0};
const SDL_Color COLOR_WHITE_FULL  = {255, 255, 255, 255};       // BUG ye, got this alrdy...
const SDL_Color COLOR_OVERLAY     = {0,   0,   0, 180};
const SDL_Color COLOR_BUY_BASE     = {0,   180, 255, 255};
const SDL_Color COLOR_SELL_BASE    = {255, 100, 100, 255};
const SDL_Color COLOR_CASHOUT_BASE = {255, 255, 100, 255};

const SDL_Color COLOR_MARKER_FLASH = {0,   255, 255, 96};       // flash on
const SDL_Color COLOR_MARKER_DIM   = {100, 100, 100, 96};       // flash off
const SDL_Color COLOR_TEXT_DIMWHITE   = {255, 255, 255, 224};   // slightly transparent white
const SDL_Color COLOR_AOE_REDOVERLAY  = {255,  64,  64,  64};   // red-ish AoE overlay

const SDL_Color COLOR_BG   = {30,  30,  30, 220};               // semi‑transparent dark gray background
const SDL_Color COLOR_TEXT = {255, 255, 255, 255};              // solid white text

const SDL_Color COLOR_FLASH_RED       = {255,   0,   0, 128};   // 🔴 semi-transparent red
const SDL_Color COLOR_TEXT_SHADOW     = {  0,   0,   0, 255};   // solid black shadow
const SDL_Color COLOR_TEXT_WHITE_SOFT = {255, 255, 255, 196};   // slightly transparent white

const SDL_Color COLOR_BG_VICTORY = {10, 30, 60, 220};           // Victory blue
const SDL_Color COLOR_BG_DEFEAT  = {10, 10, 10, 220};           // Defeat gray

const SDL_Color COLOR_GOLD = {255, 215, 0, 255};                // 🟡 Golden glow

const SDL_Color COLOR_GREY   = {128, 128, 128, 255};            // 🇬🇧 Style gray

const SDL_Color COLOR_TEXT_WHITE_FADE = {255, 255, 255, 200};   // slightly transparent white
const SDL_Color COLOR_BG_DARK         = {20,  20,  20, 200};    // dark background
const SDL_Color COLOR_TILE_OVERLAY    = {200, 200,  50, 128};   // yellowish tile overlay

const SDL_Color COLOR_FILL_SHADOW = {0,   0,   0,  96};         // translucent black fill
const SDL_Color COLOR_BORDER_RED  = {255, 0,   0, 255};         // solid red border

const SDL_Color COLOR_XP_GREEN = {80, 255, 80, 255};            // XP green

const SDL_Color COLOR_LABEL        = {200, 200, 200, 255};
const SDL_Color COLOR_BAR_OUTLINE  = {180, 180, 180, 180};

const SDL_Color COLOR_BAR_RED      = {220,  50,  50, 200};
const SDL_Color COLOR_BAR_GREEN    = { 50, 220,  50, 200};
const SDL_Color COLOR_BAR_BLUE     = { 60, 150, 240, 200};

const SDL_Color COLOR_BAR_GREEN_SOLID = { 50, 220,  50, 255};

// Maze wall colors
const SDL_Color COLOR_CRIMSON      = {220,  20,  60, 255};
const SDL_Color COLOR_LIME         = {180, 255,  0,  255};
const SDL_Color COLOR_TURQUOISE    = { 64, 224, 208, 255};
const SDL_Color COLOR_PURPLE       = {128,   0, 128, 255};
const SDL_Color COLOR_MAGENTA      = {255,   0, 255, 255};
const SDL_Color COLOR_PINK         = {255, 192, 203, 255};


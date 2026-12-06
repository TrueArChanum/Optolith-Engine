
// SDL_colors.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef SDL_COLORS_H
#define SDL_COLORS_H

#include "SDL.h"

// Common colors
extern const SDL_Color COLOR_WHITE;
extern const SDL_Color COLOR_BLACK;
extern const SDL_Color COLOR_RED;
extern const SDL_Color COLOR_GREEN;
extern const SDL_Color COLOR_BLUE;
extern const SDL_Color COLOR_YELLOW;
extern const SDL_Color COLOR_SHADOW;
extern const SDL_Color COLOR_LIGHTGRAY;

extern const SDL_Color COLOR_SPARK;
extern const SDL_Color COLOR_DARKBLUE;          // {0, 32, 64, alpha} → alpha varies, so you may keep dynamic
extern const SDL_Color COLOR_GRID;
extern const SDL_Color COLOR_SPIKE;             // alpha varies, so define a base
extern const SDL_Color COLOR_BUY;
extern const SDL_Color COLOR_SELL;
extern const SDL_Color COLOR_PULSE;
extern const SDL_Color COLOR_DRAWGRAY;
extern const SDL_Color COLOR_SHADOW_SOFT;
extern const SDL_Color COLOR_ORANGE;
extern const SDL_Color COLOR_ORANGE_TRANSPARENT;
extern const SDL_Color COLOR_WHITE_FULL;
extern const SDL_Color COLOR_OVERLAY;
extern const SDL_Color COLOR_BUY_BASE;
extern const SDL_Color COLOR_SELL_BASE;
extern const SDL_Color COLOR_CASHOUT_BASE;

extern const SDL_Color COLOR_MARKER_FLASH;      // bright cyan marker
extern const SDL_Color COLOR_MARKER_DIM;        // gray marker
extern const SDL_Color COLOR_TEXT_DIMWHITE;     // white text with reduced alpha
extern const SDL_Color COLOR_AOE_REDOVERLAY;    // reddish AoE overlay

extern const SDL_Color COLOR_BG;                // background gray
extern const SDL_Color COLOR_TEXT;              // standard text white

extern const SDL_Color COLOR_FLASH_RED;         // red with 50% transparency
extern const SDL_Color COLOR_TEXT_SHADOW;       // solid black for text shadow
extern const SDL_Color COLOR_TEXT_WHITE_SOFT;   // white text with reduced alpha

extern const SDL_Color COLOR_BG_VICTORY;        // bluish background for victory
extern const SDL_Color COLOR_BG_DEFEAT;         // dark gray background for defeat

extern const SDL_Color COLOR_GOLD;              // golden glow

extern const SDL_Color COLOR_GREY;              // medium gray for locked

extern const SDL_Color COLOR_TEXT_WHITE_FADE;   // semi-transparent white text
extern const SDL_Color COLOR_BG_DARK;           // dark background with alpha
extern const SDL_Color COLOR_TILE_OVERLAY;      // yellowish overlay for tiles

extern const SDL_Color COLOR_FILL_SHADOW;       // semi-transparent black fill
extern const SDL_Color COLOR_BORDER_RED;        // solid red border

extern const SDL_Color COLOR_XP_GREEN;          // bright green for XP gain

extern const SDL_Color COLOR_LABEL;             // light gray label text
extern const SDL_Color COLOR_BAR_OUTLINE;       // semi-transparent gray outline

extern const SDL_Color COLOR_BAR_RED;           // translucent red fill
extern const SDL_Color COLOR_BAR_GREEN;         // translucent green fill
extern const SDL_Color COLOR_BAR_BLUE;          // translucent blue fill

extern const SDL_Color COLOR_BAR_GREEN_SOLID;   // solid green fill

extern const SDL_Color COLOR_CRIMSON;
extern const SDL_Color COLOR_LIME;
extern const SDL_Color COLOR_TURQUOISE;
extern const SDL_Color COLOR_PURPLE;
extern const SDL_Color COLOR_MAGENTA;

extern const SDL_Color COLOR_PINK;

#endif

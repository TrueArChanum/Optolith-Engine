
//  sprite_draw.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "sprite_renderer.h"

enum SpriteSheetInfo {
    SPRITE_UNKNOWN      = 127,
    // First part: 24x24 sprites with padding, 2 columns (x=1 and x=26)
    SPRITE_COLS         =   2,
    SPRITE_START_X      =   1,
    SPRITE_START_Y      =   1,
    //for the combat_menu.c "Commands.png Buttons"
    TILE_PADDING        =   1,
    SPRITESHEET_WIDTH   = 124,
    SPRITESHEET_HEIGHT  = 676
};

#define SPRITE_X_STEP (TILE_SIZE + TILE_PADDING)
#define SPRITE_Y_STEP (TILE_SIZE + TILE_PADDING)

enum TextSpriteInfo {
    // Second part: 72x24 text sprites starting at x=52
    TEXT_START_X        =  52,
    TEXT_WIDTH          =  72,
    TEXT_HEIGHT         =  24
};

#define TEXT_Y_STEP (TEXT_HEIGHT + TILE_PADDING)

enum Cmd2SpriteInfo {
    // 🧃 Commands2.png layout
    CMD2_TILE_PADDING    =  2,
    CMD2_SPRITE_START_X  =  3,
    CMD2_SPRITE_START_Y  =  2,
    CMD2_SPRITE_WIDTH    = 16,
    CMD2_SPRITE_HEIGHT   = 24,
    CMD2_SPRITE_COLS     = 51
};

#define CMD2_SPRITE_X_STEP (CMD2_SPRITE_WIDTH + CMD2_TILE_PADDING)
#define CMD2_SPRITE_Y_STEP (CMD2_SPRITE_HEIGHT + CMD2_TILE_PADDING)

void draw_sprite_gl(SpriteSheet* sheet, int index, int x, int y, bool is_text_sprite);
void draw_item_sprite_gl(int index, int x, int y);

void draw_selector_box_gl(int x, int y, bool visible);

void update_selector_flash(Uint32 current_time);
bool is_selector_flash_visible(void);

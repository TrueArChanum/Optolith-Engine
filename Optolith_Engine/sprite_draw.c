
//  sprite_draw.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "sprite_draw.h"
#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "game_init.h"

void draw_sprite_gl(SpriteSheet* sheet, int index, int x, int y, bool is_text_sprite) {
    if (!sheet || !sheet->gltex.id) return;

    // Decide target batch
    SpriteBatchGL* target = NULL;
    if (sheet == commands_sheet) {
        target = &ui_batch_commands;
    } else if (sheet == commands2_sheet) {
        target = &ui_batch_commands2;
    } else {
        // Unknown sheet: default to ui_batch_commands to avoid crashing
        target = &ui_batch_commands;
    }

    // Dimensions and source rect
    int src_x = 0, src_y = 0, src_w = 0, src_h = 0;
    int w = sheet->frame_width;
    int h = sheet->frame_height;

    if (sheet == commands_sheet) {
        if (is_text_sprite) {
            // 72x24 row-based labels starting at TEXT_START_X
            src_x = TEXT_START_X;
            src_y = SPRITE_START_Y + index * TEXT_Y_STEP;
            src_w = TEXT_WIDTH;
            src_h = TEXT_HEIGHT;
            w = TEXT_WIDTH;
            h = TEXT_HEIGHT;
        } else {
            // 24x24 buttons, two columns, padded
            int col = index % SPRITE_COLS;
            int row = index / SPRITE_COLS;
            src_x = SPRITE_START_X + col * SPRITE_X_STEP;
            src_y = SPRITE_START_Y + row * SPRITE_Y_STEP;
            src_w = sheet->frame_width;   // 24
            src_h = sheet->frame_height;  // 24
            w = sheet->frame_width;
            h = sheet->frame_height;
        }
    } else {
        // Commands2.png: only 16x24 sprites; ignore is_text_sprite
        int col = index % CMD2_SPRITE_COLS;
        int row = index / CMD2_SPRITE_COLS;
        src_x = CMD2_SPRITE_START_X + col * CMD2_SPRITE_X_STEP;
        src_y = CMD2_SPRITE_START_Y + row * CMD2_SPRITE_Y_STEP;
        src_w = CMD2_SPRITE_WIDTH;    // 16
        src_h = CMD2_SPRITE_HEIGHT;   // 24
        w = CMD2_SPRITE_WIDTH;
        h = CMD2_SPRITE_HEIGHT;
    }

    // UVs
    float u0 = src_x / (float)sheet->gltex.width;
    float v0 = src_y / (float)sheet->gltex.height;
    float u1 = (src_x + src_w) / (float)sheet->gltex.width;
    float v1 = (src_y + src_h) / (float)sheet->gltex.height;

    // Push quad into selected batch
    batch_add_quad_gl(target, (float)x, (float)y, (float)w, (float)h,
                      u0, v0, u1, v1, COLOR_WHITE);
}

void draw_item_sprite_gl(int index, int x, int y) {
    if (!commands2_sheet || !commands2_sheet->gltex.id) return;

    int col = index % CMD2_SPRITE_COLS;
    int row = index / CMD2_SPRITE_COLS;

    int src_x = CMD2_SPRITE_START_X + col * CMD2_SPRITE_X_STEP;
    int src_y = CMD2_SPRITE_START_Y + row * CMD2_SPRITE_Y_STEP;
    int src_w = CMD2_SPRITE_WIDTH;
    int src_h = CMD2_SPRITE_HEIGHT;

    float u0 = src_x / (float)commands2_sheet->gltex.width;
    float v0 = src_y / (float)commands2_sheet->gltex.height;
    float u1 = (src_x + src_w) / (float)commands2_sheet->gltex.width;
    float v1 = (src_y + src_h) / (float)commands2_sheet->gltex.height;

    batch_add_quad_gl(&ui_batch_commands2, (float)x, (float)y,
                      (float)CMD2_SPRITE_WIDTH, (float)CMD2_SPRITE_HEIGHT,
                      u0, v0, u1, v1, COLOR_WHITE);
}

void draw_selector_box_gl(int x, int y, bool visible) {
    if (!visible) return;

    // Inner fill (inset for padding)
    batch_add_quad_gl(&rect_batch_gl,
                      (float)(x+2), (float)(y+2),
                      (float)(CMD2_SPRITE_WIDTH-4), (float)(CMD2_SPRITE_HEIGHT-4),
                      0,0,1,1, COLOR_FILL_SHADOW);  // ⚫

    // Top border
    batch_add_quad_gl(&rect_batch_gl,
                      (float)(x+1), (float)y,
                      (float)(CMD2_SPRITE_WIDTH-3), 1.0f,
                      0,0,1,1, COLOR_BORDER_RED);   // 🔴

    // Bottom border
    batch_add_quad_gl(&rect_batch_gl,
                      (float)(x+1), (float)(y+CMD2_SPRITE_HEIGHT-2),
                      (float)(CMD2_SPRITE_WIDTH-3), 1.0f,
                      0,0,1,1, COLOR_BORDER_RED);

    // Left border
    batch_add_quad_gl(&rect_batch_gl,
                      (float)x, (float)(y+1),
                      1.0f, (float)(CMD2_SPRITE_HEIGHT-3),
                      0,0,1,1, COLOR_BORDER_RED);

    // Right border
    batch_add_quad_gl(&rect_batch_gl,
                      (float)(x+CMD2_SPRITE_WIDTH-2), (float)(y+1),
                      1.0f, (float)(CMD2_SPRITE_HEIGHT-3),
                      0,0,1,1, COLOR_BORDER_RED);

    // Corner dots (1×1 quads)
    batch_add_quad_gl(&rect_batch_gl,
                      (float)(x+1), (float)(y+1),
                      1.0f, 1.0f,
                      0,0,1,1, COLOR_BORDER_RED); // Top-left

    batch_add_quad_gl(&rect_batch_gl,
                      (float)(x+CMD2_SPRITE_WIDTH-3), (float)(y+1),
                      1.0f, 1.0f,
                      0,0,1,1, COLOR_BORDER_RED); // Top-right

    batch_add_quad_gl(&rect_batch_gl,
                      (float)(x+1), (float)(y+CMD2_SPRITE_HEIGHT-3),
                      1.0f, 1.0f,
                      0,0,1,1, COLOR_BORDER_RED); // Bottom-left

    batch_add_quad_gl(&rect_batch_gl,
                      (float)(x+CMD2_SPRITE_WIDTH-3), (float)(y+CMD2_SPRITE_HEIGHT-3),
                      1.0f, 1.0f,
                      0,0,1,1, COLOR_BORDER_RED); // Bottom-right
}

// Flash toggle state
static Uint32 last_flash_time = 0;
static bool flash_visible = true;

void update_selector_flash(Uint32 current_time) {
    if (current_time - last_flash_time > 200) {
        flash_visible = !flash_visible;
        last_flash_time = current_time;
    }
}

bool is_selector_flash_visible(void) {
    return flash_visible;
}

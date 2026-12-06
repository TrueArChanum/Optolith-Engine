
// portrait.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef PORTRAIT_H
#define PORTRAIT_H

#include "game_state.h"
#include "OpenGL_context.h"   // for SpriteBatchGL, TextureGL

// Sheets
enum {
    PORTRAIT_SHEET1 = 0,   // Portraits_1.png
    PORTRAIT_SHEET2 = 1    // Portraits_2.png
};

// Encoding helpers
#define MAKE_PORTRAIT(sheet, index) (((sheet) << 8) | (index))
#define GET_PORTRAIT_SHEET(value)   ((value) >> 8)
#define GET_PORTRAIT_INDEX(value)   ((value) & 0xFF)

// Portrait atlas constants (same as JS)
#define PORTRAIT_FRAME_W 48
#define PORTRAIT_FRAME_H 64
#define PORTRAIT_FRAMES_PER_CHAR 4
#define PORTRAIT_ROW_PADDING 5
#define PORTRAIT_COL_PADDING 4
#define PORTRAIT_ROW_PAD_START 0
#define PORTRAIT_COL_PAD_START 1
#define PORTRAIT_SHEET_COLUMNS 20

// UV result
typedef struct {
    int x, y;   // top-left pixel in the spritesheet
    int w, h;   // width/height (always 48x64)
} PortraitUV;

extern GLTexture g_portrait_sheet1;   // Portraits_1.png
extern GLTexture g_portrait_sheet2;   // Portraits_2.png
extern GLTexture g_portrait_frame;

// API
PortraitUV portrait_get_uv(int sheet, int index, int frame_offset);
int portrait_get_player(GameState* g);
int portrait_get_target(GameState* g);

// Renders a portrait encoded with MAKE_PORTRAIT(...) at screen-space (x, y)
void portrait_render_gl(int encoded_portrait,
                        int frame_offset,
                        int dst_x, int dst_y);

#endif

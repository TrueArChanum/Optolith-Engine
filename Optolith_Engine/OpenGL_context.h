
//  OpenGL_context.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "OpenGL_sprite_batch.h"

enum {  // maximum number of unique string+color combinations that can be stored at once
        MAX_TEXT_CACHE      = 128,
        // Text_batch_count with an LRU (Least Recently Used) pool
        MAX_TEXT_BATCHES    =  32,
        // maximum number of quads that each batch can hold before it needs to be flushed
        MAX_QUADS_PER_BATCH = 256   };

typedef struct {
    SpriteBatchGL sb;
    GLuint tex_id;     // texture this batch is bound to
    uint32_t stamp;    // last use counter
    bool in_use;
} TextBatchSlot;

typedef struct {
    bool valid;
    char text[128];
    GLTexture gltex;
    int w, h;
} TextCacheEntry;

typedef struct {

    //HACK
    SpriteBatchGL rect;
    SpriteBatchGL text;


    GLApp app;
    GLTexture white;

    // UI
    SpriteBatchGL hud;
    SpriteBatchGL darkness;
    SpriteBatchGL menu;
    SpriteBatchGL solid;

    // Shaia minigame
    SpriteBatchGL shaia;
    SpriteBatchGL shaia_bg_left;
    SpriteBatchGL shaia_bg_center;
    SpriteBatchGL shaia_bg_right;
    SpriteBatchGL shaia_bg_portcullis_batch_gl;
    SpriteBatchGL shaia_tile_batch;
    SpriteBatchGL shaia_hud_batch_gl;
    SpriteBatchGL shaia_face_batch_gl;

    // Clanker minigame
    GLTexture tex_goldpile;

    SpriteBatchGL clanker_bg;
    SpriteBatchGL clanker_solid;
    GLTexture     clanker_white;

    // Misc textures
    GLTexture tex_symbols;
    GLTexture tex_chassis;
    GLTexture tex_lever;
    GLTexture tex_currency;

    // Wurm
    GLTexture worm_texture;

    SpriteBatchGL wurm_bg;
    SpriteBatchGL wurm_food_batch;
    SpriteBatchGL wurm_hud_batch;
    SpriteBatchGL wurm_terrain_batch;
    SpriteBatchGL wurm_flash_batch;
    SpriteBatchGL wurm_marker_batch;
    SpriteBatchGL wurm_glow_batch;
    SpriteBatchGL wurm_worm_batch;
    SpriteBatchGL wurm_particle_batch;

    // Cursor TODO remove or merge!
    SpriteBatchGL cursor_batch;

} RendererContext;

//HACK
#define text_batch_gl         (g_ctx.text)
//HACK
#define rect_batch_gl         (g_ctx.rect)


typedef struct { float x, y; } Vec2f;
typedef struct { float r, g, b; } Vec3f;

// Global
extern RendererContext g_ctx;
extern GLTexture starter_background_gl;
extern float g_crt_progress;   // for CRT_COLLAPSE_SHADER
// Cursor & Slotmachine Symbols/Food
extern const int FOOD_ATLAS_STRIDE;
extern const int FOOD_ATLAS_PAD;
extern const int FOOD_ATLAS_COLS;
extern const int FOOD_ATLAS_ROWS;

// ✨ macro magic
#define g_app              (g_ctx.app)
#define g_white            (g_ctx.white)

#define hud_batch_gl       (g_ctx.hud)
#define darkness_batch_gl  (g_ctx.darkness)
#define menu_batch_gl      (g_ctx.menu)
#define solid_batch_gl     (g_ctx.solid)

#define shaia_batch_gl               (g_ctx.shaia)
#define shaia_bg_left_batch_gl       (g_ctx.shaia_bg_left)
#define shaia_bg_center_batch_gl     (g_ctx.shaia_bg_center)
#define shaia_bg_right_batch_gl      (g_ctx.shaia_bg_right)
#define shaia_bg_portcullis_batch_gl (g_ctx.shaia_bg_portcullis_batch_gl)
#define shaia_tile_batch             (g_ctx.shaia_tile_batch)
#define shaia_hud_batch_gl           (g_ctx.shaia_hud_batch_gl)
#define shaia_face_batch_gl          (g_ctx.shaia_face_batch_gl)

#define tex_goldpile_gl  (g_ctx.tex_goldpile)
#define clanker_bg_batch   (g_ctx.clanker_bg)
#define clanker_solid_batch (g_ctx.clanker_solid)
#define clanker_white_tex  (g_ctx.clanker_white)

#define tex_symbols        (g_ctx.tex_symbols)
#define tex_chassis        (g_ctx.tex_chassis)
#define tex_lever          (g_ctx.tex_lever)
#define tex_currency       (g_ctx.tex_currency)

#define cursor_sprite      (g_ctx.cursor_sprite)

#define worm_texture            (g_ctx.worm_texture)
#define wurm_bg_batch_gl       (g_ctx.wurm_bg)
#define wurm_food_batch_gl     (g_ctx.wurm_food_batch)
#define wurm_hud_batch_gl      (g_ctx.wurm_hud_batch)
#define wurm_terrain_batch_gl  (g_ctx.wurm_terrain_batch)
#define wurm_flash_batch_gl    (g_ctx.wurm_flash_batch)
#define wurm_marker_batch_gl   (g_ctx.wurm_marker_batch)
#define wurm_glow_batch_gl     (g_ctx.wurm_glow_batch)
#define wurm_worm_batch_gl     (g_ctx.wurm_worm_batch)
#define wurm_particle_batch_gl (g_ctx.wurm_particle_batch)

// Cursor TODO remove or merge!
#define cursor_batch_gl     (g_ctx.cursor_batch)

// Text stuff
#define TEXT_SCALE_BIG 2.0f

void draw_text_gl(const char* msg, int x, int y, SDL_Color color);
void draw_text_bigger_gl(const char* msg, int x, int y, SDL_Color color);

int measure_text_width(const char* msg);
void flush_text_batches(GLuint program,
                        float cam_x, float cam_y,
                        float time_s,
                        float resx, float resy);
void clear_text_batches(void);
void clear_text_cache(void);

// Render loop stuff
void gl_begin_frame();
void gl_end_frame();

// Draw primitives
void draw_rect_gl(int x, int y, int w, int h, SDL_Color color);
void draw_textured_rect_gl(GLuint tex, int x, int y, int w, int h, SDL_Color color);

// Cursor
void render_cursor_gl(void);
void render_cursor_gl_wurm(void); // TODO maybe merge em?

// SHADER_LAZER & SHADER_LIGHTNING NOTE: shaders expect pixel coordinates, not UV
typedef struct {
    bool active;
    Vec2f start;
    Vec2f end;
    float thickness;
    Vec3f color;
    float start_time;
    float duration;
} BeamEffect;

void render_lazer(Vec2f start, Vec2f end, float thickness, Vec3f color);
void render_lightning(Vec2f start, Vec2f end, float thickness, Vec3f color);


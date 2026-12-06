
// OpenGL_sprite_batch.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/* NOTE:
Thin wrapper matching current batch API (init/clear/add/flush), bound to a texture and a program.
*/

#pragma once

#include "OpenGL_batch.h"
#include "OpenGL_texture.h"
#include <SDL2/SDL.h>

typedef struct {
    GLBatch batch;     // the actual GLBatch inside
    GLTexture texture; // the texture bound for this batch
} SpriteBatchGL;

bool batch_init_gl(SpriteBatchGL* sb, GLTexture texture, int capacity_quads);
void batch_free_gl(SpriteBatchGL* sb);
void batch_clear_gl(SpriteBatchGL* sb);

void batch_add_quad_gl(SpriteBatchGL* sb,
                       float x, float y, float w, float h,
                       float u0, float v0, float u1, float v1,
                       SDL_Color color);

void batch_add_rotated_quad_gl(SpriteBatchGL* sb,
                               float x, float y, float w, float h,
                               float u0, float v0, float u1, float v1,
                               SDL_Color color,
                               float angle_deg);

void batch_flush_gl(SpriteBatchGL* sb, GLuint program,
                    float cam_x, float cam_y, float time_s, float res_x, float res_y);

void batch_add_gradient_quad_gl(SpriteBatchGL* sb,
                                float x, float y, float w, float h,
                                float u0, float v0, float u1, float v1,
                                SDL_Color c_tl,
                                SDL_Color c_tr,
                                SDL_Color c_bl,
                                SDL_Color c_br);

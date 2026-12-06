
// OpenGL_sprite_batch.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_sprite_batch.h"
#include <stdbool.h>

bool batch_init_gl(SpriteBatchGL* sb, GLTexture texture, int capacity_quads) {
    sb->texture = texture;
    return gl_batch_init(&sb->batch, capacity_quads);
}

void batch_free_gl(SpriteBatchGL* sb) { gl_batch_free(&sb->batch); }
// NOTE: Clear batches to prevent accidentally re‑drawing the last frame’s quads.
void batch_clear_gl(SpriteBatchGL* sb) { gl_batch_clear(&sb->batch); }

// NOTE: Wrapper; Adding geometry into a CPU‑side buffer. Nothing is drawn yet.
void batch_add_quad_gl(SpriteBatchGL* sb,
                       float x, float y, float w, float h,
                       float u0, float v0, float u1, float v1,
                       SDL_Color color)
{
    float r = color.r / 255.0f;
    float g = color.g / 255.0f;
    float b = color.b / 255.0f;
    float a = color.a / 255.0f;
    gl_batch_add_quad(&sb->batch, x,y,w,h, u0,v0,u1,v1, r,g,b,a);
}

void batch_add_rotated_quad_gl(SpriteBatchGL* sb,
                               float x, float y, float w, float h,
                               float u0, float v0, float u1, float v1,
                               SDL_Color color,
                               float angle_deg)
{
    float r = color.r / 255.0f;
    float g = color.g / 255.0f;
    float b = color.b / 255.0f;
    float a = color.a / 255.0f;

    // Call the low-level rotated quad function on the inner GLBatch
    gl_batch_add_rotated_quad(&sb->batch,
                              x, y, w, h,
                              u0, v0, u1, v1,
                              r, g, b, a,
                              angle_deg);
}

// NOTE: The buffer is uploaded to the GPU and rendered
void batch_flush_gl(SpriteBatchGL* sb, GLuint program,
                    float cam_x, float cam_y, float time_s, float res_x, float res_y)
{
    gl_batch_flush(&sb->batch, program, sb->texture.id, cam_x, cam_y, time_s, res_x, res_y);
}

void batch_add_gradient_quad_gl(SpriteBatchGL* sb,
                                float x, float y, float w, float h,
                                float u0, float v0, float u1, float v1,
                                SDL_Color c_tl,
                                SDL_Color c_tr,
                                SDL_Color c_bl,
                                SDL_Color c_br)
{
    gl_batch_add_gradient_quad(&sb->batch,
                               x,y,w,h,
                               u0,v0,u1,v1,
                               c_tl,c_tr,c_bl,c_br);
}


// OpenGL_batch.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/* NOTE:
VAO/VBO/EBO management for interleaved vertex format.

CPU-side staging buffers; add quads; flush via glDrawElements.

Configurable index type for WebGL1 compatibility.
*/

#pragma once

#include "OpenGL_init.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// Prefer GL_UNSIGNED_SHORT for WebGL1 compatibility
typedef unsigned short GLIndex;

typedef struct { float x,y; float r,g,b,a; float u,v; } GLVertex;

typedef struct {

    GLuint vao, vbo, ebo;
    size_t max_quads;
    size_t vertex_count; // current vertices
    size_t index_count;  // current indices
    GLVertex* vertices;  // size: max_quads * 4
    GLIndex*  indices;   // size: max_quads * 6

    bool initialized;    // Memory leak prevention
    uint32_t magic;
    uint32_t canary1;
    uint32_t canary2;
    const char* debug_name;

} GLBatch;               // SpriteBatchGL (sprite_batch_gl.h) is a wrapper around GLBatch

bool gl_batch_init(GLBatch* b, size_t max_quads);
void gl_batch_free(GLBatch* b);
void gl_batch_clear(GLBatch* b);

void gl_batch_add_quad(GLBatch* b,
                       float x, float y, float w, float h,
                       float u0, float v0, float u1, float v1,
                       float r, float g, float bl, float a);

void gl_batch_add_rotated_quad(GLBatch* b,
                               float x, float y, float w, float h,
                               float u0, float v0, float u1, float v1,
                               float r, float g, float bl, float a,
                               float angle_deg);

void gl_batch_flush(GLBatch* b, GLuint program, GLuint tex_id,
                    float cam_x, float cam_y, float time_s, float res_x, float res_y);

void gl_batch_add_gradient_quad(GLBatch* b,
                                float x, float y, float w, float h,
                                float u0, float v0, float u1, float v1,
                                SDL_Color c_tl,
                                SDL_Color c_tr,
                                SDL_Color c_bl,
                                SDL_Color c_br);

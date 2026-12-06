
// OpenGL_offscreen.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "OpenGL_texture.h"
#include "OpenGL_init.h"

// NOTE: GLOffscreen is the struct defined to represent an offscreen framebuffer object (FBO)

typedef struct {
    GLuint fbo;
    GLTexture color;   // RGBA8 color attachment sized to logical resolution
    int width, height;
} GLOffscreen;

// Global offscreen framebuffer used by the renderer
extern GLOffscreen g_off;

bool gl_offscreen_init(GLOffscreen* o, int width, int height);
void gl_offscreen_bind(GLOffscreen* o);
void gl_offscreen_unbind(void);
void gl_offscreen_free(GLOffscreen* o);
void gl_offscreen_resize(GLOffscreen* o, int width, int height);

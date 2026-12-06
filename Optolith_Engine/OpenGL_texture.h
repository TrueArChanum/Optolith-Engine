
// OpenGL_texture.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "OpenGL_init.h"

typedef struct {
    GLuint id;
    int width, height;
} GLTexture;

GLTexture gl_create_texture_from_png(const char* path);
GLTexture gl_create_white_1x1();
GLTexture gl_create_texture_from_surface(SDL_Surface* surf);

// Getter
GLTexture gl_get_fallback_white(void);



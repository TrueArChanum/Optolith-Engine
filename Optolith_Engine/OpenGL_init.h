
// OpenGL_init.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/* NOTE:
Create SDL GL context, initialize GLEW on desktop, set global GL state (viewport, blending).

Provide helpers for begin/end frame.

Provide shader compile/link helpers.
*/

#pragma once

#include <SDL2/SDL.h>
#include <stdbool.h>

#ifdef __EMSCRIPTEN__
// WebGL2 / OpenGL ES 3.0
#include <GLES3/gl3.h>
#else
#include <GL/glew.h>
#endif

typedef struct {
    SDL_Window* window;
    SDL_GLContext ctx;
    int width, height;
} GLApp;

bool gl_init(GLApp* app, const char* title, int width, int height, int scale);
void gl_shutdown(GLApp* app);

// Shader helpers
GLuint compile_shader(GLenum type, const char* src);
GLuint link_program(const char* vs_src, const char* fs_src,
                    const char* a0, const char* a1, const char* a2);

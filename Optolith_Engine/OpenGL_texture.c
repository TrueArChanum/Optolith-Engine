
// OpenGL_texture.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_texture.h"
#include <SDL2/SDL_image.h>
#include <SDL2/SDL.h>

// A single shared fallback texture so we don't create many 1x1 textures
static GLTexture g_fallback_white = {0};

static void ensure_fallback_texture_exists() {
    if (g_fallback_white.id != 0)
        return;

    unsigned char pixel[4] = {255, 255, 255, 255};

    glGenTextures(1, &g_fallback_white.id);
    glBindTexture(GL_TEXTURE_2D, g_fallback_white.id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    g_fallback_white.width  = 1;
    g_fallback_white.height = 1;

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 1, 1, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixel);

    glBindTexture(GL_TEXTURE_2D, 0);
}

GLTexture gl_create_texture_from_png(const char* path) {
    ensure_fallback_texture_exists();

    SDL_Surface* surf = IMG_Load(path);
    if (!surf) {
        SDL_Log("IMG_Load failed for '%s': %s — using fallback texture", path, IMG_GetError());
        return g_fallback_white;
    }

    SDL_Surface* conv = SDL_ConvertSurfaceFormat(surf, SDL_PIXELFORMAT_ABGR8888, 0); // NOTE: SDL_PIXELFORMAT_ABGR8888.
    // NOTE: On little-endian CPUs, ABGR8888 memory layout is actually RGBA, which matches GL_RGBA + GL_UNSIGNED_BYTE.

    SDL_FreeSurface(surf);

    if (!conv) {
        SDL_Log("ConvertSurfaceFormat failed for '%s' — using fallback texture", path);
        return g_fallback_white;
    }

    GLTexture tex = {0};

    glGenTextures(1, &tex.id);
    glBindTexture(GL_TEXTURE_2D, tex.id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    tex.width  = conv->w;
    tex.height = conv->h;

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 tex.width, tex.height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, conv->pixels);

    glBindTexture(GL_TEXTURE_2D, 0);
    SDL_FreeSurface(conv);

    // Safety: ensure no zero-sized textures ever escape
    if (tex.width <= 0 || tex.height <= 0 || tex.id == 0) {
        SDL_Log("Texture '%s' loaded but invalid (w=%d h=%d id=%u) — using fallback",
                path, tex.width, tex.height, tex.id);
        return g_fallback_white;
    }

    return tex;
}

GLTexture gl_create_white_1x1() {
    GLTexture tex = {0};
    unsigned char pixel[4] = {255,255,255,255};
    glGenTextures(1, &tex.id);
    glBindTexture(GL_TEXTURE_2D, tex.id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    tex.width = 1; tex.height = 1;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

GLTexture gl_create_texture_from_surface(SDL_Surface* surf) {
    ensure_fallback_texture_exists();

    SDL_Surface* conv =
    SDL_ConvertSurfaceFormat(surf, SDL_PIXELFORMAT_ABGR8888, 0);

    if (!conv) {
        SDL_Log("ConvertSurfaceFormat failed — using fallback texture");
        return g_fallback_white;
    }

    GLTexture tex = {0};

    glGenTextures(1, &tex.id);
    glBindTexture(GL_TEXTURE_2D, tex.id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    tex.width  = conv->w;
    tex.height = conv->h;

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 tex.width, tex.height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, conv->pixels);

    glBindTexture(GL_TEXTURE_2D, 0);
    SDL_FreeSurface(conv);

    if (tex.id == 0 || tex.width == 0 || tex.height == 0) {
        SDL_Log("Texture invalid — using fallback");
        return g_fallback_white;
    }

    return tex;
}

GLTexture gl_get_fallback_white(void) {
    return g_fallback_white;
}

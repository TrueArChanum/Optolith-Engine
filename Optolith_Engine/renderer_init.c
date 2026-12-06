
//  renderer_init.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "renderer_init.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"

#include "LightingSystem.h"
#include "ShadowSystem.h"

bool renderer_init(int w, int h) {

    if (!gl_offscreen_init(&g_off, w, h)) return false;
    if (!shaders_init()) return false;

    // 💗 Shaia stuff
    LightingSystem_Init(w, h);  // ☀️  TODO move?
    ShadowSystem_Init();        // 🌘 TODO move?

    gl_offscreen_bind(&g_off);

    glClearColor(0,0,0,1);
    glClear(GL_COLOR_BUFFER_BIT);

    gl_offscreen_unbind();

    g_white = gl_create_white_1x1();
    if (!g_white.id) return false;

    return true;
}

void renderer_shutdown() {
    // Text cache
    clear_text_cache();
    clear_text_batches();
    // Offscreen
    gl_offscreen_free(&g_off);

    ShadowSystem_Shutdown();
    LightingSystem_Shutdown();
    // Shaders
    shaders_shutdown();
    // GL context/window last
    gl_shutdown(&g_app);
}

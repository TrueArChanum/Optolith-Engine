
//  ShadowSystem.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "ShadowSystem.h"
#include "OpenGL_batch.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "OpenGL_texture.h"
#include "asset_manager.h"
#include <math.h>

static GLTexture s_shadowTex = {0};

// Simple quad for shadow blob (NDC is not used; we draw in screen space via uniforms)
static GLuint s_shadowVAO = 0;
static GLuint s_shadowVBO = 0;
static GLuint s_shadowEBO = 0;

// Global light direction
static float s_lightDirX = 0.0f;
static float s_lightDirY = 1.0f; // default: light from above

static void NormalizeLightDir(void) {
    float len = (float)sqrtf(s_lightDirX * s_lightDirX + s_lightDirY * s_lightDirY);
    if (len > 0.0001f) {
        s_lightDirX /= len;
        s_lightDirY /= len;
    } else {
        s_lightDirX = 0.0f;
        s_lightDirY = 1.0f;
    }
}

void ShadowSystem_SetLightDirection(float x, float y) {
    s_lightDirX = x;
    s_lightDirY = y;
    NormalizeLightDir();
}

static float ComputeShadowScale(float height) {
    const float base = 1.0f;
    const float min  = 0.6f;    // shadow never smaller than 60%, was 0.3f before
    const float maxH = 96.0f;   // Increase maxH so shrinking is slower was 32.0f

    float t = height / maxH;

    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    return base + (min - base) * t;
}

static void ShadowSystem_InitQuad(void) {
    if (s_shadowVAO) return;

    // Unit quad in local space: (-0.5..0.5) so scaling is symmetric
    // x, y, u, v
    float verts[] = {
        -0.5f, -0.5f, 0.0f, 0.0f,
        0.5f, -0.5f, 1.0f, 0.0f,
        0.5f,  0.5f, 1.0f, 1.0f,
        -0.5f,  0.5f, 0.0f, 1.0f,
    };
    GLIndex idx[] = {0, 1, 2, 2, 3, 0};

    glGenVertexArrays(1, &s_shadowVAO);
    glBindVertexArray(s_shadowVAO);

    glGenBuffers(1, &s_shadowVBO);
    glBindBuffer(GL_ARRAY_BUFFER, s_shadowVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    glGenBuffers(1, &s_shadowEBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s_shadowEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

    GLsizei stride = sizeof(float) * 4;

    // layout(location = 0) a_pos
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)(0));

    // layout(location = 2) a_uv
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(sizeof(float)*2));

    glBindVertexArray(0);
}

void ShadowSystem_Init(void) {
    ShadowSystem_InitQuad();

    // shadow_blob.png: soft circular alpha, centered
    s_shadowTex = asset_load_texture("Assets/shadow_blob.png");

    // Default: light from top-right-ish
    ShadowSystem_SetLightDirection(0.7f, 1.0f);
}

void ShadowSystem_Shutdown(void) {
    if (s_shadowTex.id) {
        glDeleteTextures(1, &s_shadowTex.id);
        s_shadowTex.id = 0;
    }

    if (s_shadowEBO) {
        glDeleteBuffers(1, &s_shadowEBO);
        s_shadowEBO = 0;
    }
    if (s_shadowVBO) {
        glDeleteBuffers(1, &s_shadowVBO);
        s_shadowVBO = 0;
    }
    if (s_shadowVAO) {
        glDeleteVertexArrays(1, &s_shadowVAO);
        s_shadowVAO = 0;
    }
}

void ShadowSystem_DrawShadow(float x, float y, float height) {
    if (!s_shadowVAO || !s_shadowTex.id) return;

    const float baseSize = 75.0f;
    float scale = ComputeShadowScale(height) * baseSize;

    const float offsetScale = 0.3f;
    float offsetX = s_lightDirX * height * offsetScale;
    float offsetY = s_lightDirY * height * offsetScale;

    float shadowX = x + offsetX;
    float shadowY = y + offsetY;

    GLuint prog = g_programs[SHADER_SHADOW];
    if (!prog) return;

    glUseProgram(prog);

    GLint uPos        = glGetUniformLocation(prog, "uPosition");
    GLint uScale      = glGetUniformLocation(prog, "uScale");
    GLint uTex        = glGetUniformLocation(prog, "uShadowTex");
    GLint uScreenSize = glGetUniformLocation(prog, "uScreenSize");

    if (uPos        >= 0) glUniform2f(uPos,        shadowX, shadowY);
    if (uScale      >= 0) glUniform1f(uScale,      scale);
    if (uTex        >= 0) glUniform1i(uTex,        0);
    if (uScreenSize >= 0) glUniform2f(uScreenSize, (float)g_off.width, (float)g_off.height);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, s_shadowTex.id);

    glBindVertexArray(s_shadowVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, (void*)0);
    glBindVertexArray(0);

    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}





//  LightingSystem.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

//TODO
/*
 * ===============================================================
 * FUTURE UPGRADE NOTE — HOW TO CONVERT TO A LIGHTMAP SYSTEM
 * ===============================================================
 *
 * Right now, the darkness shader receives all lights as uniforms
 * (uShaiaPos, uCandlePos[], etc.) and computes lighting per-pixel
 * by measuring distance to each light.
 *
 * This works, but it does NOT scale well:
 * - Every new light requires updating the shader
 * - Uniform arrays have hard limits
 * - Level design becomes painful
 * - No soft shadows or blur
 * - No colored lights (without more uniforms)
 *
 * The MODERN approach is to use a LIGHTMAP TEXTURE.
 *
 * ---------------------------------------------------------------
 * HOW A LIGHTMAP SYSTEM WORKS
 * ---------------------------------------------------------------
 *
 * 1. Create an offscreen framebuffer (FBO) the size of the screen.
 *   Example:
 *       lightmapFBO = createFBO(screenWidth, screenHeight);
 *
 * 2. Before drawing the world, bind the lightmap FBO and CLEAR IT
 *   to BLACK:
 *       glBindFramebuffer(GL_FRAMEBUFFER, lightmapFBO);
 *       glClearColor(0,0,0,1);
 *       glClear(GL_COLOR_BUFFER_BIT);
 *
 * 3. Render ALL lights into this FBO using ADDITIVE BLENDING:
 *       glBlendFunc(GL_ONE, GL_ONE);
 *
 *   For each light:
 *       - Draw a radial gradient sprite (white → transparent)
 *       - Scale it by the light radius
 *       - Tint it by the light color
 *       - Position it at the light’s screen position
 *
 *   This builds a full-screen texture where:
 *       0.0 = total darkness
 *       1.0 = fully lit
 *       >1.0 = very bright (can be clamped later)
 *
 * 4. After all lights are drawn, unbind the FBO and return to the
 *   main framebuffer.
 *
 * 5. In the DARKNESS shader, instead of computing distance to each
 *   light, simply SAMPLE the lightmap texture:
 *
 *       float light = texture(uLightMap, uv).r;
 *
 *   Then compute darkness:
 *       float alpha = uDarkness * (1.0 - light);
 *
 *   This means:
 *       - Unlimited lights
 *       - No shader changes when adding lights
 *       - Lights can be dynamic, static, animated, etc.
 *       - You can blur the lightmap for soft lighting
 *       - You can add colored lights easily
 *
 * 6. Draw the darkness mask as usual, but now it uses the lightmap.
 *
 * WHAT NEEDS TO CHANGE IN THIS PROJECT
 * ---------------------------------------------------------------
 *
 * - Add a lightmap FBO (same size as g_off)
 * - Replace LightingSystem_Begin/End with:
 *      Lightmap_Begin()
 *      Lightmap_AddLight()
 *      Lightmap_End()
 * - Darkness shader becomes extremely simple:
 *      sample lightmap → compute darkness
 * - Remove uCandlePos[], uShaiaPos, etc.
 *
 * ===============================================================
 */

#include "LightingSystem.h"
#include "OpenGL_batch.h"
#include "OpenGL_shaders.h"

static int s_lightWidth  = 0;
static int s_lightHeight = 0;

// Fullscreen quad for lights (NDC -1..1, UV 0..1)
static GLuint s_lightVAO = 0;
static GLuint s_lightVBO = 0;
static GLuint s_lightEBO = 0;

static void LightingSystem_InitQuad(void) {
    if (s_lightVAO) return;

    // x, y
    float verts[] = {
        -1.0f, -1.0f,
        1.0f, -1.0f,
        1.0f,  1.0f,
        -1.0f,  1.0f,
    };
    GLIndex idx[] = {0, 1, 2, 2, 3, 0};

    glGenVertexArrays(1, &s_lightVAO);
    glBindVertexArray(s_lightVAO);

    glGenBuffers(1, &s_lightVBO);
    glBindBuffer(GL_ARRAY_BUFFER, s_lightVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    glGenBuffers(1, &s_lightEBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s_lightEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

    GLsizei stride = sizeof(float) * 2;

    // layout(location = 0) a_pos
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)(0));

    glBindVertexArray(0);

}

void LightingSystem_Init(int width, int height) {
    s_lightWidth  = width;
    s_lightHeight = height;
    LightingSystem_InitQuad();
}

void LightingSystem_Shutdown(void) {
    if (s_lightEBO) {
        glDeleteBuffers(1, &s_lightEBO);
        s_lightEBO = 0;
    }
    if (s_lightVBO) {
        glDeleteBuffers(1, &s_lightVBO);
        s_lightVBO = 0;
    }
    if (s_lightVAO) {
        glDeleteVertexArrays(1, &s_lightVAO);
        s_lightVAO = 0;
    }
}

void LightingSystem_Begin(void) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE); // additive for lights
}


void LightingSystem_AddLight(const LightSource* light) {
    if (!light) return;
    if (!s_lightVAO) return;

    GLuint prog = g_programs[SHADER_LIGHT];
    if (!prog) return;

    glUseProgram(prog);

    GLint uPos       = glGetUniformLocation(prog, "uPosition");
    GLint uRadius    = glGetUniformLocation(prog, "uRadius");
    GLint uColor     = glGetUniformLocation(prog, "uColor");
    GLint uIntensity = glGetUniformLocation(prog, "uIntensity");

    if (uPos      >= 0) glUniform2f(uPos,       light->x, light->y);
    if (uRadius   >= 0) glUniform1f(uRadius,    light->radius);
    if (uColor    >= 0) glUniform3f(uColor,     light->r, light->g, light->b);
    if (uIntensity>= 0) glUniform1f(uIntensity, light->intensity);

    glBindVertexArray(s_lightVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, (void*)0);
    glBindVertexArray(0);

    glUseProgram(0);
}

// visual glitch/artefact BUG ? or lighs? -> shader y-axis coords?
void LightingSystem_DrawDarknessShaia(
    float darkness,
    float sx, float sy,          // Shaia
    float candle_x[6],           // candle X positions
    float candle_y[6],           // candle Y positions
    int candle_count
) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    GLuint prog = g_programs[SHADER_DARKNESS_SHAIA];
    glUseProgram(prog);

    // Darkness strength
    glUniform1f(glGetUniformLocation(prog, "uDarkness"), darkness);

    // Shaia bubble
    glUniform2f(glGetUniformLocation(prog, "uShaiaPos"), sx, sy);
    glUniform1f(glGetUniformLocation(prog, "uShaiaRadius"), 300.0f);

    // Upload candle positions as vec2 array
    // Build interleaved array: [x0,y0, x1,y1, x2,y2, ...]
    float candle_data[12]; // 6 candles * 2 floats
    for (int i = 0; i < candle_count; i++) {
        candle_data[i * 2 + 0] = candle_x[i];
        candle_data[i * 2 + 1] = candle_y[i];
    }

    GLint loc = glGetUniformLocation(prog, "uCandlePos");
    glUniform2fv(loc, candle_count, candle_data);

    // Candle radius
    glUniform1f(glGetUniformLocation(prog, "uCandleRadius"), 200.0f);

    // Draw fullscreen quad
    glBindVertexArray(s_lightVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);
    glBindVertexArray(0);

    glUseProgram(0);
}

void LightingSystem_End(void) {
    // Restore standard alpha blending for the rest of the frame
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // Leave GL_BLEND enabled; your sprite code expects it
}

int LightingSystem_GetWidth(void)  { return s_lightWidth;  }
int LightingSystem_GetHeight(void) { return s_lightHeight; }



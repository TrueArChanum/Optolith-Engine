
// OpenGL_shaders.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "OpenGL_init.h"

typedef enum {
    SHADER_BASIC = 0,
    SHADER_TINT,
    SHADER_RIPPLE,
    SHADER_DARKNESS,    // NOTE: for main_game Darkness mask
    SHADER_PRESENT,
    SHADER_WATER,
    SHADER_COLOR,
    SHADER_CRT,
    SHADER_WURM_GLOW,
    SHADER_FOOD,
    SHADER_LIGHT,
    SHADER_SHADOW,
    SHADER_DARKNESS_SHAIA, // for Shaia game Darkness mask
    SHADER_CRT_COLLAPSE,
    SHADER_LAZER,       // ☀️
    SHADER_LIGHTNING,   // ⚡
    SHADER_TEXT_RAINBOW,
    SHADER_METZLER_WORLD,
    SHADER_SPRITE,
    SHADER_COUNT
} ShaderID;

extern ShaderID g_post_shader_override;  // NOTE: default = SHADER_PRESENT

// Global array of compiled programs
extern GLuint g_programs[SHADER_COUNT];

bool shaders_init(void);    // compile/link and fill g_programs[]
void shaders_shutdown(void);


//  LightingSystem.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef LIGHTING_SYSTEM_H
#define LIGHTING_SYSTEM_H

#include <SDL2/SDL.h>
#include <GL/glew.h>
#include "LightSource.h"

// Initialize with logical resolution (same as g_off.width/height)
void LightingSystem_Init(int width, int height);
void LightingSystem_Shutdown(void);

// Call after world is rendered into g_off, but before gl_end_frame()
// Assumes g_off is currently bound (gl_begin_frame already did that).
void LightingSystem_Begin(void);
void LightingSystem_AddLight(const LightSource* light);

void LightingSystem_DrawDarknessShaia(
    float darkness,
    float sx, float sy,          // Shaia
    float candle_x[6],           // array of candle X positions
    float candle_y[6],           // array of candle Y positions
    int candle_count
);

void LightingSystem_End(void);

int LightingSystem_GetWidth(void);
int LightingSystem_GetHeight(void);

#endif

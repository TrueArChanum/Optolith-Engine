
//  ShadowSystem.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef SHADOW_SYSTEM_H
#define SHADOW_SYSTEM_H

#include <GL/glew.h>

// Initialize blob shadow system (loads texture, creates quad)
void ShadowSystem_Init(void);
void ShadowSystem_Shutdown(void);

// Global light direction for blob shadows (normalized)
void ShadowSystem_SetLightDirection(float x, float y);

// Draw a blob shadow for an entity at (x, y) with given "height"
// Coordinates are in offscreen pixel space (same as g_off).
// Assumes caller has blending enabled with appropriate blend func.
void ShadowSystem_DrawShadow(float x, float y, float height);

#endif

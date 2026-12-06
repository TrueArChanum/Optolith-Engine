
//  LightSource.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef LIGHT_SOURCE_H
#define LIGHT_SOURCE_H

typedef struct {
    float x, y;       // position in offscreen pixel space (same as g_off)
    float radius;     // radius in pixels
    float r, g, b;    // color
    float intensity;  // base brightness multiplier
} LightSource;

LightSource LightSource_Make(float x, float y,
                             float radius,
                             float r, float g, float b,
                             float intensity);

#endif

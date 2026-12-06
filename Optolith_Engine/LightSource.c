
//  LightSource.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "LightSource.h"

LightSource LightSource_Make(float x, float y,
                             float radius,
                             float r, float g, float b,
                             float intensity)
{
    LightSource l;
    l.x = x;
    l.y = y;
    l.radius = radius;
    l.r = r;
    l.g = g;
    l.b = b;
    l.intensity = intensity;
    return l;
}

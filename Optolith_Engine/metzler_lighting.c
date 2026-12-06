
// metzler_lightning.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_lighting.h"

// Simple lighting system scaffold

// This version does nothing except return the sector's base
// light level. You can expand it with flicker, strobe, fade,
// or dynamic lights later.

void Lighting_Update(float dt)
{
    (void)dt;
    // TODO:
    // - flicker lights
    // - strobe lights
    // - sector fade in/out
    // - dynamic lights (muzzle flash, explosions)
    // - thinker-based light effects
}

// Return final light level for a sector
unsigned char Lighting_SectorLight(const Sector* s)
{
    int l = s->light_level;

    if (l < 0)   l = 0;
    if (l > 255) l = 255;

    return (unsigned char)l;
}

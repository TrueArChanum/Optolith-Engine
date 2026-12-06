
// metzler_lightning.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"

// Update all lighting effects (flicker, strobe, fade, etc.)
void Lighting_Update(float dt);

// Get final light value for a sector (0–255)
unsigned char Lighting_SectorLight(const Sector* s);

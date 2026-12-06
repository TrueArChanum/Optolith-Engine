
// metzler_render_world.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"

// Upload CPU geometry → GPU buffers
void RenderWorld_UploadSubsector(Subsector* sub);

// Free GPU buffers
void RenderWorld_FreeSubsector(Subsector* sub);

// Draw a single subsector
void RenderWorld_DrawSubsector(const Subsector* sub);

// Draw all visible subsectors (BSP visibility)
void RenderWorld_Draw(void);

void free_buffer(GPUBuffer* b);

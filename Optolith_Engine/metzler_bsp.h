
// metzler_bsp.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"

#include <stdbool.h>

void BSP_Build(void);

int  BSP_PointInSubsector(float x, float y);

void BSP_CollectVisibleSubsectors(Vec2 cam_pos);
int  BSP_GetVisibleCount(void);
int  BSP_GetVisibleSubsector(int index);

// Optional: hitscan / LOS
bool BSP_LineOfSight(Vec2 a, Vec2 b);

void BSP_QueryCircle(Vec2 center, float radius,
                     int* out_ids, int* out_count);

void BSP_Free(void);

void Debug_DumpSubsectors(void);

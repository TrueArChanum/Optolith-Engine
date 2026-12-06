
// metzler_segs.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"

// Build initial seg list from world linedefs.
// Returns number of segs written to out_segs (up to max_segs).
int SegBuilder_BuildFromLinedefs(Seg* out_segs, int max_segs);

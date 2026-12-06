
// metzler_door.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"

// Open all doors with matching tag
void Door_OpenByTag(int tag);

// Close all doors with matching tag
void Door_CloseByTag(int tag);

// Toggle all doors with matching tag
void Door_ToggleByTag(int tag);

// Update door logic is handled by thinkers

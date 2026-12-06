
//  renderer_init.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdbool.h>

// wraps all the GL‑dependent setup
bool renderer_init(int w, int h);
void renderer_shutdown();


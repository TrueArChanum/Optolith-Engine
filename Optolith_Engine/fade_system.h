
// fade_system.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Start fading to black (screen darkens)
void start_fade_to_black(void);

// Start fading from black (screen brightens)
void start_fade_from_black(void);

// Returns true if a fade is currently active
bool is_fade_active(void);

// Update fade state and render overlay
void update_fade_gl(int window_w, int window_h);

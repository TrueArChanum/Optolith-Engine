
//  effects.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdint.h>
#include "config.h"

// visual feedback
void push_flash(int x, int y, const char* symbol, uint8_t frames);

void draw_flashes_gl(void);

void flash_magic_impact_blaze(int center_x, int center_y, int range, uint8_t duration);
void flash_magic_impact_freeze(int center_x, int center_y, int range, uint8_t duration);

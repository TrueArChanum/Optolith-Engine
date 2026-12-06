
// day_night.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "SDL.h"

// Forward declaration to avoid circular include
struct GameState;
typedef struct GameState GameState;

typedef enum { DAWN, DAY, DUSK, NIGHT } Phase;

void day_night_init(void);
void day_night_update(void);
Phase get_current_phase(void);
void day_night_render_gl(int window_w, int window_h, const GameState* state);

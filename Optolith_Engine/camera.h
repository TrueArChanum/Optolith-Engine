
//  camera.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "game_state.h"

// Simple 2D camera in world space
typedef struct Camera {
    float x;      // world-space offset applied in shader (u_cam.x)
    float y;      // world-space offset applied in shader (u_cam.y)
    float zoom;   // 1.0 = native, >1 = zoom in, <1 = zoom out (future use)
} Camera;

// Lifecycle
void camera_init(void);
void camera_update(const GameState* state);

// Accessors (optional helpers)
float camera_get_x(void);
float camera_get_y(void);
float camera_get_zoom(void);


//  camera.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "camera.h"

// WINDOW_WIDTH, WINDOW_HEIGHT, TILE_SIZE
#include "config.h" // IWYU pragma: keep

static Camera g_camera;

void camera_init(void) {
    g_camera.x    = 0.0f;
    g_camera.y    = 0.0f;
    g_camera.zoom = 1.0f;
}

// Center camera on player in world space
void camera_update(const GameState* state) {
    if (!state || !state->player_unit.movement) return;

    float px = (float)state->player_unit.movement->render_x;
    float py = (float)state->player_unit.movement->render_y;

    float half_w = (float)WINDOW_WIDTH  * 0.5f;
    float half_h = (float)WINDOW_HEIGHT * 0.5f;

    g_camera.x = half_w - (px + (float)TILE_SIZE * 0.5f);
    g_camera.y = half_h - (py + (float)TILE_SIZE * 0.5f);

    // 🔜 place for smoothing / clamping / shake / zoom
    // e.g. lerp(g_camera.x, target_x, 0.1f);
}

float camera_get_x(void) { return g_camera.x; }
float camera_get_y(void) { return g_camera.y; }
float camera_get_zoom(void){ return g_camera.zoom; }


// fade_system.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "fade_system.h"
#include "sprite_renderer.h"
#include "OpenGL_sprite_batch.h"
#include "SDL_colors.h"
#include "frame_time.h"
#include <stdbool.h>

// Fade directions
typedef enum {
    FADE_NONE,
    FADE_TO_BLACK,
    FADE_FROM_BLACK
} FadeDirection;

typedef struct {
    FadeDirection direction;
    uint8_t alpha;
    uint32_t last_update;
    bool active;
} FadeEffect;

static FadeEffect fade = { FADE_NONE, 0, 0, false };

void start_fade_to_black(void) {
    fade.direction   = FADE_TO_BLACK;
    fade.alpha       = 0;
    fade.last_update = g_frame_time.ticks;
    fade.active      = true;
}

void start_fade_from_black(void) {
    fade.direction   = FADE_FROM_BLACK;
    fade.alpha       = 255;
    fade.last_update = g_frame_time.ticks;
    fade.active      = true;
}

bool is_fade_active(void) {
    return fade.active;
}

void update_fade_gl(int window_w, int window_h) {
    if (!fade.active) return;

    Uint32 now = g_frame_time.ticks;
    const Uint32 fade_interval = 1;
    const Uint8  fade_step     = 5;

    if (now - fade.last_update < fade_interval) return;
    fade.last_update = now;

    if (fade.direction == FADE_TO_BLACK) {
        fade.alpha = (fade.alpha + fade_step >= 255) ? 255 : fade.alpha + fade_step;
        if (fade.alpha == 255) fade.active = false;
    } else if (fade.direction == FADE_FROM_BLACK) {
        fade.alpha = (fade.alpha <= fade_step) ? 0 : fade.alpha - fade_step;
        if (fade.alpha == 0) fade.active = false;
    }

    SDL_Color fade_color = COLOR_BLACK;
    fade_color.a = fade.alpha;

    batch_add_quad_gl(&overlay_batch_gl,
                      0.0f, 0.0f,
                      (float)window_w, (float)window_h,
                      0,0,1,1,
                      fade_color);

}

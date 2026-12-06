
//  frame_time.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "frame_time.h"

FrameTime g_frame_time = {0};

void frame_time_begin(void) {
    static Uint32 last_ticks = 0;
    Uint32 ticks = SDL_GetTicks();

    if (last_ticks == 0) {
        g_frame_time.delta_s = 0.016f; // assume ~60 FPS first frame
    } else {
        g_frame_time.delta_s = (ticks - last_ticks) / 1000.0f;
        if (g_frame_time.delta_s > 0.25f) g_frame_time.delta_s = 0.25f;
    }

    g_frame_time.ticks = ticks;
    last_ticks = ticks;
}

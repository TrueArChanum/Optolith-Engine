
//  frame_time.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "SDL.h"

enum {  FRAME_DELAY_MS = 16 };

typedef struct {
    Uint32 ticks;      // cached SDL_GetTicks() for this frame
    float   delta_s;   // seconds since last frame
} FrameTime;

extern FrameTime g_frame_time;

// NOTE: Called once at the start main_loop(), and not like SDL_GetTicks() over 9000 times elsewhere...
void frame_time_begin(void);



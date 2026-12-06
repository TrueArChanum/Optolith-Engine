
// day_night.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "day_night.h"
#include "OpenGL_context.h"
#include "frame_time.h"
#include "game_state.h"
#include "OpenGL_sprite_batch.h"

enum {  PHASE_COUNT       =  4,
        UPDATE_FREQUENCY  =  5  };

typedef struct {
    Uint8 r, g, b, a;
} Color;

static Uint32 cycle_start_time = 0;
static Phase current_phase = DAWN;
static Color last_color = {0};
static int frame_counter = 0;

static const Uint32 phase_durations[PHASE_COUNT] = {
    120000,   // DAWN:   ~2 min
    1080000,  // DAY:   ~18 min
    120000,   // DUSK:   ~2 min
    600000    // NIGHT: ~10 min
};

static Uint32 phase_start_times[PHASE_COUNT + 1];
static Uint32 total_cycle_length = 0;

// NOTE: ISSUE: Day/Night overlay looks noticeably darker in Electron/WebGL compared to GCC/OpenGL.
// TODO         This only affects rect_batch_gl overlays (e.g. day/night tint, targeting cursor).
//
// INVESTIGATION:
// - Verified shader channel order: pure red test showed channels are correct (no RGBA/BGRA swap).
// - Normalization of SDL_Color → float (0–255 → 0.0–1.0) is correct.
// - Tried shader-side gamma compensation (pow(color, gamma)), but results were bad
// - Adjusting alpha/brightness in phase_colors for Emscripten helped slightly,
//   but did not fully match GCC’s visual output.
//
// CONCLUSION:
// - Root cause appears to be Chromium/Electron’s sRGB compositing of semi-transparent quads.
// - Shader and vertex data are fine; the difference is in how the browser blends the canvas.
// - Current workaround attempts (gamma uniform, alpha tweaks) did not yield satisfactory results.
// - For now, overlays remain darker in Electron. Further tuning or Electron flags
//   (e.g. disable-color-correct-rendering) may be required for a proper fix.

static const Color phase_colors[PHASE_COUNT] = {
    {255, 180, 100, 100},  // DAWN  🌅
    {255, 255, 255, 0},    // DAY   ☀️
    {100, 80, 160, 120},   // DUSK  🌇
    {20, 20, 60, 150}      // NIGHT 🌑
};

static float smoothstep(float t) {
    return t * t * (3 - 2 * t);
}

static Uint8 lerp(Uint8 a, Uint8 b, float t) {
    return (Uint8)(a + (b - a) * t);
}

static void on_phase_change(Phase new_phase) {
    const char* names[] = { "DAWN", "DAY", "DUSK", "NIGHT" };
    printf("🕰️ Phase changed to: %s\n", names[new_phase]);
}

void day_night_init(void) {

    cycle_start_time = g_frame_time.ticks;
    current_phase = DAWN;
    last_color = (Color){0,0,0,0};
    frame_counter = 0;

    total_cycle_length = 0;
    for (int i = 0; i < PHASE_COUNT; ++i) {
        phase_start_times[i] = total_cycle_length;
        total_cycle_length += phase_durations[i];
    }
    phase_start_times[PHASE_COUNT] = total_cycle_length;

    if (total_cycle_length == 0) {
        SDL_Log("⚠️ total_cycle_length is 0; day-night disabled");
    }

    on_phase_change(current_phase);
}

Phase get_current_phase(void) {
    return current_phase;
}

void day_night_update(void) {
    if (total_cycle_length == 0) {
        // No cycle configured; keep last_color or set a default
        return;
    }

    Uint32 now = g_frame_time.ticks;
    Uint32 elapsed = (now - cycle_start_time) % total_cycle_length;

    int phase_index = 0;
    for (int i = 0; i < PHASE_COUNT; ++i) {
        if (elapsed < phase_start_times[i + 1]) {
            phase_index = i;
            break;
        }
    }

    Phase new_phase      = (Phase)phase_index;
    Uint32 phase_elapsed = elapsed - phase_start_times[phase_index];
    Uint32 phase_duration= phase_durations[phase_index];

    float phase_progress = 0.0f;
    if (phase_duration > 0) {
        phase_progress = smoothstep((float)phase_elapsed / (float)phase_duration);
    } else {
        SDL_Log("⚠️ phase_duration is 0 for phase %d; using progress=0", phase_index);
        phase_progress = 0.0f;
    }

    if (new_phase != current_phase) {
        current_phase = new_phase;
        on_phase_change(current_phase);
    }

    if (frame_counter % UPDATE_FREQUENCY != 0) {
        frame_counter++;
        return;
    }

    Color start   = phase_colors[phase_index];
    Color end     = phase_colors[(phase_index + 1) % PHASE_COUNT];
    Color current = (Color){
        lerp(start.r, end.r, phase_progress),
        lerp(start.g, end.g, phase_progress),
        lerp(start.b, end.b, phase_progress),
        lerp(start.a, end.a, phase_progress)
    };

    last_color = current;
    frame_counter++;
}

void day_night_render_gl(int window_w, int window_h, const GameState* state) {
    // Skip overlay if player is inside any house/cave
    if ((state->village_house && state->village_house->player_inside) ||
        (state->basement_house && state->basement_house->player_inside) ||
        (state->cave && state->cave->player_inside)) {
        return;
        }

        if (last_color.a == 0) return;

        SDL_Color overlay_color = { last_color.r, last_color.g, last_color.b, last_color.a };

    // Full-screen quad in screen space; rect_batch_gl is later flushed with cam (0,0) TODO replace rect_batch_gl?
    batch_add_quad_gl(&rect_batch_gl,
                      0.0f, 0.0f,
                      (float)window_w, (float)window_h,
                      0, 0, 1, 1,
                      overlay_color);
}

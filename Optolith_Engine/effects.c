
//  effects.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "effects.h"
#include "OpenGL_context.h"
#include "SDL.h"        // for draw_text, SDL_Color
#include "SDL_colors.h"
#include "camera.h"
#include "frame_time.h"
#include "game_init.h"

static FlashMarker flashes[MAX_FLASHES];
static uint8_t flash_count = 0;

void push_flash(int x, int y, const char* symbol, uint8_t frames) {
    if (flash_count >= MAX_FLASHES) return;
    flashes[flash_count++] = (FlashMarker){
        .x = x,
        .y = y,
        .duration = frames,
        .symbol = symbol,
        .useSprite = false,
        .atlasIndex = 0,
        .startTime = 0
    };
}

void draw_flashes_gl(void) {

    Uint32 now = g_frame_time.ticks;

    // world → screen via camera
    float cam_x = camera_get_x();
    float cam_y = camera_get_y();

    for (int i = 0; i < flash_count; i++) {
        int fx = flashes[i].x + (int)cam_x;
        int fy = flashes[i].y + (int)cam_y;

        // Fake 3D elevation
        fy -= SPRITE_ELEVATION_Y;

        int jitter_x = (int)rng_range(&world_rng, 5) - 2;
        int jitter_y = (int)rng_range(&world_rng, 5) - 2;
        fx += jitter_x;
        fy += jitter_y;

        if (flashes[i].useSprite) {
            Uint32 elapsed = now - flashes[i].startTime;
            int frameCycle = (elapsed / 125) % 4; // 0..3
            int frame      = 2 + frameCycle;      // frames 2–5

            SpriteSheet* sheet =
            (flashes[i].atlasIndex == 58) ? blaze_sheet : freeze_sheet;

            // This should write into effects_batch_gl (world→screen already applied)
            render_composed_tile_gl(sheet, frame, fx, fy, false);
        } else {
            int offset_x = 0;
            int offset_y = 0;
            if (flashes[i].symbol && strcmp(flashes[i].symbol, "*") == 0) {
                offset_x = 8;
                offset_y = 8;
            }
            fx += offset_x;
            fy += offset_y;

            if (flashes[i].symbol) {
                draw_text_gl(flashes[i].symbol, fx + 1, fy + 1, COLOR_TEXT_SHADOW);
                draw_text_gl(flashes[i].symbol, fx,     fy,     COLOR_TEXT_WHITE_SOFT);
            }
        }

        flashes[i].duration--;
    }

    // Compact active flashes
    uint8_t write_idx = 0;
    for (int i = 0; i < flash_count; i++) {
        if (flashes[i].duration > 0) {
            flashes[write_idx++] = flashes[i];
        }
    }
    flash_count = write_idx;
}

// 🔥 Blaze impact flashes (atlas index 59, frames 2–5)
void flash_magic_impact_blaze(int center_x, int center_y, int range, uint8_t duration) {
    for (int dx = -range; dx <= range; dx++) {
        for (int dy = -range; dy <= range; dy++) {
            if (abs(dx) + abs(dy) <= range) {
                if (flash_count >= MAX_FLASHES) return; // safety
                flashes[flash_count++] = (FlashMarker){
                    .x = (center_x + dx) * TILE_SIZE,
                    .y = (center_y + dy) * TILE_SIZE,
                    .duration = duration,
                    .symbol = NULL,
                    .useSprite = true,
                    .atlasIndex = 58,
                    .startTime = g_frame_time.ticks
                };
            }
        }
    }
}

// ❄️ Freeze impact flashes (atlas index 59, frames 2–5)
void flash_magic_impact_freeze(int center_x, int center_y, int range, uint8_t duration) {
    for (int dx = -range; dx <= range; dx++) {
        for (int dy = -range; dy <= range; dy++) {
            if (abs(dx) + abs(dy) <= range) {
                if (flash_count >= MAX_FLASHES) return; // safety
                flashes[flash_count++] = (FlashMarker){
                    .x = (center_x + dx) * TILE_SIZE,
                    .y = (center_y + dy) * TILE_SIZE,
                    .duration = duration,       // e.g. 32 for ~500 ms lifetime
                    .symbol = NULL,
                    .useSprite = true,
                    .atlasIndex = 59,           // Freeze atlas index
                    .startTime = g_frame_time.ticks
                };
            }
        }
    }
}


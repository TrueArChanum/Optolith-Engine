
// metzler_hud.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <stdio.h>
#include <SDL2/SDL.h>

#include "metzler_hud.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "frame_time.h"
#include "metzler_materials.h"
#include "metzler_player.h"
#include "SDL.h"              // for WINDOW_WIDTH / WINDOW_HEIGHT, draw_rect_gl, draw_text_gl
#include "OpenGL_context.h"   // draw_text_gl, draw_rect_gl

// Simple wrapper to your engine text rendering
static void draw_text(float x, float y, const char* text)
{
    draw_text_gl(text, (int)x, (int)y, COLOR_GREEN);
}

// Draw crosshair using engine rect drawing
// TODO? dynamic crosshair expansion when moving or firing? hit‑feedback color flash?
static void draw_crosshair(void)
{
    const int cx = WINDOW_WIDTH  / 2;
    const int cy = WINDOW_HEIGHT / 2;

    const int gap   = 3;   // empty space in the center
    const int len   = 6;   // length of each arm
    const int thick = 1;   // thickness of the line

    // Shadow offset (drawn first)
    const int sh = 1;

    SDL_Color shadow = COLOR_FILL_SHADOW;
    SDL_Color mainc  = COLOR_TEXT_WHITE_FADE;

    // SHADOW LAYER
    // Left
    draw_rect_gl(cx - gap - len + sh, cy - thick/2 + sh, len, thick, shadow);
    // Right
    draw_rect_gl(cx + gap + sh,       cy - thick/2 + sh, len, thick, shadow);
    // Top
    draw_rect_gl(cx - thick/2 + sh,   cy - gap - len + sh, thick, len, shadow);
    // Bottom
    draw_rect_gl(cx - thick/2 + sh,   cy + gap + sh,       thick, len, shadow);

    // MAIN CROSSHAIR
    // Left
    draw_rect_gl(cx - gap - len, cy - thick/2, len, thick, mainc);
    // Right
    draw_rect_gl(cx + gap,       cy - thick/2, len, thick, mainc);
    // Top
    draw_rect_gl(cx - thick/2,   cy - gap - len, thick, len, mainc);
    // Bottom
    draw_rect_gl(cx - thick/2,   cy + gap,       thick, len, mainc);
}

// Draw health + armor
static void draw_player_stats(void)
{
    char buf[64];

    snprintf(buf, sizeof(buf), "Health: %d", player.health);
    draw_text(10.0f, 10.0f, buf);

    snprintf(buf, sizeof(buf), "Armor: %d", player.armor);
    draw_text(10.0f, 20.0f, buf);
}

// Draw weapon cooldown
extern float g_fire_cooldown; // from weapons.c

static void draw_weapon_info(void)
{
    char buf[64];

    int ms = (int)(g_fire_cooldown * 1000.0f);
    snprintf(buf, sizeof(buf), "Cooldown: %d ms", ms);

    draw_text(10.0f, 30.0f, buf);
}

extern bool g_muzzle_flash;
extern float g_muzzle_timer;

static void draw_muzzle_flash(void)
{
    if (!g_muzzle_flash)
        return;

    // Fire animation material (ID depends on Materials_Init order)
    uint32_t tex = Material_GetTexture(4, SDL_GetTicks() * 0.001f);

    int w = 128;
    int h = 128;

    int x = (WINDOW_WIDTH  / 2) - (w / 2);
    int y = WINDOW_HEIGHT - h - 20;

    draw_textured_rect_gl(tex, x, y, w, h, COLOR_TEXT_WHITE_SOFT);
}

// Public API
void HUD_Draw(void)
{
    draw_player_stats();
    draw_weapon_info();
    draw_crosshair();
    draw_muzzle_flash();

    // Flush HUD batch
    batch_flush_gl(&rect_batch_gl,
                   g_programs[SHADER_BASIC],
                   0, 0,
                   g_frame_time.ticks * 0.001f,
                   WINDOW_WIDTH, WINDOW_HEIGHT);

    // NOW restore default texture
    rect_batch_gl.texture.id = g_white.id;
}



// wurm_starter_menu.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "wurm_starter_menu.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "frame_time.h"

WurmStarterMenu* wurm_menu_create(void) {

    WurmStarterMenu* m = calloc(1, sizeof(*m));

    if (!m) {
        return NULL;  // or handle error differently
    }

    m->selected = 0;
    m->fade_timer = 0.0f;
    m->done = false;
    m->result = WURM_MENU_NONE;
    return m;
}

void wurm_menu_destroy(WurmStarterMenu* m) {
    free(m);
}

void wurm_menu_update(WurmStarterMenu* m, float dt, InputManager* im) {

    if (m->fade_timer < 0.5f)
        m->fade_timer += dt;

    // 1) KEYBOARD / CONTROLLER
    if (im->up.justPressed || im->w.justPressed ||
        im->c_up.justPressed || im->c_lstick_up.justPressed)
    {
        m->selected = (m->selected + 3) % 4;
        play_sound("nav");
    }

    if (im->down.justPressed || im->s.justPressed ||
        im->c_down.justPressed || im->c_lstick_down.justPressed)
    {
        m->selected = (m->selected + 1) % 4;
        play_sound("nav");
    }

    // 2) MOUSE HOVER
    int mx, my;
    SDL_GetMouseState(&mx, &my);

    // Convert window coords → offscreen coords
    float scale = (float)g_cfg.scale;
    mx /= scale;
    my /= scale;

    for (int i = 0; i < 4; i++) {
        int x = 120;
        int y = 70 + i * 30;
        int w = 60;
        int h = 16;    // height of text line

        if (mx >= x && mx <= x + w &&
            my >= y && my <= y + h)
        {
            if (m->selected != i) {
                m->selected = i;
                play_sound("nav");
            }
        }
    }

    // 3) CONFIRM (keyboard/controller)
    if (im->enter.justPressed ||
        im->space.justPressed ||
        im->c_a.justPressed ||
        im->c_start.justPressed)
    {
        m->done = true;
        play_sound("confirm");

        switch (m->selected) {
            case 0: m->result = WURM_MENU_START;   break;
            case 1: m->result = WURM_MENU_OPTIONS; break;
            case 2: m->result = WURM_MENU_LEADERBOARD; break;
            case 3: m->result = WURM_MENU_QUIT;    break;
        }
    }

    // 4) CONFIRM (mouse click); TODO Hover glow effect
    Uint32 mouse = SDL_GetMouseState(NULL, NULL);
    if (mouse & SDL_BUTTON(SDL_BUTTON_LEFT)) {

        m->done = true;
        play_sound("confirm");

        switch (m->selected) {
            case 0: m->result = WURM_MENU_START;   break;
            case 1: m->result = WURM_MENU_OPTIONS; break;
            case 2: m->result = WURM_MENU_LEADERBOARD; break;
            case 3: m->result = WURM_MENU_QUIT;    break;
        }
    }

    // 5) CANCEL (ESC / B)
    if (im->escape.justPressed || im->c_b.justPressed) {
        m->done = true;
        m->result = WURM_MENU_QUIT;
        play_sound("confirm");
    }
}

//  Batch helper
static void wurm_batch_set_texture_gl(SpriteBatchGL* batch, GLuint tex_id) {
    batch->texture.id = tex_id;
}

void wurm_menu_render_gl(WurmStarterMenu* m, GLTexture background) {

    float alpha = (m->fade_timer >= 0.5f) ? 1.0f : (m->fade_timer / 0.5f);

    // BACKGROUND
    batch_clear_gl(&wurm_bg_batch_gl);
    wurm_batch_set_texture_gl(&wurm_bg_batch_gl, background.id);

    SDL_Color tint = {255, 255, 255, (Uint8)(alpha * 255)};

    batch_add_quad_gl(&wurm_bg_batch_gl,
                      0, 0,
                      g_off.width, g_off.height,
                      0.0f, 0.0f, 1.0f, 1.0f,
                      tint);

    batch_flush_gl(&wurm_bg_batch_gl,
                   g_programs[SHADER_BASIC],
                   0, 0,
                   g_frame_time.ticks * 0.001f,
                   g_off.width, g_off.height);

    // TEXT
    draw_text_bigger_gl("HYPERWURM IS BACK!", 30, 20, COLOR_ORANGE);

    const char* items[4] = {
        "START GAME",
        "OPTIONS",
        "LEADERBOARD",
        "QUIT"
    };

    for (int i = 0; i < 4; i++) {
        SDL_Color color = (i == m->selected) ? COLOR_DRAWGRAY : COLOR_RED;
        draw_text_gl(items[i], 120, 70 + i * 30, color);
    }
}

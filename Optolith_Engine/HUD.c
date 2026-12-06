
//  HUD.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

//NOTE: HUD is rendered in the electron browser now!

#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "frame_time.h"
#include "rules.h"
#include "HUD.h"
#include "SDL.h"
#include "OpenGL_shaders.h"

// TODO Render HUD - name (enemy) below (not above) the HUD!

// Same condition-to-color mapping as before
static SDL_Color get_condition_color_gl(Condition cond, Uint32 wound_time, Uint32 current_time) {
    int alpha = 192;

    if (cond >= C_VERLETZUNG && wound_time > 0 && current_time - wound_time < 2000) {
        alpha = ((current_time / 200) % 2) ? 128 : 64;
    }

    switch (cond) {
        case C_UNVERLETZT:   return (SDL_Color){0, 255, 0, alpha};
        case C_KRATZER:      return (SDL_Color){64, 255, 64, alpha};
        case C_VERLETZUNG:   return (SDL_Color){0, 0, 255, alpha};
        case C_WUNDE:        return (SDL_Color){255, 255, 0, alpha};
        case C_KRT_WUNDE:    return (SDL_Color){255, 128, 0, alpha};
        case C_FAT_WUNDE:    return (SDL_Color){255, 0, 0, alpha};
        case C_VER_WUNDE:    return (SDL_Color){0, 0, 0, alpha};
        default:             return (SDL_Color){128, 128, 128, alpha};
    }
}

// OpenGL HUD renderer
void draw_hud_gl(const Kaempfer* player) {
    int hud_x = 2;
    int hud_y = WINDOW_HEIGHT - HUD_HEIGHT - 2 - 24;

    SDL_Rect zones[TZ_COUNT] = {
        {hud_x + 5,  hud_y + 42, 4, 6},  // Left Foot
        {hud_x + 15, hud_y + 42, 4, 6},  // Right Foot
        {hud_x + 6,  hud_y + 36, 4, 6},  // Left Shin
        {hud_x + 14, hud_y + 36, 4, 6},  // Right Shin
        {hud_x + 7,  hud_y + 30, 4, 6},  // Left Thigh
        {hud_x + 13, hud_y + 30, 4, 6},  // Right Thigh
        {hud_x + 3,  hud_y + 20, 3, 6},  // Left Upper Arm
        {hud_x + 18, hud_y + 20, 3, 6},  // Right Upper Arm
        {hud_x + 4,  hud_y + 26, 3, 3},  // Left Forearm
        {hud_x + 17, hud_y + 26, 3, 3},  // Right Forearm
        {hud_x + 3,  hud_y + 29, 3, 3},  // Left Hand
        {hud_x + 18, hud_y + 29, 3, 3},  // Right Hand
        {hud_x + 5,  hud_y + 18, 4, 2},  // Left Shoulder
        {hud_x + 16, hud_y + 18, 4, 2},  // Right Shoulder
        {hud_x + 8,  hud_y + 18, 8, 6},  // Chest
        {hud_x + 7,  hud_y + 18, 10, 7}, // Back
        {hud_x + 8,  hud_y + 24, 8, 6},  // Abdomen
        {hud_x + 7,  hud_y + 6, 9, 9},   // Skull
        {hud_x + 9,  hud_y + 8, 5, 5},   // Face
        {hud_x + 10, hud_y + 15, 4, 3}   // Neck
    };

    int draw_order[TZ_COUNT] = {
        TZ_RUECKEN, TZ_SCHADEL, TZ_BAUCH, TZ_BRUST,
        TZ_GESICHT, TZ_HALSKANAL,
        TZ_LINKER_FUSS, TZ_RECHTER_FUSS,
        TZ_LINKES_SCHIENE, TZ_RECHTES_SCHIENE,
        TZ_LINKER_OBERSCHENKEL, TZ_RECHTER_OBERSCHENKEL,
        TZ_LINKER_OBERARM, TZ_RECHTER_OBERARM,
        TZ_LINKER_UNTERARM, TZ_RECHTER_UNTERARM,
        TZ_LINKE_HAND, TZ_RECHTE_HAND,
        TZ_LINKE_SCHULTER, TZ_RECHTE_SCHULTER
    };

    Uint32 current_time = g_frame_time.ticks;

    batch_clear_gl(&hud_batch_gl);

    // Bind white texture so colors show correctly
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_white.id);
    GLint uTexLoc = glGetUniformLocation(g_programs[SHADER_BASIC], "u_tex");
    glUniform1i(uTexLoc, 0);

    for (int i = 0; i < TZ_COUNT; ++i) {
        int zone = draw_order[i];
        SDL_Color color = get_condition_color_gl(player->zonenZustand[zone], 0, current_time);
        SDL_Rect r = zones[zone];
        batch_add_quad_gl(&hud_batch_gl,
                          (float)r.x, (float)r.y,
                          (float)r.w, (float)r.h,
                          0,0,1,1, color);
    }

    float time_s = g_frame_time.ticks * 0.001f;
    float resx   = (float)g_off.width;
    float resy   = (float)g_off.height;

    batch_flush_gl(&hud_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, time_s, resx, resy);
}


// Draws the HUD diagram for enemy
void draw_enemy_hud_right_gl(const Kaempfer* enemy) {
    int hud_x = WINDOW_WIDTH - HUD_WIDTH - 2;  // Right side
    int hud_y = WINDOW_HEIGHT - HUD_HEIGHT - 2 - 24;

    SDL_Rect zones[TZ_COUNT] = {
        {hud_x + 5,  hud_y + 42, 4, 6},  // Left Foot
        {hud_x + 15, hud_y + 42, 4, 6},  // Right Foot
        {hud_x + 6,  hud_y + 36, 4, 6},  // Left Shin
        {hud_x + 14, hud_y + 36, 4, 6},  // Right Shin
        {hud_x + 7,  hud_y + 30, 4, 6},  // Left Thigh
        {hud_x + 13, hud_y + 30, 4, 6},  // Right Thigh
        {hud_x + 3,  hud_y + 20, 3, 6},  // Left Upper Arm
        {hud_x + 18, hud_y + 20, 3, 6},  // Right Upper Arm
        {hud_x + 4,  hud_y + 26, 3, 3},  // Left Forearm
        {hud_x + 17, hud_y + 26, 3, 3},  // Right Forearm
        {hud_x + 3,  hud_y + 29, 3, 3},  // Left Hand
        {hud_x + 18, hud_y + 29, 3, 3},  // Right Hand
        {hud_x + 5,  hud_y + 18, 4, 2},  // Left Shoulder
        {hud_x + 16, hud_y + 18, 4, 2},  // Right Shoulder
        {hud_x + 8,  hud_y + 18, 8, 6},  // Chest
        {hud_x + 7,  hud_y + 18, 10, 7}, // Back
        {hud_x + 8,  hud_y + 24, 8, 6},  // Abdomen
        {hud_x + 7,  hud_y + 6, 9, 9},   // Skull
        {hud_x + 9,  hud_y + 8, 5, 5},   // Face
        {hud_x + 10, hud_y + 15, 4, 3}   // Neck
    };

    int draw_order[TZ_COUNT] = {
        TZ_RUECKEN, TZ_SCHADEL,
        TZ_BAUCH, TZ_BRUST,
        TZ_GESICHT, TZ_HALSKANAL,
        TZ_LINKER_FUSS, TZ_RECHTER_FUSS,
        TZ_LINKES_SCHIENE, TZ_RECHTES_SCHIENE,
        TZ_LINKER_OBERSCHENKEL, TZ_RECHTER_OBERSCHENKEL,
        TZ_LINKER_OBERARM, TZ_RECHTER_OBERARM,
        TZ_LINKER_UNTERARM, TZ_RECHTER_UNTERARM,
        TZ_LINKE_HAND, TZ_RECHTE_HAND,
        TZ_LINKE_SCHULTER, TZ_RECHTE_SCHULTER
    };

    Uint32 current_time = g_frame_time.ticks;

    batch_clear_gl(&hud_batch_gl);

    // Bind white texture so colors show correctly
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_white.id);
    GLint uTexLoc = glGetUniformLocation(g_programs[SHADER_BASIC], "u_tex");
    glUniform1i(uTexLoc, 0);

    for (int i = 0; i < TZ_COUNT; ++i) {
        int zone = draw_order[i];
        SDL_Color color = get_condition_color_gl(enemy->zonenZustand[zone], 0, current_time);
        SDL_Rect r = zones[zone];
        batch_add_quad_gl(&hud_batch_gl,
                          (float)r.x, (float)r.y,
                          (float)r.w, (float)r.h,
                          0,0,1,1, color);
    }

    float time_s = g_frame_time.ticks * 0.001f;
    float resx   = (float)g_off.width;
    float resy   = (float)g_off.height;

    batch_flush_gl(&hud_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, time_s, resx, resy);
}

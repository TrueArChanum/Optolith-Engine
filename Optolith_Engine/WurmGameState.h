
// WurmGameState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "GameStateManager.h"
#include "OpenGL_context.h"
#include "wurm_game.h"
#include "OpenGL_texture.h"

typedef enum { WURM_MODE_PLAY = 0, WURM_MODE_GAME_OVER } WurmMode;
enum { MAX_WURM_CELLS = 1024 };

typedef struct {
    GameStateInterface base;
    WurmGame* game;

    // CRT_COLLASPE effect when quitting
    bool crt_collapse_active;
    float crt_collapse_timer;

    // Sprite animation
    float worm_anim_accum;
    int   worm_anim_frame;   // 0 or 1

    float boss_anim_accum;
    int   boss_anim_frame;   // 0 or 1

    int   terrain_wall_variant; // 0..5 for maze walls

    WurmStage last_stage;

    bool defeat_sound_played;

    // for Particle effects
    float head_prev_x;
    float head_prev_y;
    float head_prev_dx;
    float head_prev_dy;

    int frame_count;

    int cell_px;

    int grid_w;
    int grid_h;

    WurmMode mode;

    SDL_Color color_wurm;
    SDL_Color color_food;
    SDL_Color color_border;

    float elapsed_time;

    // 🔥 Interpolation fields for player
    WurmCell prev_cells[MAX_WURM_CELLS];
    WurmCell curr_cells[MAX_WURM_CELLS];
    int prev_count;
    int curr_count;

    // 🔥 Interpolation fields for Boss
    WurmCell boss_curr_cells[MAX_WURM_BOSSES][MAX_WURM_CELLS];
    WurmCell boss_prev_cells[MAX_WURM_BOSSES][MAX_WURM_CELLS];
    int       boss_curr_count[MAX_WURM_BOSSES];
    int       boss_prev_count[MAX_WURM_BOSSES];
    float     boss_step_accum[MAX_WURM_BOSSES];
    float     boss_segment_explode_time[MAX_WURM_BOSSES][MAX_WURM_CELLS];

    float step_time;
    float step_accum;  // time since last logical step, for rendering

    float segment_explode_time[MAX_WURM_CELLS];

    // 🔍 Local camera for wurm
    float cam_x;
    float cam_y;
    bool  cam_follow_enabled;

    // 🔍 Interpolated head position (grid space)
    float interp_head_x;
    float interp_head_y;

    WurmAIType ai_mode;
    float ai_cooldown;
    float ai_timer;

    float ai_display_timer;
    float ai_error_timer;
    char  ai_error_msg[128];
    // SHADER_LAZER & SHADER_LIGHTNING
    BeamEffect lazer;
    BeamEffect lightning;

    bool mouse_was_down;

    // Mouse Marker
    int mouse_tile_x;
    int mouse_tile_y;
    bool mouse_tile_valid;

} WurmGameWrapper;

GameStateInterface* create_wurm_game_state(void);

// Helper if needed
bool wurm_game_finished(GameStateInterface* state);

void explode_segment(WurmCell cell, const WurmGameWrapper* w);

// Getter
WurmGame* wurm_state_get_game(GameStateInterface* state);
void wurm_update_music_for_stage(WurmGame* game);

// Krieg: SHADER_LAZER & SHADER_LIGHTNING
void krieg_apply_lightning(WurmGameWrapper* w, WurmCell from, WurmCell to);
void krieg_apply_lazer(WurmGameWrapper* w, WurmCell from, WurmCell to);


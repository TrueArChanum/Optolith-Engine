
//  slot_machine.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "OpenGL_texture.h"
#include "SDL_colors.h"

enum {  NUM_REELS               =    3 };   // Core machine parameters Part 1
enum {  PLAYER_GOLD             =    0 };
enum {  GAMEOVER_DURATION_MS    = 5000 };   // 💥 & 💵
enum {  MAX_PARTICLES           =  128 };

typedef struct {
    const char* symbols_path;
    const char* chassis_path;
    int reel_x, reel_y;
    int symbol_w, symbol_h;
    int reel_gap;
    int pad, stride;

    // HUD positions
    int hud_gold_x, hud_gold_y;
    int hud_spin_x, hud_spin_y;
    int hud_win_x,  hud_win_y;
    int hud_defeat_x, hud_defeat_y;
} SlotConfig;

typedef struct {
    bool active;
    int type;        // 0..5 index into currency sprite
    float x, y;
    float vx, vy;
    float life;
} Particle;

typedef struct {
    int gold;           // Slotmachine 💵
} SlotPlayer;

typedef struct Kaempfer Kaempfer;

typedef struct {
    // Gameplay
    int      gold;
    bool     spinning;
    bool     lever_pulling;
    bool     reel_locked[NUM_REELS];
    Uint32   lever_start;
    int      lever_frame;
    float    reel_pos[NUM_REELS];
    float    reel_start_pos[NUM_REELS];
    float    reel_target_pos[NUM_REELS];
    float    reel_overshoot_pos[NUM_REELS];
    Uint32   reel_start_time[NUM_REELS];
    Uint32   reel_fullspeed_end[NUM_REELS];
    Uint32   reel_decel_end[NUM_REELS];
    Uint32   reel_stop_time[NUM_REELS];
    int      last_payout;
    float    lever_elapsed;
    float    reel_elapsed[NUM_REELS];
    Uint32   win_flash_start;
    bool     win_flash_active;
    Uint32   hud_anim_start;
    char     defeat_msg[16];
    bool     bankrupt_active;
    Uint32   bankrupt_start;
    bool     cashout_active;
    Uint32   cashout_start;
    bool     lever_hovered;

    // Integration
    SlotPlayer  player;      // local mirror
    Kaempfer*   hero_ref;    // link to main game
    const SlotConfig* cfg;

    // mini‑game stores its own texture handles to GL assets
    GLTexture symbols_tex;
    GLTexture chassis_tex;
    GLTexture lever_tex;
    GLTexture currency_tex;

    // Particles
    Particle particles[MAX_PARTICLES];
    int burst_remaining;
    int burst_size;
    Uint32 burst_next_time;

    // Timing
    Uint32 last_update;
} SlotMachineState;

// Setup/teardown
void slot_machine_init(SlotMachineState* s, const SlotConfig* cfg,
                       GLTexture symbols, GLTexture chassis,
                       GLTexture lever, GLTexture currency,
                       Kaempfer* hero);
void slot_machine_shutdown(SlotMachineState* s);

// Game loop API
void handle_input_slot(SlotMachineState* s, SDL_Event* e);
void update_game_state_slot(SlotMachineState* s);
void render_frame_gl_slot(SlotMachineState* s);

// Slot machine presets (choose one)
extern SlotConfig slotmachine1_cfg;
extern SlotConfig slotmachine2_cfg;


//  SlotMachineGameState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "SlotMachineGameState.h"
#include "OpenGL_context.h"
#include "OpenGL_shaders.h"
#include "frame_time.h"
#include "math_utils.h"

static void handle_event(GameStateInterface* self, SDL_Event* event) {
    SlotMachineWrapper* w = (SlotMachineWrapper*)self;
    handle_input_slot(&w->sm, event);
}

static void update(GameStateInterface* self, Uint32 delta_time) {
    (void)delta_time;
    SlotMachineWrapper* w = (SlotMachineWrapper*)self;
    update_game_state_slot(&w->sm);

    // If overlays elapsed → mark finished
    if (w->sm.bankrupt_active &&
        (g_frame_time.ticks - w->sm.bankrupt_start >= GAMEOVER_DURATION_MS)) {
        w->finished = true;
    self->finished = true;
        }
        if (w->sm.cashout_active &&
            (g_frame_time.ticks - w->sm.cashout_start >= GAMEOVER_DURATION_MS)) {
            w->finished = true;
        self->finished = true;
            }
}

static void render(GameStateInterface* self) {
    SlotMachineWrapper* w = (SlotMachineWrapper*)self;
    render_frame_gl_slot(&w->sm);
}

static void slot_on_enter(GameStateInterface* self) {
    (void)self;

    slotmachine1_cfg = (SlotConfig) {   // TODO not used yet, maybe for Levelup?
        "Assets/symbols.png", "Assets/slotmachine.png",
        68, 40, 56, 56, 16, 12, 117+12,
        136, 8,
        124, WINDOW_HEIGHT - 187,
        136, WINDOW_HEIGHT - 187,
        136, WINDOW_HEIGHT - 187
    };

    slotmachine2_cfg = (SlotConfig) {   // used in DEAL -> vendor_menu.c
        "Assets/symbols2.png", "Assets/slotmachine2.png",
        107, 38, 24, 24, 20, 2, 24+2,
        120, 107,
        124, WINDOW_HEIGHT - 192,
        136, WINDOW_HEIGHT - 192,
        136, WINDOW_HEIGHT - 192
    };

    g_post_shader_override = SHADER_CRT;

    const char* slot_tracks[2] = {
        "lonely_witch",
        "red_curtain"
    };

    int index = safe_rng_range(&world_rng, 2);
    play_music_endless(slot_tracks[index]);
}

static void slot_on_exit(GameStateInterface* self) {
    SlotMachineWrapper* w = (SlotMachineWrapper*)self;

    // Sync gold back to main game hero
    slot_machine_shutdown(&w->sm);

    // Clear text caches used by GL text system (engine-level)
    clear_text_cache();
    clear_text_batches();

    g_post_shader_override = SHADER_PRESENT;

    free(w);
}

static bool is_finished(GameStateInterface* self) {
    if (self->has_been_popped) return false;
    return self->finished;
}

bool slot_machine_game_finished(GameStateInterface* state) {
    return ((SlotMachineWrapper*)state)->finished;
}

GameStateInterface* create_slot_machine_game_state(const SlotConfig* cfg,
                                                   GLTexture symbols,
                                                   GLTexture chassis,
                                                   GLTexture lever,
                                                   GLTexture currency,
                                                   Kaempfer* player)
{
    SlotMachineWrapper* w = (SlotMachineWrapper*)calloc(1, sizeof(SlotMachineWrapper));
    if (!w) return NULL;

    w->sm_tex_symbols  = symbols;
    w->sm_tex_chassis  = chassis;
    w->sm_tex_lever    = lever;
    w->sm_tex_currency = currency;

    w->cfg          = (cfg ? cfg : &slotmachine2_cfg);
    w->finished     = false;

    // Initialize slot machine state; mirror player gold
    slot_machine_init(&w->sm, w->cfg,
                      w->sm_tex_symbols,
                      w->sm_tex_chassis,
                      w->sm_tex_lever,
                      w->sm_tex_currency,
                      player);

    w->base.type = STATE_UNKNOWN; // or a dedicated enum if you add one
    w->base.handle_event = handle_event;
    w->base.update = update;
    w->base.render = render;
    w->base.on_enter = slot_on_enter;
    w->base.on_exit = slot_on_exit;
    w->base.is_finished = is_finished;
    w->base.finished = false;
    w->base.pause_when_covered = false;
    w->base.has_been_popped = false;
    w->base.has_started = false;

    return (GameStateInterface*)w;
}

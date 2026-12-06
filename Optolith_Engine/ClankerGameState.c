
//  ClankerGameState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "ClankerGameState.h"
#include "OpenGL_context.h"
#include "OpenGL_shaders.h"
#include "SDL.h"
#include "frame_time.h"
#include "rules.h"
#include <stdlib.h>

static void handle_event(GameStateInterface* self, SDL_Event* event) {
    ClankerWrapper* wrapper = (ClankerWrapper*)self;
    handle_input(&wrapper->state, event);
}

static void update(GameStateInterface* self, Uint32 delta_time) {

    (void)delta_time;

    ClankerWrapper* wrapper = (ClankerWrapper*)self;
    update_game_state(&wrapper->state);

    Uint32 now = g_frame_time.ticks;

    // NOTE: Music Loop
    if (wrapper->state.intro_playing) {

        if (now - wrapper->state.intro_start_time >= 26000) {   // intro time 26 sec
            wrapper->state.intro_playing = false;

            // Start endless loop
            play_music_endless("boss_battle_2_loop");
        }
    }

    if ((wrapper->state.cashing_out && now - wrapper->state.cash_out_start_time > 5000) ||
        (wrapper->state.bankrupt_paused && now - wrapper->state.bankrupt_start_time > 5000) ||
        (wrapper->state.victory_paused && now - wrapper->state.victory_start_time > 12000)) {
        self->finished = true;
    wrapper->finished = true;
        }
}

static void render(GameStateInterface* self) {
    ClankerWrapper* wrapper = (ClankerWrapper*)self;
    render_frame_gl(&wrapper->state, wrapper->background_gl);
}

static void on_enter(GameStateInterface* self) {
    ClankerWrapper* wrapper = (ClankerWrapper*)self;

    g_post_shader_override = SHADER_CRT;

    play_music("boss_battle_2_intro");

    wrapper->state.intro_start_time = g_frame_time.ticks;
    wrapper->state.intro_playing = true;
}

static void clanker_on_exit(GameStateInterface* self) {
    ClankerWrapper* wrapper = (ClankerWrapper*)self;

    clear_text_cache();
    clear_text_batches();

    // ✅ Sync cash back to main game
    if (wrapper->state.hero_ref) {
        int final_cash = (int)wrapper->state.player.cash;
        if (final_cash < 0) final_cash = 0;
        wrapper->state.hero_ref->gold = final_cash;

        // ✅ Sync shares back
        wrapper->state.hero_ref->clanker_shares = wrapper->state.player.shares_owned;
    }

    g_post_shader_override = SHADER_PRESENT;

    free(wrapper);
}

static bool is_finished(GameStateInterface* self) {
    if (self->has_been_popped) return false;
    return self->finished;
}

bool clanker_game_finished(GameStateInterface* state) {
    return ((ClankerWrapper*)state)->finished;
}

GameStateInterface* create_clanker_game_state(GLTexture background_gl, Kaempfer* player) {

    ClankerWrapper* wrapper = calloc(1, sizeof(ClankerWrapper));
    if (!wrapper) return NULL;

    wrapper->background_gl = background_gl;

    // 🧠 Warm up the stock graph with zig-zag values
    float base = 80.0f; // NOTE: we got this value 80.0f in update_game_state() too!
    for (int i = 0; i < GRID_X; i++) {
        float volatility = ((float)rand() * (1.0f / (float)RAND_MAX) * 2.0f) - 1.0f;
        float value = base + volatility * 20.0f;
        stock_values[i] = value;
        next_stock_value = value;
    }

    wrapper->state = (ClankerState){
        .player = {
            .cash = (float)(player ? player->gold : 1000.0f),
            .shares_owned = (player ? player->clanker_shares : 0)
        },
        .hero_ref = player,  // ✅ Link to main game player

        .buy = {
            .x = (int)(260 * SCALE_X),
            .y = BUTTON_Y,
            .w = (int)(BUTTON_WIDTH * SCALE_X),
            .h = (int)(BUTTON_HEIGHT * SCALE_Y),
            .label = "BUY",
            .hovered = false,
            .enabled = true
        },
        .sell = {
            .x = (int)(400 * SCALE_X),
            .y = BUTTON_Y,
            .w = (int)(BUTTON_WIDTH * SCALE_X),
            .h = (int)(BUTTON_HEIGHT * SCALE_Y),
            .label = "SELL",
            .hovered = false,
            .enabled = true
        },
        .cash_out = {
            .x = WINDOW_WIDTH - (int)(BUTTON_WIDTH * SCALE_X) - (int)(80 * SCALE_X),
            .y = BUTTON_Y,
            .w = (int)(BUTTON_WIDTH * SCALE_X),
            .h = (int)(BUTTON_HEIGHT * SCALE_Y),
            .label = "EXIT",
            .hovered = false,
            .enabled = true
        },
        // Use centralized frame time for consistency
        .last_update = g_frame_time.ticks,
        .last_click_time = 0,
        .game_start_time = g_frame_time.ticks,
        .mouse_down = 0,
        .flash_frames = 0,
        .cashing_out = false,
        .cash_out_start_time = 0,
        .bankrupt_triggered = false,
        .bankrupt_decay_phase = false,
        .bankrupt_zero_phase = false,
        .bankrupt_paused = false,
        .bankrupt_start_time = 0,
        .bankrupt_decay_multiplier = 1.0f,
        .victory_triggered = false,
        .victory_paused = false,
        .victory_start_time = 0
    };

    wrapper->base.handle_event = handle_event;
    wrapper->base.update = update;
    wrapper->base.render = render;
    wrapper->base.on_enter = on_enter;
    wrapper->base.on_exit = clanker_on_exit;
    wrapper->base.is_finished = is_finished;
    wrapper->base.finished = false;
    wrapper->base.pause_when_covered = false;
    wrapper->base.has_been_popped = false;

    return (GameStateInterface*)wrapper;
}

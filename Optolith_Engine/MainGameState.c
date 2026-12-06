
// MainGameState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "MainGameState.h"
#include "OpenGL_context.h"
#include "OpenGL_shaders.h"
#include "frame_time.h"
#include "game_loop.h"
#include "GameOverState.h"
#include "GameSession.h"
#include "memguard.h"
#include <stdlib.h>

static GameOutcome last_game_outcome = GAME_QUIT;

GameOutcome get_last_game_outcome(void) {
    return last_game_outcome;
}

static void handle_event(GameStateInterface* self, SDL_Event* event) {
    MainGameState* state = (MainGameState*)self;
    game_handle_event(state->logic, event, state->manager);
}

static bool update_darkness_logout(MainGameState* state, float dt) {
    InputManager* im = &state->logic->input;

    // 💗 Reset heartbeat stages when ESC is first pressed
    if (im->escape.pressed && !state->esc_hold_active) {
        state->esc_heartbeat_stage = 0;
    }

    // ☕ ESC hold logic
    if (im->escape.pressed) {
        state->esc_hold_active = true;
        state->esc_hold_timer += dt;
    } else {
        if (state->esc_hold_active) {
            state->esc_hold_timer -= dt;
            if (state->esc_hold_timer < 0.0f)
                state->esc_hold_timer = 0.0f;
           // if (state->esc_hold_timer == 0.0f)
            if (float_zero(state->esc_hold_timer))
                state->esc_hold_active = false;
        }
    }

    // 🌕 🌖 🌗 🌘 🌑 🌒 🌓 🌔 🌕 Darkness zoom
    float target = state->esc_hold_active
    ? (state->esc_hold_timer / 1.4f)
    : 0.0f;

    if (target > 1.0f) target = 1.0f;

    const float speed = 12.0f;
    state->esc_darkness += (target - state->esc_darkness) * dt * speed;

    // 💗 Reset heartbeat stages when darkness shrinks
    if (state->esc_darkness < 0.1f) {
        state->esc_heartbeat_stage = 0;
    }
    else if (state->esc_darkness < 0.5f && state->esc_heartbeat_stage > 1) {
        state->esc_heartbeat_stage = 1;
    }
    else if (state->esc_darkness < 0.9f && state->esc_heartbeat_stage > 2) {
        state->esc_heartbeat_stage = 2;
    }

    // 💗 Heartbeat AFTER darkness update
    if (state->esc_darkness > 0.1f && state->esc_heartbeat_stage < 1) {
        play_sound("heartbeat");
        state->esc_heartbeat_stage = 1;
    }

    if (state->esc_darkness > 0.5f && state->esc_heartbeat_stage < 2) {
        play_sound("heartbeat");
        state->esc_heartbeat_stage = 2;
    }

    if (state->esc_darkness > 0.9f && state->esc_heartbeat_stage < 3) {
        play_sound("heartbeat");
        state->esc_heartbeat_stage = 3;
    }

    // 💥 Trigger CRT collapse
    if (!state->crt_collapse_active && state->esc_hold_timer >= 1.4f) {
        state->crt_collapse_active = true;
        state->crt_collapse_timer = 0.0f;
        g_post_shader_override = SHADER_CRT_COLLAPSE;

        // 🔊 CRT power-off pop
        play_sound("power_off");
    }

    return false;
}

static bool update_crt_collapse(MainGameState* state, float dt) {
    if (!state->crt_collapse_active) {
        g_crt_progress = -1.0f;
        return false;
    }

    state->crt_collapse_timer += dt;

    float t = state->crt_collapse_timer / 0.6f;
    if (t > 1.0f) t = 1.0f;

    g_crt_progress = t;

    // End of collapse → exit game
    if (state->crt_collapse_timer >= 0.6f) {
        state->logic->suspended = true;
        state->base.finished = true;
        return true;
    }

    return false;
}

static void update(GameStateInterface* self, Uint32 delta_time) {
    MainGameState* state = (MainGameState*)self;

    // 🛡️ Guard against poisoned or freed logic
    if (!state->logic || is_poisoned_ptr(state->logic)) {
        self->finished = true;
        return;
    }

    float dt = g_frame_time.delta_s;

    // 🔥 1) ☕ Handle ESC → darkness → CRT collapse
    if (update_darkness_logout(state, dt))
        return; // logout finished

    if (update_crt_collapse(state, dt))
        return; // 💥 CRT collapse finished → exit

    // Mark started
    self->has_started = true;

        // GameOver return-to-menu logic
        if (state->game_over_pushed &&
            !state->logic->game_over_state_pushed &&
            state->logic->return_to_menu) {

            self->finished = true;
        state->outcome = GAME_RETURN_TO_MENU;
        return;
            }

            // Normal game update
            game_update(state->logic, delta_time, state->manager);

            // Push GameOverState if needed
            if (state->logic->game_over && !state->game_over_pushed) {

                bool victory = state->logic->game_victory;

                if (state->logic->suspended)
                    victory = false;

                GameStateInterface* game_over_state =
                create_game_over_state(victory, state->logic);

                push_state(state->manager, game_over_state);
                state->game_over_pushed = true;
            }
}

static void render(GameStateInterface* self) {
    MainGameState* state = (MainGameState*)self;
    game_render_gl(state->logic);  // call your GL-based renderer
}

static void game_on_exit(GameStateInterface* self) {
    MainGameState* state = (MainGameState*)self;
    last_game_outcome = state->outcome;

    if (state->logic && !is_poisoned_ptr(state->logic)) {

        if (state->logic->player) {
            g_session.preserved_hero = clone_kaempfer(state->logic->player);
            g_session.preserved_hero->owns_self = true;

            g_session.preserved_backpack_count = state->logic->backpack_count;
            memcpy(g_session.preserved_backpack, state->logic->backpack, sizeof(Item) * g_session.preserved_backpack_count);
        }

        game_state_destroy(state->logic);
        state->logic = NULL;
        clear_text_cache();
        clear_text_batches();
    }

    g_session.main_game_pushed = false;

    free(state);
}

static void on_enter(GameStateInterface* self) {
    (void)self;
}

static bool is_finished(GameStateInterface* self) {
    MainGameState* state = (MainGameState*)self;

    // ✅ Prevent premature popping before first frame
    if (!self->has_started) return false;

    if (self->has_been_popped) return false;

    if (state->game_over_pushed && state->manager->top == 0) {
        state->outcome = state->logic->return_to_menu ? GAME_RETURN_TO_MENU : GAME_QUIT;
        return true;
    }

    if (self->finished) {
        state->outcome = state->logic && state->logic->return_to_menu ? GAME_RETURN_TO_MENU : GAME_QUIT;
        return true;
    }

    return false;
}

GameStateInterface* create_main_game_state(GameState* game_logic, GameStateManager* manager) {

    MainGameState* state = calloc(1, sizeof(MainGameState));
    if (!state) return NULL;

    game_logic->manager = manager;

    state->base.has_been_popped = false;
    state->base.has_started = false;  // ✅ Initialize to false

    state->manager = manager;
    state->logic = game_logic;
    state->outcome = GAME_QUIT;
    state->initialized = false;
    state->game_over_pushed = false;

    state->base.type = STATE_MAIN_GAME;
    state->base.handle_event = handle_event;
    state->base.update = update;
    state->base.render = render;
    state->base.on_enter = on_enter;
    state->base.on_exit = game_on_exit;
    state->base.is_finished = is_finished;
    state->base.finished = false;
    state->base.pause_when_covered = true;

    return (GameStateInterface*)state;
}

GameOutcome get_main_game_outcome(GameStateInterface* state) {
    (void)state;
    return last_game_outcome;
}

MainGameState* get_active_main_game_state(GameStateManager* mgr) {
    GameStateInterface* top = current_state(mgr);
    if (!top) return NULL;

    if (top->type == STATE_MAIN_GAME)
        return (MainGameState*)top;

    return NULL;
}


// WurmMenuState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "WurmMenuState.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "WurmLeaderState.h"
#include "WurmOptionsState.h"
#include "asset_manager.h"
#include "frame_time.h"
#include "wurm_game.h"

//NOTE: game is launched in game_state.c via launch_wurm_game()

extern GameStateManager* wurm_gsm;
GameStateInterface* create_wurm_game_state(void);
GameStateInterface* create_wurm_ready_state(WurmGame* game);
WurmGame* wurm_state_get_game(GameStateInterface* state);

//  Simple CRT collapse helper (500ms) // TODO: Code duplication, blabla...
static bool wurm_menu_crt_active = false;
static float wurm_menu_crt_timer = 0.0f;

static void wurm_menu_trigger_crt(void) {
    wurm_menu_crt_active = true;
    wurm_menu_crt_timer = 0.0f;
    g_post_shader_override = SHADER_CRT_COLLAPSE;
    play_sound("power_off");
    Mix_HaltMusic();
}

static bool wurm_menu_update_crt(float dt) {
    if (!wurm_menu_crt_active) {
        g_crt_progress = -1.0f;
        return false;
    }

    wurm_menu_crt_timer += dt;

    float t = wurm_menu_crt_timer / 0.5f;
    if (t > 1.0f) t = 1.0f;

    g_crt_progress = t;

    return (wurm_menu_crt_timer >= 0.5f);
}

static void handle_event(GameStateInterface* self, SDL_Event* e) {
    WurmMenuState* s = (WurmMenuState*)self;

    if (e->type == SDL_QUIT) {
        s->result = WURM_MENU_QUIT;
        self->finished = true;
        return;
    }

    if (e->type == SDL_KEYDOWN && !e->key.repeat) {
        if (e->key.keysym.sym == SDLK_ESCAPE) {
            if (!wurm_menu_crt_active) {
                wurm_menu_trigger_crt();
            }
            return;
        }
    }

    if (e->type == SDL_CONTROLLERBUTTONDOWN) {
        switch (e->cbutton.button) {

            case SDL_CONTROLLER_BUTTON_B:
                if (!wurm_menu_crt_active) {
                    wurm_menu_trigger_crt();
                }
                return;

            case SDL_CONTROLLER_BUTTON_A:
                // Let the update() handle the actual menu selection
                // but we need to mark "enter" as pressed
                s->input.enter.justPressed = true;
                return;

            default:
                break;
        }
    }
}

static void update(GameStateInterface* self, Uint32 dt_ms) {

    (void)dt_ms;

    WurmMenuState* s = (WurmMenuState*)self;

    // Update input manager
    InputManager_Update(&s->input);

    float dt = g_frame_time.delta_s;

    // Prevent input leaking from previous state
    s->input_delay -= g_frame_time.delta_s;

    if (s->input_delay > 0.0f) {
        return;   // ignore all input for a short time
    }

    // Drive collapse animation
    if (wurm_menu_update_crt(dt)) {
        s->result = WURM_MENU_QUIT;
        self->finished = true;
        return;
    }

    // If collapsing, freeze menu
    if (wurm_menu_crt_active)
        return;

    // Normal menu logic
    wurm_menu_update(s->menu, dt, &s->input);

    // QUIT → trigger CRT collapse
    if (s->menu->done && s->menu->result == WURM_MENU_QUIT) {
        wurm_menu_trigger_crt();
        return;
    }


    // START / OPTIONS / LEADERBOARD / QUIT
    if (s->menu->done) {

        if (s->menu->result == WURM_MENU_OPTIONS) {
            // OPTIONS → push sub‑menu, keep starter menu alive
            s->menu->done = false;          // reset so we don't re-enter

            s->menu->result = WURM_MENU_NONE;   // 🫰 prevent "instant re-entering"

            play_sound("confirm");
            push_state(wurm_gsm, create_wurm_options_state());
            return;
        }

        if (s->menu->result == WURM_MENU_LEADERBOARD) {
            s->menu->done = false;
            s->menu->result = WURM_MENU_NONE;

            play_sound("confirm");
            push_state(wurm_gsm, create_wurm_leader_state());
            return;
        }

        // START / QUIT → normal behavior (finish this state)
        s->result = s->menu->result;
        self->finished = true;
    }
}

static void render(GameStateInterface* self) {
    WurmMenuState* s = (WurmMenuState*)self;

    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&wurm_food_batch_gl);
    clear_text_batches();

    wurm_menu_render_gl(s->menu, s->background);

    flush_text_batches(g_programs[SHADER_TEXT_RAINBOW],
                       0,0, g_frame_time.ticks*0.001f,
                       g_off.width, g_off.height);

    // Cursor + effects (screen-space)
    render_cursor_gl_wurm();

    if (wurm_food_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&wurm_food_batch_gl, g_programs[SHADER_BASIC],
                       0.0f, 0.0f,
                       g_frame_time.ticks*0.001f,
                       g_off.width, g_off.height);
    }
}

static void starter_on_enter(GameStateInterface* self) {
    WurmMenuState* s = (WurmMenuState*)self;

    s->input_delay = 0.2f;

    // RESET CRT collapse state
    wurm_menu_crt_active = false;
    wurm_menu_crt_timer = 0.0f;
    g_crt_progress = -1.0f;

    g_post_shader_override = SHADER_CRT; // NOTE: activate CRT FBO Shader only for WurmGame

    InputManager_Init(&s->input);

    s->background = asset_load_texture("Assets/Hyperwurm_Menu.png");
    s->menu = wurm_menu_create();
    s->result = WURM_MENU_NONE;

    play_music_endless("heartofmachine");
}

static void starter_on_exit(GameStateInterface* self) {
    WurmMenuState* s = (WurmMenuState*)self;

    WurmMenuResult result = s->result;  // keep before freeing

    // Cleanup
    if (s->background.id) {
        glDeleteTextures(1, &s->background.id);
        s->background.id = 0;
    }

    wurm_menu_destroy(s->menu);

    Mix_HaltChannel(-1);

    clear_text_cache();
    clear_text_batches();

    free(s);

    // Decide what happens next

    if (result == WURM_MENU_START) {

        GameStateInterface* base = create_wurm_game_state();
        if (!base) return;

        push_state(wurm_gsm, base);

        WurmGame* game_ptr = wurm_state_get_game(base);
        if (game_ptr) {
            push_state(wurm_gsm, create_wurm_ready_state(game_ptr));
        }
    }

    else if (result == WURM_MENU_QUIT) {

        // QUIT → return to main game → reset shader
        g_post_shader_override = SHADER_PRESENT;
    }

    else if (result == WURM_MENU_OPTIONS) {
        //...
    }

    // NONE → do nothing
}

static bool is_finished(GameStateInterface* self) {
    if (self->has_been_popped) return false;
    return self->finished;
}

GameStateInterface* create_wurm_menu_state(void) {
    WurmMenuState* s = calloc(1, sizeof(*s));
    if (!s) return NULL;

    s->base.handle_event = handle_event;
    s->base.update       = update;
    s->base.render       = render;
    s->base.on_enter     = starter_on_enter;
    s->base.on_exit      = starter_on_exit;
    s->base.is_finished  = is_finished;
    s->base.finished     = false;

    // Menu must always run while on top, even if there are states below it
    s->base.pause_when_covered = false;

    return (GameStateInterface*)s;
}

WurmMenuResult wurm_menu_state_result(GameStateInterface* state) {
    WurmMenuState* s = (WurmMenuState*)state;
    return s->result;
}



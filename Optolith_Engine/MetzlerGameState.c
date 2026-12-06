
// MetzlerGameState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "MetzlerGameState.h"
#include "InputManager.h"
#include "OpenGL_context.h"
#include "metzler_game.h"          // Game_Init, Game_Update, Game_Render
#include "metzler_player.h"        // for Mouse movement
#include "OpenGL_shaders.h"        // for g_post_shader_override
#include "MetzlerEditorState.h"

typedef struct {
    GameStateInterface base;
    bool quit;
    InputManager input;
    GameStateManager* gsm;
} MetzlerState;

static void metzler_on_enter(GameStateInterface* self)
{
    MetzlerState* st = (MetzlerState*)self;

    apply_metzler_config(); // renderer mode switch: 2D -> 2.5D

    g_post_shader_override = SHADER_CRT;

    InputManager_Init(&st->input);
    Game_Init();

    // 🖱️
    SDL_SetRelativeMouseMode(SDL_TRUE);

    play_music_endless("At_Dooms_Gate");
}

static void metzler_on_exit(GameStateInterface* self)
{

    SDL_PauseAudio(1);
    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    clear_text_cache();
    clear_text_batches();

    Game_Shutdown();

    g_post_shader_override = SHADER_PRESENT;    // reset FBO shader

    apply_main_game_config();

    free(self);
}

static void metzler_handle_event(GameStateInterface* self, SDL_Event* e)
{
    MetzlerState* st = (MetzlerState*)self;

    if (e->type == SDL_QUIT)
        st->quit = true;

    if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_ESCAPE)
        st->quit = true;

    // 🖱️
    if (e->type == SDL_MOUSEMOTION && !g_roll.active)
    {
        const float MOUSE_SENS = 0.0010f;
        player.angle += e->motion.xrel * MOUSE_SENS;
    }

    if (e->type == SDL_MOUSEBUTTONDOWN)
    {
        // 🔫 + 🖱️  (block only forward/backward roll shooting)
        if (e->button.button == SDL_BUTTON_LEFT)
        {
            bool vertical_roll =
            g_roll.active &&
            (g_roll.type == ROLL_FORWARD || g_roll.type == ROLL_BACKWARD);

            if (!vertical_roll)
                player_fire_weapon();
        }

        // 🪓 + 🖱️
        if (!g_roll.active && e->button.button == SDL_BUTTON_RIGHT)
            Player_MeleeAttack();
    }

    // 🖱️ Update mouse button state
    if (e->type == SDL_MOUSEBUTTONDOWN) {
        if (e->button.button == SDL_BUTTON_LEFT)
            st->input.mouse_left.pressed = true;

        if (e->button.button == SDL_BUTTON_RIGHT)
            st->input.mouse_right.pressed = true;
    }

    if (e->type == SDL_MOUSEBUTTONUP) {
        if (e->button.button == SDL_BUTTON_LEFT)
            st->input.mouse_left.pressed = false;

        if (e->button.button == SDL_BUTTON_RIGHT)
            st->input.mouse_right.pressed = false;
    }

    // 🗺️ Launch Map Editor
    if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_F8)
    {
        // Switch to editor mode
        GameStateInterface* editor = create_metzler_editor_state(st->gsm);

        push_state(st->gsm, editor);   // ← use the same manager the game is on
        return;
    }
}

static void metzler_update(GameStateInterface* self, Uint32 dt)
{
    MetzlerState* st = (MetzlerState*)self;

    InputManager_Update(&st->input);

    if (st->quit)
        self->finished = true;

    Game_Update(&st->input, dt * 0.001f);
}

static void metzler_render(GameStateInterface* self)
{
    (void)self;

    Game_Render();
}

static bool metzler_is_finished(GameStateInterface* self)
{
    return self->finished;
}

GameStateInterface* create_metzler_game_state(GameStateManager* gsm)
{
    MetzlerState* st = calloc(1, sizeof(MetzlerState));

    st->gsm = gsm;   // ← remember which stack we live on

    st->base.handle_event = metzler_handle_event;
    st->base.update       = metzler_update;
    st->base.render       = metzler_render;
    st->base.on_enter     = metzler_on_enter;
    st->base.on_exit      = metzler_on_exit;
    st->base.is_finished  = metzler_is_finished;
    //st->base.pause_when_covered = true; // BAD!

    return (GameStateInterface*)st;
}

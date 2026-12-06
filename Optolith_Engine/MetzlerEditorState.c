
// MetzlerEditorState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "MetzlerEditorState.h"
#include "GameStateManager.h"
#include "metzler_bsp.h"
#include "metzler_editor.h"
#include "OpenGL_shaders.h"
#include "metzler_editor_2d.h"
#include "metzler_editor_rebuild.h"
#include "metzler_editor_ui.h"
#include "metzler_game.h"
#include "InputManager.h"
#include "metzler_player.h"
#include "metzler_game.h"

typedef struct {
    GameStateInterface base;
    bool quit;
    InputManager input;
    GameStateManager* gsm;
} MetzlerEditorState;

static void editor_on_enter(GameStateInterface* self)
{
    MetzlerEditorState* st = (MetzlerEditorState*)self;

    g_post_shader_override = SHADER_PRESENT;

    InputManager_Init(&st->input);
    Editor_Init();

    SDL_PauseAudio(1);
    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    play_music_endless("heartofmachine");

}

static void editor_on_exit(GameStateInterface* self)
{
    (void)self;

    // 1) Final rebuild from editor data → engine world
    EditorRebuild_World();

    // 2) Now shut down editor-side stuff
    Editor_Shutdown();

    SDL_PauseAudio(1);
    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    // Restore stuff
    play_music_endless("At_Dooms_Gate");

    g_cfg.use_depth = true; // NOTE: if exited while 2D mode is active

    g_post_shader_override = SHADER_CRT;

    free(self);
}

static void editor_handle_event(GameStateInterface* self, SDL_Event* e)
{
    MetzlerEditorState* st = (MetzlerEditorState*)self;

    if (e->type == SDL_QUIT)
        st->quit = true;

    if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_ESCAPE)
        st->quit = true;

    // Mirror MetzlerGameState: mouse → player.angle
    if (g_editor_view == EDITOR_VIEW_3D && e->type == SDL_MOUSEMOTION) {
        const float MOUSE_SENS = 0.0010f;
        player.angle += e->motion.xrel * MOUSE_SENS;
    }

    Editor_HandleEvent(e);
}

static void editor_update(GameStateInterface* self, Uint32 dt)
{
    MetzlerEditorState* st = (MetzlerEditorState*)self;

    if (st->quit)
        self->finished = true;

    float dt_sec = dt * 0.001f;

    InputManager_Update(&st->input);

    if (g_editor_view == EDITOR_VIEW_2D) {
        // still run Editor_Update(dt_sec) below
        Editor_Update(dt_sec);
        return;
    }

    float yaw = player.angle;
    float c = cosf(yaw);
    float s = sinf(yaw);

    float speed = 10.0f * dt_sec;
    float strafe = 10.0f * dt_sec;

    // FORWARD/BACKWARD (gameplay basis)
    if (st->input.w.pressed) {
        player.pos.x +=  s * speed;
        player.pos.z +=  c * speed;
    }
    if (st->input.s.pressed) {
        player.pos.x -=  s * speed;
        player.pos.z -=  c * speed;
    }

    // STRAFE LEFT/RIGHT
    if (st->input.a.pressed) {
        player.pos.x -=  c * strafe;
        player.pos.z +=  s * strafe;
    }
    if (st->input.d.pressed) {
        player.pos.x +=  c * strafe;
        player.pos.z -=  s * strafe;
    }

    // VERTICAL MOVEMENT
    if (st->input.up.pressed)      player.pos.y += 10.0f * dt_sec;
    if (st->input.down.pressed)    player.pos.y -= 10.0f * dt_sec;

    // CAMERA SYNC
    g_cam.pos   = player.pos;
    g_cam.angle = player.angle;
    g_cam.pitch = 0.0f;
    g_cam.roll  = 0.0f;

    // VISIBILITY
    Vec2 cam = { player.pos.x, player.pos.z };
    BSP_CollectVisibleSubsectors(cam);

    // EDITOR LOGIC
    Editor_Update(dt_sec);
}

static void editor_render(GameStateInterface* self)
{
    (void)self;

    if (g_editor_view == EDITOR_VIEW_2D) {
        // 2D mode: do NOT draw the 3D world
        Editor2D_Render();
    } else {
        // 3D mode
        Game_Render();
    }

    EditorUI_Render();
}

static bool editor_is_finished(GameStateInterface* self)
{
    return self->finished;
}

GameStateInterface* create_metzler_editor_state(GameStateManager* gsm)
{
    MetzlerEditorState* st = calloc(1, sizeof(MetzlerEditorState));

    st->gsm = gsm; // store the manager pointer

    st->base.handle_event = editor_handle_event;
    st->base.update       = editor_update;
    st->base.render       = editor_render;
    st->base.on_enter     = editor_on_enter;
    st->base.on_exit      = editor_on_exit;
    st->base.is_finished  = editor_is_finished;
    //st->base.pause_when_covered = true; // WARNING this is problematic!

    return (GameStateInterface*)st;
}

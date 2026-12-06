
// metzler_game.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_game.h"
#include "metzler_world.h"
#include "metzler_map_loader.h"
#include "metzler_render_world.h"
#include "metzler_render_sprites.h"
#include "metzler_physics.h"
#include "metzler_actors.h"
#include "metzler_weapons.h"
#include "metzler_thinkers.h"
#include "metzler_hud.h"
#include "metzler_sound_events.h"
#include "metzler_bsp.h"
#include "metzler_player.h"
#include "InputManager.h"
#include "OpenGL_context.h"
#include "OpenGL_shaders.h"
#include "OpenGL_offscreen.h"
#include "frame_time.h"

static bool g_running = true;
// Global camera instance
Camera g_cam; // metzler_types.h

void Game_HandleEvent(SDL_Event* e)
{
    // Only keep quit handling
    if (e->type == SDL_QUIT)
        g_running = false;
}

void Game_Init(void)
{
    g_running = true;

    Player_Init();          // ⬅ FIRST: set pos, health = 100, etc.
    Actors_Init();          // ⬅ clear actors, set num_actors = 0

    g_cam.pos   = player.pos;
    g_cam.angle = player.angle;
    g_cam.pitch = 0.0f;
    g_cam.roll  = 0.0f;
    g_cam.fov   = 75.0f;

    g_cam.bob_timer = 0.0f;
    g_cam.bob_amount = 0.0f;
    g_cam.wobble_amount = 0.0f;

    g_cam.melee_shake = 0.0f;

    World_Init();

    metzler_load_all_enemies();   // load sprite banks

    Map_Load("Assets.pak");       // ⬅ build_test_map() now spawns Imps
    //    and they stay in actors[]

    Thinkers_Init();
    Weapons_Update(0);
}

void Game_Update(InputManager* input, float dt)
{
    if (!g_running) return;

    float now = g_frame_time.ticks * 0.001f; // convert ms → seconds

    //NOTE Mouse inputs are in metzler_handle_event() in MetzlerGameState.c

    Roll_InputBeginFrame();

    // Detect taps for ROLLs
    if (input->a.justPressed) {
        keyA.pressed_this_frame = true;
        if (now - keyA.last_press_time < DOUBLE_TAP_MAX)
            Try_Start_Roll(ROLL_LEFT, now);
        keyA.last_press_time = now;
    }

    if (input->d.justPressed) {
        keyD.pressed_this_frame = true;
        if (now - keyD.last_press_time < DOUBLE_TAP_MAX)
            Try_Start_Roll(ROLL_RIGHT, now);
        keyD.last_press_time = now;
    }

    if (input->w.justPressed) {
        keyW.pressed_this_frame = true;
        if (now - keyW.last_press_time < DOUBLE_TAP_MAX)
            Try_Start_Roll(ROLL_FORWARD, now);
        keyW.last_press_time = now;
    }

    if (input->s.justPressed) {
        keyS.pressed_this_frame = true;
        if (now - keyS.last_press_time < DOUBLE_TAP_MAX)
            Try_Start_Roll(ROLL_BACKWARD, now);
        keyS.last_press_time = now;
    }

    // Autofire
    if (input->mouse_left.pressed) {
        // Block shooting ONLY during forward/backward rolls
        if (!(g_roll.active &&
            (g_roll.type == ROLL_FORWARD || g_roll.type == ROLL_BACKWARD)))
        {
            player_fire_weapon(); // Weapons_Fire() handles cooldown
        }
    }

    // If rolling, we ignore normal movement/turn input
    if (!g_roll.active && !player.melee_camera_active) {
        // normal camera sync
        g_cam.pos   = player.pos;
        g_cam.angle = player.angle;

        player.sprinting = (input->space.pressed || input->c_a.pressed);

        // Movement
        if (input->w.pressed)        player_move_forward(dt);
        if (input->s.pressed)        player_move_backward(dt);
        if (input->a.pressed)        player_strafe_left(dt);
        if (input->d.pressed)        player_strafe_right(dt);

        if (input->left.pressed || input->c_lstick_left.pressed)
            player_turn_left(dt);
        if (input->right.pressed || input->c_lstick_right.pressed)
            player_turn_right(dt);

    }

    // Update roll state (movement + camera + invuln)
    Roll_Update(dt);
    Player_Update(dt);
    // APPLY HEAD BOB + WOBBLE
    if (!g_roll.active && !player.melee_camera_active) {
        g_cam.pos.y = player.pos.y + g_cam.bob_amount;
        g_cam.roll  = g_cam.wobble_amount;
        g_cam.pitch = 0.0f;
    }

    Physics_Update(dt);
    Actors_Update(dt);
    Weapons_Update(dt);
    Thinkers_Update(dt);

    Vec2 cam = { player.pos.x, player.pos.z };
    BSP_CollectVisibleSubsectors(cam);

    SoundEvents_Update();
}

void Game_Render(void)
{

    RenderWorld_Draw();
    RenderSprites_Draw();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    HUD_Draw();

    float t = g_frame_time.ticks * 0.001f;
    float w = (float)g_off.width;
    float h = (float)g_off.height;

    flush_text_batches(g_programs[SHADER_TEXT_RAINBOW],
                       0.0f, 0.0f,
                       t,
                       w, h);

    batch_flush_gl(&rect_batch_gl,
                   g_programs[SHADER_BASIC],
                   0.0f, 0.0f,
                   t,
                   w, h);
}

void Game_Shutdown(void)
{
    Actors_Shutdown();
    BSP_Free();
    metzler_free_all_enemies();
    World_Shutdown();

}


//  shaia_gameover_state.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shaia_gameover_state.h"
#include "OpenGL_context.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "asset_manager.h"
#include "frame_time.h"
#include "shaia_animations.h"

typedef struct {
    GameStateInterface base;
    float timer;
    GLTexture tex;
} ShaiaGameOverState;

static void render(GameStateInterface* self) {
    ShaiaGameOverState* s = (ShaiaGameOverState*)self;

    batch_clear_gl(&shaia_batch_gl);
    batch_set_texture_gl(&shaia_batch_gl, s->tex.id);

    batch_add_quad_gl(&shaia_batch_gl,
                      0, 0,
                      640, 360,
                      0, 0, 1, 1,
                      COLOR_WHITE);

    batch_flush_gl(&shaia_batch_gl,
                   g_programs[SHADER_BASIC],
                   0, 0,
                   g_frame_time.ticks * 0.001f,
                   640, 360);

    // Draw "しまった！" text
    draw_text_gl("Shimatta!", 20, 320, COLOR_WHITE);
    flush_text_batches(g_programs[SHADER_BASIC], 0, 0, g_frame_time.ticks * 0.001f, 640, 360);
}

static void update(GameStateInterface* self, Uint32 dt) {
    (void)dt;

    ShaiaGameOverState* s = (ShaiaGameOverState*)self;
    s->timer += g_frame_time.delta_s;

    if (s->timer >= 2.0f) {
        // No next state → exiting the stack ends the game
        self->finished = true;
    }
}

static bool is_finished(GameStateInterface* self) {
    return self->finished;
}

static void shaia_on_exit(GameStateInterface* self) {
    ShaiaGameOverState* s = (ShaiaGameOverState*)self;
    glDeleteTextures(1, &s->tex.id);

    // Restore main game defaults
    g_cfg.scale = 5;        // back to Resolution: 384x216 -> Scale x5
    g_cfg.fullscreen = true;
    apply_main_game_config();

    clear_text_cache();
    clear_text_batches();

    free(s);
}

GameStateInterface* create_shaia_gameover_state(void) {
    ShaiaGameOverState* s = calloc(1, sizeof(ShaiaGameOverState));
    if (!s) return NULL;

    s->tex = asset_load_texture("Assets/Shaia_GameOver.png");

    s->base.render      = render;
    s->base.update      = update;
    s->base.is_finished = is_finished;
    s->base.on_exit     = shaia_on_exit;
    s->base.finished    = false;

    s->timer = 0.0f;

    // when entering the state
    play_sound("shimatta");

    return (GameStateInterface*)s;
}

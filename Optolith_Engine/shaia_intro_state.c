
// shaia_intro_state.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shaia_intro_state.h"
#include "OpenGL_context.h"
#include "OpenGL_shaders.h"
#include "ShaiaGameState.h"
#include "asset_manager.h"
#include "frame_time.h"
#include "SDL_colors.h"
#include "shaia_animations.h"

typedef struct {
    GameStateInterface base;
    float timer;
    GLTexture intro_tex;
    GameStateManager* manager;   // pointer injected from main.c
} ShaiaIntroState;

static void render(GameStateInterface* self) {
    ShaiaIntroState* s = (ShaiaIntroState*)self;

    // Use Shaia's dedicated batch, NOT rect_batch_gl
    batch_clear_gl(&shaia_batch_gl);
    batch_set_texture_gl(&shaia_batch_gl, s->intro_tex.id);

    // Fullscreen quad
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
}

static void update(GameStateInterface* self, Uint32 dt) {
    (void)dt;

    ShaiaIntroState* s = (ShaiaIntroState*)self;
    s->timer += g_frame_time.delta_s;

    if (s->timer >= 2.0f) {
        GameStateInterface* game = create_shaia_game_state();
        shaia_game_set_manager(game, s->manager);   // ⭐ inject manager
        push_state(s->manager, game);
        self->finished = true;
    }
}

static bool is_finished(GameStateInterface* self) {
    return self->finished;
}

static void intro_on_enter(GameStateInterface* self) {

    (void)self;

    apply_shaia_config(); // 640x360 Resolution; Scale x3
}

static void intro_on_exit(GameStateInterface* self) {
    ShaiaIntroState* s = (ShaiaIntroState*)self;
    glDeleteTextures(1, &s->intro_tex.id);
    free(s);
}

GameStateInterface* create_shaia_intro_state(void) {
    ShaiaIntroState* s = calloc(1, sizeof(ShaiaIntroState));
    if (!s) return NULL;

    s->intro_tex = asset_load_texture("Assets/Shaia_Intro.png");

    s->base.render     = render;
    s->base.update     = update;
    s->base.on_enter   = intro_on_enter;
    s->base.is_finished= is_finished;
    s->base.on_exit    = intro_on_exit;
    s->base.finished   = false;

    return (GameStateInterface*)s;
}

// ⭐ setter for manager pointer
void shaia_intro_set_manager(GameStateInterface* state, GameStateManager* mgr) {
    ShaiaIntroState* s = (ShaiaIntroState*)state;
    s->manager = mgr;
}


//  wurm_intro_state.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "wurm_intro_state.h"
#include "InputManager.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "frame_time.h"

#include "asset_manager.h"

typedef struct {
    GameStateInterface base;
    float lifetime_timer; // only for auto-finish
    float input_delay;
    InputManager input;

    //Intro
    float fade_timer;     // only for fade-in
    float frame_timer;    // only for image frames
    GLTexture tex;
    int frame;

} WurmIntroState;

static void another_wurm_batch_set_texture_gl(SpriteBatchGL* batch, GLuint tex_id) {
    batch->texture.id = tex_id;
}

// Fade color helper
static SDL_Color fade_color(SDL_Color c, float f) {
    c.a = (Uint8)(f * 255);
    return c;
}

static void render(GameStateInterface* self) {

    (void)self;

    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&wurm_food_batch_gl);
    clear_text_batches();

    WurmIntroState* s = (WurmIntroState*)self;

    // Fade factor (0 → 1)
    float fade = s->fade_timer;
    if (fade > 1.0f) fade = 1.0f;

    // INTRO IMAGE FRAME DATA
    const float img_w = 259.0f;
    const float img_h = 360.0f;

    //const float u0 = (s->frame * img_w) / 777.0f;   no comment -.-
    //const float u1 = ((s->frame + 1) * img_w) / 777.0f;
    const float u0 = (s->frame * img_w) / 1036.0f;
    const float u1 = ((s->frame + 1) * img_w) / 1036.0f;


    // PRESERVE ASPECT RATIO via LETTERBOX

    // Scale image to fit screen HEIGHT (216 px)
    float scale = g_off.height / img_h;     // 216 / 360 = 0.6
    float target_w = img_w * scale;         // 259 * 0.6 = 155.4
    float target_h = g_off.height;          // 216

    // Center horizontally
    float x = (g_off.width - target_w) * 0.5f;
    float y = 0.0f;

    // DRAW INTRO IMAGE
    batch_clear_gl(&wurm_bg_batch_gl);
    another_wurm_batch_set_texture_gl(&wurm_bg_batch_gl, s->tex.id);

    SDL_Color white = {255,255,255,255};

    batch_add_quad_gl(&wurm_bg_batch_gl,
                      x, y,
                      target_w, target_h,
                      u0, 0.0f, u1, 1.0f,
                      white);

    batch_flush_gl(&wurm_bg_batch_gl,
                   g_programs[SHADER_BASIC],
                   0, 0,
                   g_frame_time.ticks * 0.001f,
                   g_off.width, g_off.height);

    // TEXT (FADE IN)
    draw_text_gl("     Hyper Wurm is back!", 70, 60, fade_color(COLOR_GOLD, fade));
    draw_text_gl("         By ArChanum", 70, 100, fade_color(COLOR_BLUE, fade));
    draw_text_gl("January, February, March & April, 2026",
                 40, 140, fade_color(COLOR_DRAWGRAY, fade));

    batch_flush_gl(&rect_batch_gl, g_programs[SHADER_BASIC],
                   0,0, g_frame_time.ticks*0.001f,
                   g_off.width, g_off.height);

    flush_text_batches(g_programs[SHADER_TEXT_RAINBOW],
                       0,0, g_frame_time.ticks*0.001f,
                       g_off.width, g_off.height);

    // CURSOR
    render_cursor_gl_wurm();
    batch_flush_gl(&wurm_food_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                   (float)g_off.width,
                   (float)g_off.height);
}

static void update(GameStateInterface* self, Uint32 dt) {

    (void)dt;

    WurmIntroState* s = (WurmIntroState*)self;

    InputManager_Update(&s->input);

    // Skip input
    s->input_delay -= g_frame_time.delta_s;
    if (s->input_delay <= 0.0f) {
        bool skip = s->input.enter.justPressed ||
        s->input.space.justPressed ||
        s->input.escape.justPressed ||
        s->input.c_a.justPressed ||
        s->input.c_b.justPressed;

        int mx, my;
        Uint32 mouse = SDL_GetMouseState(&mx, &my);
        skip |= (mouse & SDL_BUTTON(SDL_BUTTON_LEFT));

        if (skip) {
            self->finished = true;
            return;
        }
    }

    // Fade timer (0 → 1)
    s->fade_timer += g_frame_time.delta_s;
    if (s->fade_timer > 1.0f)
        s->fade_timer = 1.0f;

    // Frame animation timer
    s->frame_timer += g_frame_time.delta_s;
    if (s->frame_timer >= 0.5f) {
        s->frame_timer -= 0.5f;
        s->frame++;
        if (s->frame >= 4)
            s->frame = 3; // clamp on last frame
        //if (s->frame >= 3) -.-
        //    s->frame = 2; // clamp
    }

    // Lifetime timer
    s->lifetime_timer += g_frame_time.delta_s;
    if (s->lifetime_timer >= 3.0f)
        self->finished = true;
}


static bool is_finished(GameStateInterface* self) {
    return self->finished;
}

static void intro_on_enter(GameStateInterface* self) {
    WurmIntroState* s = (WurmIntroState*)self;

    s->input_delay = 0.2f;

    InputManager_Init(&s->input);

    // Intro "video"
    s->tex = asset_load_texture("intro.png");
    s->lifetime_timer = 0.0f;
    s->fade_timer = 0.0f;
    s->frame_timer = 0.0f;
    s->frame = 0;

}

static void intro_on_exit(GameStateInterface* self) {
    WurmIntroState* s = (WurmIntroState*)self;

    //Intro
    glDeleteTextures(1, &s->tex.id);

    free(s);
}

GameStateInterface* create_wurm_intro_state(void) {
    WurmIntroState* s = calloc(1, sizeof(WurmIntroState));
    if (!s) return NULL;

    s->base.render     = render;
    s->base.update     = update;
    s->base.is_finished= is_finished;
    s->base.on_enter   = intro_on_enter;
    s->base.on_exit    = intro_on_exit;
    s->base.finished   = false;

    return (GameStateInterface*)s;
}


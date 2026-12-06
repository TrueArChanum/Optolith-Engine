
// WurmOptionsState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "WurmOptionsState.h"
#include "SDL.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "WurmMenuState.h"
#include "frame_time.h"
#include "SDL.h"
#include "wurm_game.h"

#define OPT_BASE_Y 40
#define OPT_ROW_H  30

extern RuntimeConfig g_cfg;
extern void apply_main_game_config(void);

static void handle_event(GameStateInterface* self, SDL_Event* e) {
    WurmOptionsState* s = (WurmOptionsState*)self;

    if (e->type == SDL_QUIT) {
        s->done = true;
        s->result = OPT_BACK;
        self->finished = true;
        return;
    }
}

static void update(GameStateInterface* self, Uint32 dt_ms) {

    (void)dt_ms;

    WurmOptionsState* s = (WurmOptionsState*)self;
    InputManager_Update(&s->input);

    // Prevent input leaking from previous state
    s->input_delay -= g_frame_time.delta_s;
    if (s->input_delay > 0.0f)
        return;

    //  NAVIGATION (UP / DOWN)
    if (s->input.up.justPressed || s->input.w.justPressed ||
        s->input.c_up.justPressed || s->input.c_lstick_up.justPressed)
    {
        s->selected = (s->selected + 4) % 5;
        play_sound("nav");
    }

    if (s->input.down.justPressed || s->input.s.justPressed ||
        s->input.c_down.justPressed || s->input.c_lstick_down.justPressed)
    {
        s->selected = (s->selected + 1) % 5;
        play_sound("nav");
    }

    //  LEFT / RIGHT INPUT (keyboard + controller)
    bool left =
    s->input.left.justPressed ||
    s->input.c_left.justPressed ||
    s->input.c_lstick_left.justPressed;

    bool right =
    s->input.right.justPressed ||
    s->input.c_right.justPressed ||
    s->input.c_lstick_right.justPressed;

    if (left || right) {

        // FULLSCREEN toggle (YES/NO)
        if (s->selected == 3) {
            s->fullscreen = !s->fullscreen;
            play_sound("nav");
        }

        // LEFT adjustments
        if (left) {
            if (s->selected == 0 && s->sound_volume > 0) s->sound_volume--;
            if (s->selected == 1 && s->music_volume > 0) s->music_volume--;
            if (s->selected == 2 && s->scale > 1)        s->scale--;
            play_sound("nav");
        }

        // RIGHT adjustments
        if (right) {
            if (s->selected == 0 && s->sound_volume < 4) s->sound_volume++;
            if (s->selected == 1 && s->music_volume < 4) s->music_volume++;
            if (s->selected == 2 && s->scale < 10)        s->scale++;
            play_sound("nav");
        }
    }

    //  MOUSE SUPPORT
    int mx, my;
    Uint32 mouse = SDL_GetMouseState(&mx, &my);
    mx /= g_cfg.scale;
    my /= g_cfg.scale;

    // Hover selection
    for (int i = 0; i < 5; i++) {
        int x = 40;

        int base_y = OPT_BASE_Y;
        int row_h  = OPT_ROW_H;
        int y = base_y + i * row_h;

        int w = 280;
        int h = OPT_ROW_H;

        if (mx >= x && mx <= x + w &&
            my >= y && my <= y + h)
        {
            if (s->selected != i) {
                s->selected = i;
                play_sound("nav");
            }
        }
    }

    // CLICK TO ADJUST
    bool mouse_down = (mouse & SDL_BUTTON(SDL_BUTTON_LEFT));
    bool mouse_clicked = mouse_down && !s->mouse_was_down;
    s->mouse_was_down = mouse_down;

    if (mouse_clicked) {

        // SOUND (0–4)
        if (s->selected == 0) {
            if (mx < 200) {
                s->sound_volume = 0;
            } else {
                int box = (mx - 200) / 20;   // 0..3
                if (box < 0) box = 0;
                if (box > 3) box = 3;
                s->sound_volume = box + 1;   // 1..4
            }
            play_sound("nav");
        }

        // MUSIC (0–4)
        else if (s->selected == 1) {
            if (mx < 200) {
                s->music_volume = 0;
            } else {
                int box = (mx - 200) / 20;   // 0..3
                if (box < 0) box = 0;
                if (box > 3) box = 3;
                s->music_volume = box + 1;   // 1..4
            }
            play_sound("nav");
        }

        // SCALE (1–10)
        else if (s->selected == 2) {
            s->scale++;
            if (s->scale > 10) s->scale = 1;
            play_sound("nav");
        }

        // FULLSCREEN toggle
        else if (s->selected == 3) {
            s->fullscreen = !s->fullscreen;
            play_sound("nav");
        }
    }

    //  ACCEPT (ENTER / SPACE / A)
    bool mouse_accept =
    (mouse_clicked) && s->selected == 4;

    bool key_accept =
    (s->input.enter.justPressed ||
    s->input.space.justPressed ||
    s->input.c_a.justPressed) &&
    s->selected == 4;

    if (mouse_accept || key_accept) {
        g_cfg.sound_volume_steps = s->sound_volume;
        g_cfg.music_volume_steps = s->music_volume;
        g_cfg.scale              = s->scale;
        g_cfg.fullscreen         = s->fullscreen;

        apply_main_game_config();

        int music_vol = (g_cfg.music_volume_steps * MIX_MAX_VOLUME) / 4;
        Mix_VolumeMusic(music_vol);

        s->done = true;
        s->result = OPT_BACK;
        self->finished = true;
        play_sound("confirm");
    }

    //  CANCEL (ESC / B)
    if (s->input.escape.justPressed || s->input.c_b.justPressed) {
        s->done = true;
        s->result = OPT_BACK;
        self->finished = true;
        play_sound("confirm");
    }
}

static void render(GameStateInterface* self) {
    WurmOptionsState* s = (WurmOptionsState*)self;

    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&wurm_food_batch_gl);
    clear_text_batches();

    draw_text_gl("OPTIONS", 20, 15, COLOR_ORANGE);

    const char* labels[5] = {
        "SOUND VOLUME",
        "MUSIC VOLUME",
        "SCALE",
        "FULLSCREEN",
        "ACCEPT"
    };

    int base_y = OPT_BASE_Y;     // closer to title
    int row_h  = OPT_ROW_H;     // tighter spacing

    for (int i = 0; i < 5; i++) {

        SDL_Color color = (i == s->selected) ? COLOR_DRAWGRAY : COLOR_RED;
        int y = base_y + i * row_h;

        draw_text_gl(labels[i], 40, y, color);

        // SOUND + MUSIC (0–4 blocks)
        if (i < 2) {
            int value = (i == 0) ? s->sound_volume : s->music_volume;
            for (int b = 0; b < 4; b++) {
                SDL_Color c = (b < value) ? COLOR_ORANGE : COLOR_DRAWGRAY;
                draw_rect_gl(200 + b * 20, y, 16, 16, c);
            }
        }

        // SCALE (1–10)
        else if (i == 2) {
            char buf[16];
            sprintf(buf, "%dx", s->scale);
            draw_text_gl(buf, 200, y, COLOR_ORANGE);
        }

        // FULLSCREEN (YES/NO)
        else if (i == 3) {
            const char* val = s->fullscreen ? "YES" : "NO";
            draw_text_gl(val, 200, y, COLOR_ORANGE);
        }

        // ACCEPT → no widgets
    }

    batch_flush_gl(&rect_batch_gl,
                   g_programs[SHADER_BASIC],
                   0,0,
                   g_frame_time.ticks*0.001f,
                   g_off.width, g_off.height);

    flush_text_batches(g_programs[SHADER_TEXT_RAINBOW],
                       0,0,
                       g_frame_time.ticks*0.001f,
                       g_off.width, g_off.height);

    render_cursor_gl_wurm();

    if (wurm_food_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&wurm_food_batch_gl, g_programs[SHADER_BASIC],
                       0.0f, 0.0f,
                       g_frame_time.ticks*0.001f,
                       g_off.width, g_off.height);
    }
}

static void options_on_enter(GameStateInterface* self) {
    WurmOptionsState* s = (WurmOptionsState*)self;

    s->input_delay = 0.2f;

    InputManager_Init(&s->input);

    s->sound_volume = g_cfg.sound_volume_steps;
    s->music_volume = g_cfg.music_volume_steps;
    s->scale        = g_cfg.scale;
    s->fullscreen   = g_cfg.fullscreen;

    s->mouse_was_down = false;
    s->selected = 0;
    s->done = false;
    s->result = OPT_NONE;
}

static void options_on_exit(GameStateInterface* self) {

    // Apply 200ms input delay to the parent menu (if it exists)
    if (wurm_gsm->top >= 0) {
        GameStateInterface* parent = wurm_gsm->stack[wurm_gsm->top];
        if (parent) {
            // Only apply to WurmMenuState
            WurmMenuState* menu = (WurmMenuState*)parent;
            menu->input_delay = 0.2f;
        }
    }

    free(self);
}

static bool is_finished(GameStateInterface* self) {
    return self->finished;
}

GameStateInterface* create_wurm_options_state(void) {
    WurmOptionsState* s = calloc(1, sizeof(*s));

    s->base.handle_event = handle_event;
    s->base.update       = update;
    s->base.render       = render;
    s->base.on_enter     = options_on_enter;
    s->base.on_exit      = options_on_exit;
    s->base.is_finished  = is_finished;
    s->base.pause_when_covered = false;

    return (GameStateInterface*)s;
}

WurmOptionsResult wurm_options_state_result(GameStateInterface* state) {
    return ((WurmOptionsState*)state)->result;
}

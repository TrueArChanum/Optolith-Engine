
//  wurm_ready_state.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "wurm_ready_state.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "frame_time.h"

/*
#include "password.h" // NOTE Future Secret; currently disabled.

static void draw_text_centered_gl(const char* text, int cx, int y, SDL_Color col);

static void render_password_block(WurmGame* g, int center_x, int y_pw) {

    PasswordReward r = wurm_game_get_last_reward(g);
    WurmStage stage = wurm_game_get_stage(g);

    if (r == PW_NONE || wurm_stage_get_type(stage) == WURM_STAGE_TYPE_KRIEG)
        return;

    char buf[64];
    char pw[5];

    ChestType chest =
    (r == PW_GREEN) ? CHEST_GREEN :
    (r == PW_BLUE)  ? CHEST_BLUE  :
    CHEST_RED;

    password_generate(worldSeed, chest, pw);

    SDL_Color col =
    (r == PW_GREEN) ? COLOR_GREEN :
    (r == PW_BLUE)  ? COLOR_BLUE  :
    COLOR_RED;

    snprintf(buf, sizeof(buf),
             "%s PASSWORD: %s",
             (r == PW_GREEN) ? "GREEN" :
             (r == PW_BLUE)  ? "BLUE"  :
             "RED",
             pw);

    draw_text_centered_gl(buf, center_x, y_pw, col);
}

static void play_reward_sound(WurmGame* g) {
    if (!g) return;

    PasswordReward r = wurm_game_get_last_reward(g);
    if (r != PW_NONE) {
        play_sound_on_channel("found", -1);
    }
}
*/

static void safe_strcpy_trunc(char* dst, size_t dst_size, const char* src) {
    if (!dst || dst_size == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }

    // Copy at most dst_size - 1 characters
    strncpy(dst, src, dst_size - 1);
    dst[dst_size - 1] = '\0';
}

void wurm_wrap_text(const char* src,
                     char out_lines[MAX_READY_LINES][MAX_READY_LINE_LEN],
                     int max_width_px,
                     int* out_line_count) {

    char buffer[256];
    safe_strcpy_trunc(buffer, sizeof(buffer), src);

    char* token = strtok(buffer, " ");
    char line[256] = {0};
    int line_index = 0;

    while (token && line_index < MAX_READY_LINES) {

        char test[256];

        size_t line_len = strlen(line);
        size_t tok_len  = strlen(token);

        // Build test = current line + token + space
        memcpy(test, line, line_len);
        memcpy(test + line_len, token, tok_len);
        test[line_len + tok_len] = ' ';
        test[line_len + tok_len + 1] = '\0';

        int w = measure_text_width(test);

        // If adding this token exceeds width → commit current line
        if (w > max_width_px && line_len > 0) {

            safe_strcpy_trunc(out_lines[line_index],
                              MAX_READY_LINE_LEN,
                              line);
            line_index++;

            // Reset line
            line[0] = '\0';
            line_len = 0;
        }

        // ALWAYS append the token (fixes missing words/punctuation)
        size_t cur_len = strlen(line);
        if (cur_len + tok_len + 2 < sizeof(line)) {
            memcpy(line + cur_len, token, tok_len);
            line[cur_len + tok_len] = ' ';
            line[cur_len + tok_len + 1] = '\0';
        }

        token = strtok(NULL, " ");
    }

    // Commit final line
    if (line_index < MAX_READY_LINES) {
        safe_strcpy_trunc(out_lines[line_index],
                          MAX_READY_LINE_LEN,
                          line);
        line_index++;
    }

    *out_line_count = line_index;
}

static const char* random_stage_messages[] = {
    "NEW RULES: Corners kill; straight trails break; Walls break too. Powerups unleash Lazer or Lightning. Beams strike the nearest foe when collected. Leaving the arena is fatal. Outlast your enemies!",
    "A true Hyperwurm never retreats and never surrenders!",
    "Steel ur segments. The next challenge awaits.",
    "    Only the bold slither onward.",
    "    Ur hunger is ur destiny.",
    "    Do not eat tainted food!",
    " The grid bends to those who dare.",
    "Stretch those coils... it's showtime.",
    "Try not to tie urself in a knot out there.",
    "Remember: walls hurt. Food helps.",
    "     Wiggle with purpose.",
    "Let's see what this stage tastes like.",
    " The maze shifts. The wurm adapts.",
    "    Every cell hides a story.",
    "Only a fool would eat something so foul.",
    "    The grid remembers ur steps.",
    "    Beware the quiet corners.",
    " Something slithers in the dark...",
    " Hyperwurm! The lovechild of Godzilla and a V12 combustion engine.",
    "        Ready..? Go!",
    "A Hyperwurm must keep moving to breathe vaporized gasoline, as it relies on a method called obligate ram ventilation. If it stops moving, it risks suffocation!"
};

const char* get_random_stage_message(void) {
    int count = sizeof(random_stage_messages) / sizeof(random_stage_messages[0]);

    // NOTE: Skip index 0 (cause KRIEG rules)
    int index = rng_range(&world_rng, count - 1) + 1;

    return random_stage_messages[index];
}

static void draw_text_centered_gl(const char* text, int cx, int y, SDL_Color col) {

    int w = measure_text_width(text);
    int x = cx - w / 2;
    draw_text_gl(text, x, y, col);
}

static void render(GameStateInterface* self) {

    WurmReadyState* s = (WurmReadyState*)self;
    WurmGame* g = s->game;

    batch_clear_gl(&rect_batch_gl);
    clear_text_batches();
    batch_clear_gl(&wurm_food_batch_gl);

    // Dynamic layout based on actual resolution
    int W = g_off.width;
    int H = g_off.height;

    int center_x = W / 2;
     // Vertical anchors (percentages tuned for readability)
    int y_stage         = (int)(H * 0.08f);             // Stage title
    int y_block_top     = y_stage + (int)(H * 0.08f);   // HIGHSCORE
    int block_line_step = (int)(H * 0.08f);             // CALORIES
    int y_msg           = (int)(H * 0.40f);             // Message block (KRIEG or normal)
    //int y_pw            = (int)(H * 0.64f);             // Password block NOTE: disabled
    int y_prompt        = (int)(H * 0.88f);             // "Press ENTER"
    int line_step       = (int)(H * 0.08f);             // Line spacing (auto-scales)

    WurmStage stage = wurm_game_get_stage(g);

    // Stage title
    char stage_buf[64];
    snprintf(stage_buf, sizeof(stage_buf),
             "STAGE %02d", (int)stage);

    draw_text_centered_gl(stage_buf, center_x, y_stage, COLOR_BLUE);

    char buf[64];

    // HIGHSCORE
    snprintf(buf, sizeof(buf), "HIGHSCORE %d", wurm_game_get_highscore(g));
    draw_text_centered_gl(buf, center_x, y_block_top, COLOR_GREEN);

    // CALORIES
    snprintf(buf, sizeof(buf), "CALORIES %d", wurm_game_get_pending_calories(g));
    draw_text_centered_gl(buf, center_x, y_block_top + block_line_step, COLOR_RED);

    // Message block (KRIEG rules OR normal stage messages)
    //PasswordReward r = wurm_game_get_last_reward(g); // NOTE: currently disabled.
    PasswordReward r = PW_NONE; // NOTE: temporary: force-disable reward

    if (r != PW_NONE && wurm_stage_get_type(stage) != WURM_STAGE_TYPE_KRIEG) {

        draw_text_centered_gl("Do take notes!",
                              center_x,
                              y_msg,
                              COLOR_GOLD);

    } else {

        WurmStageType stype = wurm_stage_get_type(stage);

        if (stype == WURM_STAGE_TYPE_KRIEG) {

            // Wrap KRIEG rules exactly like normal messages
            char krieg_wrapped[MAX_READY_LINES][MAX_READY_LINE_LEN];
            int krieg_line_count = 0;

            // same wrap width normal messages use
            int max_width_px = (int)(W * 0.80f);

            wurm_wrap_text(
            random_stage_messages[0],   // KRIEG rules (index 0)
            krieg_wrapped,
            max_width_px,
            &krieg_line_count
            );

            // Draw wrapped KRIEG lines
            for (int j = 0; j < krieg_line_count; j++) {
                draw_text_centered_gl(krieg_wrapped[j],
                                      center_x,
                                      y_msg + j * line_step,
                                      COLOR_BAR_BLUE);
            }
        } else {

            // Normal random stage messages
            int count = wurm_game_get_stage_message_line_count(g);

            for (int i = 0; i < count; i++) {
                const char* line = wurm_game_get_stage_message_line(g, i);

                draw_text_centered_gl(line,
                                      center_x,
                                      y_msg + i * line_step,
                                      COLOR_GOLD);
            }
        }
    }

    // Password block (NOTE: currently disabled)
    //render_password_block(g, center_x, y_pw);

    // Prompt
    draw_text_centered_gl("Press <ENTER> to begin.",
                          center_x,
                          y_prompt,
                          COLOR_DRAWGRAY);

    // Flush batches
    batch_flush_gl(&rect_batch_gl, g_programs[SHADER_BASIC],
                   0,0, g_frame_time.ticks*0.001f,
                   g_off.width, g_off.height);

    flush_text_batches(g_programs[SHADER_TEXT_RAINBOW],
                       0,0, g_frame_time.ticks*0.001f,
                       g_off.width, g_off.height);

    render_cursor_gl_wurm();

    batch_flush_gl(&wurm_food_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                   (float)g_off.width,
                   (float)g_off.height);
}

static void update(GameStateInterface* self, Uint32 dt_ms) {

    (void)dt_ms;

    WurmReadyState* s = (WurmReadyState*)self;
    WurmGame* g = s->game;

    // Drip CALORIES → HIGHSCORE
    if (wurm_game_is_drip_active(g)) {

        int pending = wurm_game_get_pending_calories(g);

        if (pending > 0) {
            int drip = 8;
            int amount = (pending >= drip) ? drip : pending;

            wurm_game_set_pending_calories(g, pending - amount);
            wurm_game_add_highscore(g, amount);
        }

        if (wurm_game_get_pending_calories(g) <= 0) {
            wurm_game_set_pending_calories(g, 0);
            wurm_game_set_drip_active(g, false);
        }
    }

    // Input handling (skip)
    InputManager_Update(&s->input);
    s->input_delay -= g_frame_time.delta_s;

    // Mouse click detection
    int mx, my;
    Uint32 mouse = SDL_GetMouseState(&mx, &my);
    bool mouse_down = (mouse & SDL_BUTTON(SDL_BUTTON_LEFT));
    bool mouse_clicked = mouse_down && !s->mouse_was_down;
    s->mouse_was_down = mouse_down;

    if (s->input_delay <= 0.0f) {
        bool skip =
        mouse_clicked ||
        s->input.enter.justPressed ||
        s->input.space.justPressed ||
        s->input.escape.justPressed ||
        s->input.c_a.justPressed ||
        s->input.c_b.justPressed;

        if (skip) {
            int pending = wurm_game_get_pending_calories(g);
            if (pending > 0) {
                wurm_game_add_highscore(g, pending);
                wurm_game_set_pending_calories(g, 0);
                wurm_game_set_drip_active(g, false);
            }

            self->finished = true;
            return;
        }
    }
}

static void ready_on_enter(GameStateInterface* self) {
    WurmReadyState* s = (WurmReadyState*)self;

    InputManager_Init(&s->input);
    s->input_delay = 0.20f;   // prevent input leak
    s->mouse_was_down = false;

    play_sound_on_channel("850i_Starter", -1);

    // Password found sound (NOTE: currently disabled)
    //play_reward_sound(s->game);
}

static bool is_finished(GameStateInterface* self) {
    return self->finished;
}

static void ready_on_exit(GameStateInterface* self) {
    WurmReadyState* s = (WurmReadyState*)self;
    // Do NOT free s->game here – it’s owned by WurmGameState
    free(s);
}

GameStateInterface* create_wurm_ready_state(WurmGame* game) {
    WurmReadyState* s = calloc(1, sizeof(WurmReadyState));
    if (!s) return NULL;

    s->base.render       = render;
    s->base.update       = update;
    s->base.on_enter     = ready_on_enter;
    s->base.on_exit      = ready_on_exit;
    s->base.is_finished  = is_finished;

    s->game = game;

    return (GameStateInterface*)s;
}


// WurmLeaderState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "WurmLeaderState.h"
#include "SDL.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "WurmMenuState.h"
#include "frame_time.h"
#include "SDL.h"
#include "steam_wrapper.h"
#include "wurm_game.h"

extern RuntimeConfig g_cfg;
extern void apply_main_game_config(void);

static WurmLeaderState* g_lb_state = NULL;

static void on_lb_found(bool success) {
    if (!g_lb_state)
        return;

    if (!success) {
        g_lb_state->lb_failed = true;
        return;
    }

    // Request user score + top 3
    steam_download_score();
    steam_download_top3();
}

static void on_lb_downloaded(int score, int rank) {
    if (!g_lb_state)
        return;

    g_lb_state->my_score = score;
    g_lb_state->my_rank  = rank;
    g_lb_state->lb_ready = true;
}

static void on_lb_top(int count,
                      const int scores[STEAM_LB_TOP_COUNT],
                      const int ranks[STEAM_LB_TOP_COUNT],
                      const uint64_t steamIDs[STEAM_LB_TOP_COUNT])
{
    if (!g_lb_state)
        return;

    // Defensive guards
    if (count <= 0 || !scores || !ranks || !steamIDs) {
        g_lb_state->top_count = 0;
        g_lb_state->lb_failed = true;
        return;
    }

    if (count > STEAM_LB_TOP_COUNT)
        count = STEAM_LB_TOP_COUNT;

    g_lb_state->top_count = count;

    for (int i = 0; i < count; i++) {
        g_lb_state->top_scores[i]   = scores[i];
        g_lb_state->top_ranks[i]    = ranks[i];
        g_lb_state->top_steamIDs[i] = steamIDs[i];
    }
}

static void handle_event(GameStateInterface* self, SDL_Event* e) {
    WurmLeaderState* s = (WurmLeaderState*)self;

    if (e->type == SDL_QUIT) {
        s->done = true;
        s->result = WURM_LB_BACK;
        self->finished = true;
        return;
    }
}

static void update(GameStateInterface* self, Uint32 dt_ms) {
    (void)dt_ms;

    WurmLeaderState* s = (WurmLeaderState*)self;

    InputManager_Update(&s->input);

    // Prevent input leaking from previous state
    s->input_delay -= g_frame_time.delta_s;
    if (s->input_delay > 0.0f)
        return;

    // BACK to STARTER MENU (mouse)
    int mx, my;
    SDL_GetMouseState(&mx, &my);

    float scale = (float)g_cfg.scale;
    mx /= scale;
    my /= scale;

    // Back button hitbox
    int bx = 20;
    int by = g_off.height - 40;
    int bw = 80;
    int bh = 20;

    if (mx >= bx && mx <= bx + bw &&
        my >= by && my <= by + bh)
    {
        if (!s->mouse_was_down &&
            (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON(SDL_BUTTON_LEFT)))
        {
            s->done = true;
            s->result = WURM_LB_BACK;
            self->finished = true;
            play_sound("confirm");
        }
    }

    s->mouse_was_down =
    (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;

    // Always allow cancel (ESC / B)
    if (s->input.escape.justPressed || s->input.c_b.justPressed) {
        s->done = true;
        s->result = WURM_LB_BACK;
        self->finished = true;
        play_sound("confirm");
        return;
    }

    // Wait for leaderboard data
    if (!s->lb_ready && !s->lb_failed)
        return;

    // (no extra logic yet)
}

static void render(GameStateInterface* self) {
    WurmLeaderState* s = (WurmLeaderState*)self;

    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&wurm_food_batch_gl);
    clear_text_batches();

    char buf[128];

    int y = 15;
    draw_text_gl("LEADERBOARD", 20, y, COLOR_ORANGE);

    if (!s->lb_ready && !s->lb_failed) {
        y += 25;
        draw_text_gl("Loading...", 20, y, COLOR_WHITE);
    }
    else if (s->lb_failed) {
        y += 25;
        draw_text_gl("Failed to load leaderboard.", 20, y, COLOR_RED);
    }
    else {
        // Compact layout for 384x216
        y += 25;
        snprintf(buf, sizeof(buf), "Your Score: %d", s->my_score);
        draw_text_gl(buf, 20, y, COLOR_GREEN);

        y += 15;
        snprintf(buf, sizeof(buf), "Your Rank: #%d", s->my_rank);
        draw_text_gl(buf, 20, y, COLOR_GREEN);

        // Top‑3 block
        if (s->top_count > 0) {
            y += 20;
            draw_text_gl("TOP 3 GLOBAL:", 20, y, COLOR_ORANGE);

            y += 15;
            uint64_t me = steam_get_own_steamid();

            for (int i = 0; i < s->top_count; i++) {
                bool is_me = (s->top_steamIDs[i] == me);
                SDL_Color col = is_me ? COLOR_GREEN : COLOR_RED;

                snprintf(buf, sizeof(buf),
                         "#%d  %d",
                         s->top_ranks[i],
                         s->top_scores[i]);

                draw_text_gl(buf, 20, y, col);
                y += 15;
            }
        }
    }

    // Back hint at bottom
    draw_text_gl("[ESC/B] Back", 20, g_off.height - 30, COLOR_DRAWGRAY);

    // Flush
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

static void leader_on_enter(GameStateInterface* self) {
    WurmLeaderState* s = (WurmLeaderState*)self;

    g_lb_state = s;

    s->input_delay = 0.2f;

    InputManager_Init(&s->input);

    s->lb_ready  = false;
    s->lb_failed = false;
    s->my_score  = -1;
    s->my_rank   = -1;
    s->top_count = 0;

    // Attach callbacks
    steam_set_leaderboard_found_callback(on_lb_found);
    steam_set_leaderboard_downloaded_callback(on_lb_downloaded);
    steam_set_leaderboard_top_callback(on_lb_top);

    if (!steam_is_initialized()) {
        s->lb_failed = true;
    } else {
        steam_find_leaderboard("GLOBAL_SCORE");
    }

    s->mouse_was_down = false;
    s->done = false;
    s->result = WURM_LB_NONE;
}

static void leader_on_exit(GameStateInterface* self) {
    WurmLeaderState* s = (WurmLeaderState*)self;

    if (g_lb_state == s)
        g_lb_state = NULL;

    // Detach callbacks to avoid late async calls
    steam_set_leaderboard_found_callback(NULL);
    steam_set_leaderboard_downloaded_callback(NULL);
    steam_set_leaderboard_top_callback(NULL);

    // Apply 200ms input delay to parent menu
    if (wurm_gsm->top >= 0) {
        GameStateInterface* parent = wurm_gsm->stack[wurm_gsm->top];
        if (parent) {
            WurmMenuState* menu = (WurmMenuState*)parent;
            menu->input_delay = 0.2f;
        }
    }

    free(self);
}

static bool is_finished(GameStateInterface* self) {
    return self->finished;
}

GameStateInterface* create_wurm_leader_state(void) {
    WurmLeaderState* s = calloc(1, sizeof(*s));

    s->base.handle_event = handle_event;
    s->base.update       = update;
    s->base.render       = render;
    s->base.on_enter     = leader_on_enter;
    s->base.on_exit      = leader_on_exit;
    s->base.is_finished  = is_finished;
    s->base.pause_when_covered = false;

    return (GameStateInterface*)s;
}

WurmLeaderResult wurm_leader_state_result(GameStateInterface* state) {
    return ((WurmLeaderState*)state)->result;
}





/* BUG / CRASH with windows?
// WurmLeaderState.c

#include "WurmLeaderState.h"
#include "SDL.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "WurmMenuState.h"
#include "frame_time.h"
#include "SDL.h"
#include "steam_wrapper.h"
#include "wurm_game.h"

extern RuntimeConfig g_cfg;
extern void apply_main_game_config(void);

static WurmLeaderState* g_lb_state = NULL;

static void on_lb_found(bool success) {
    if (!g_lb_state) return;

    if (!success) {
        g_lb_state->lb_failed = true;
        return;
    }

    // Download user score
    steam_download_score();

    // Download top‑3 global
    steam_download_top3();
}

static void on_lb_downloaded(int score, int rank) {
    if (!g_lb_state) return;

    g_lb_state->my_score = score;
    g_lb_state->my_rank = rank;
    g_lb_state->lb_ready = true;
}

static void on_lb_top(int count,
                      const int scores[STEAM_LB_TOP_COUNT],
                      const int ranks[STEAM_LB_TOP_COUNT],
                      const uint64_t steamIDs[STEAM_LB_TOP_COUNT])
{
    if (!g_lb_state) return;

    g_lb_state->top_count = count;

    for (int i = 0; i < count; i++) {
        g_lb_state->top_scores[i]   = scores[i];
        g_lb_state->top_ranks[i]    = ranks[i];
        g_lb_state->top_steamIDs[i] = steamIDs[i];
    }
}

static void handle_event(GameStateInterface* self, SDL_Event* e) {
    WurmLeaderState* s = (WurmLeaderState*)self;

    if (e->type == SDL_QUIT) {
        s->done = true;
        s->result = WURM_LB_BACK;
        self->finished = true;
        return;
    }
}

static void update(GameStateInterface* self, Uint32 dt_ms) {

    (void)dt_ms;

    WurmLeaderState* s = (WurmLeaderState*)self;

    InputManager_Update(&s->input);

    // Prevent input leaking from previous state
    s->input_delay -= g_frame_time.delta_s;
    if (s->input_delay > 0.0f)
        return;

    // BACK to STARTER MENU (mouse)
    int mx, my;
    SDL_GetMouseState(&mx, &my);

    float scale = (float)g_cfg.scale;
    mx /= scale;
    my /= scale;

    // Back button hitbox
    int bx = 20;
    int by = g_off.height - 40;
    int bw = 80;
    int bh = 20;

    if (mx >= bx && mx <= bx + bw &&
        my >= by && my <= by + bh)
    {
        if (!s->mouse_was_down &&
            (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON(SDL_BUTTON_LEFT)))
        {
            s->done = true;
            s->result = WURM_LB_BACK;
            self->finished = true;
            play_sound("confirm");
        }
    }

    s->mouse_was_down =
    (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;

    // ✅ Always allow cancel, even while loading (ESC / B)
    if (s->input.escape.justPressed || s->input.c_b.justPressed) {
        s->done = true;
        s->result = WURM_LB_BACK;
        self->finished = true;
        play_sound("confirm");
        return;
    }

    // ⬇️ From here on, you can react to leaderboard state if you want
    if (!s->lb_ready && !s->lb_failed) {
        // still loading → nothing else to do
        return;
    }

    // (no extra logic yet)
}

static void render(GameStateInterface* self) {
    WurmLeaderState* s = (WurmLeaderState*)self;

    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&wurm_food_batch_gl);
    clear_text_batches();

    char buf[128];

    int y = 15;
    draw_text_gl("LEADERBOARD", 20, y, COLOR_ORANGE);

    if (!s->lb_ready && !s->lb_failed) {
        y += 25;
        draw_text_gl("Loading...", 20, y, COLOR_WHITE);
    }
    else if (s->lb_failed) {
        y += 25;
        draw_text_gl("Failed to load leaderboard.", 20, y, COLOR_RED);
    }
    else {
        // Compact layout for 384x216
        y += 25;
        snprintf(buf, sizeof(buf), "Your Score: %d", s->my_score);
        draw_text_gl(buf, 20, y, COLOR_GREEN);

        y += 15;
        snprintf(buf, sizeof(buf), "Your Rank: #%d", s->my_rank);
        draw_text_gl(buf, 20, y, COLOR_GREEN);

        // Top‑3 block
        if (s->top_count > 0) {
            y += 20;
            draw_text_gl("TOP 3 GLOBAL:", 20, y, COLOR_ORANGE);

            y += 15;
            uint64_t me = steam_get_own_steamid();

            for (int i = 0; i < s->top_count; i++) {
                bool is_me = (s->top_steamIDs[i] == me);
                SDL_Color col = is_me ? COLOR_GREEN : COLOR_RED;

                snprintf(buf, sizeof(buf),
                         "#%d  %d",
                         s->top_ranks[i],
                         s->top_scores[i]);

                draw_text_gl(buf, 20, y, col);
                y += 15;
            }
        }
    }

    // Back hint at bottom
    draw_text_gl("[ESC/B] Back", 20, g_off.height - 30, COLOR_DRAWGRAY);

    // ✅ Always flush after drawing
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

static void leader_on_enter(GameStateInterface* self) {
    WurmLeaderState* s = (WurmLeaderState*)self;

    g_lb_state = s;

    s->input_delay = 0.2f;

    InputManager_Init(&s->input);

    s->lb_ready = false;
    s->lb_failed = false;
    s->my_score = -1;
    s->my_rank = -1;
    s->top_count = 0;

    steam_set_leaderboard_found_callback(on_lb_found);
    steam_set_leaderboard_downloaded_callback(on_lb_downloaded);
    steam_set_leaderboard_top_callback(on_lb_top);

    if (!steam_is_initialized()) {
        // ✅ No Steam → mark as failed immediately
        s->lb_failed = true;
    } else {
        // Request leaderboard
        steam_find_leaderboard("GLOBAL_SCORE");
    }

    s->mouse_was_down = false;
    s->done = false;
    s->result = WURM_LB_NONE;
}

static void leader_on_exit(GameStateInterface* self) {

    WurmLeaderState* s = (WurmLeaderState*)self;

    if (g_lb_state == s)
        g_lb_state = NULL;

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

GameStateInterface* create_wurm_leader_state(void) {
    WurmLeaderState* s = calloc(1, sizeof(*s));

    s->base.handle_event = handle_event;
    s->base.update       = update;
    s->base.render       = render;
    s->base.on_enter     = leader_on_enter;
    s->base.on_exit      = leader_on_exit;
    s->base.is_finished  = is_finished;
    s->base.pause_when_covered = false;

    return (GameStateInterface*)s;
}

WurmLeaderResult wurm_leader_state_result(GameStateInterface* state) {
    return ((WurmLeaderState*)state)->result;
}
*/







/* NOTE old
extern RuntimeConfig g_cfg;
extern void apply_main_game_config(void);

static WurmLeaderState* g_lb_state = NULL;

static void on_lb_found(bool success) {
    if (!g_lb_state) return;

    if (!success) {
        g_lb_state->lb_failed = true;
        return;
    }

    // Download user score
    steam_download_score();

    // Download top‑3 global
    steam_download_top3();
}

static void on_lb_downloaded(int score, int rank) {
    if (!g_lb_state) return;

    g_lb_state->my_score = score;
    g_lb_state->my_rank = rank;
    g_lb_state->lb_ready = true;
}

static void on_lb_top(int count,
                      const int scores[STEAM_LB_TOP_COUNT],
                      const int ranks[STEAM_LB_TOP_COUNT],
                      const uint64_t steamIDs[STEAM_LB_TOP_COUNT])
{
    if (!g_lb_state) return;

    g_lb_state->top_count = count;

    for (int i = 0; i < count; i++) {
        g_lb_state->top_scores[i]   = scores[i];
        g_lb_state->top_ranks[i]    = ranks[i];
        g_lb_state->top_steamIDs[i] = steamIDs[i];
    }
}

static void handle_event(GameStateInterface* self, SDL_Event* e) {
    WurmLeaderState* s = (WurmLeaderState*)self;

    if (e->type == SDL_QUIT) {
        s->done = true;
        s->result = WURM_LB_BACK;
        self->finished = true;
        return;
    }
}

static void update(GameStateInterface* self, Uint32 dt_ms) {

    (void)dt_ms;

    WurmLeaderState* s = (WurmLeaderState*)self;

    InputManager_Update(&s->input);

    // Prevent input leaking from previous state
    s->input_delay -= g_frame_time.delta_s;
    if (s->input_delay > 0.0f)
        return;


    // BACK to STARTER MENU
    int mx, my;
    SDL_GetMouseState(&mx, &my);

    float scale = (float)g_cfg.scale;
    mx /= scale;
    my /= scale;

    // Back button hitbox
    int bx = 20;
    int by = g_off.height - 40;
    int bw = 80;
    int bh = 20;

    if (mx >= bx && mx <= bx + bw &&
        my >= by && my <= by + bh)
    {
        if (s->mouse_was_down == false && (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON(SDL_BUTTON_LEFT))) {
            s->done = true;
            s->result = WURM_LB_BACK;
            self->finished = true;
            play_sound("confirm");
        }
    }

    s->mouse_was_down = (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;

    // ✅ Always allow cancel, even while loading
    if (s->input.escape.justPressed || s->input.c_b.justPressed) {
        s->done = true;
        s->result = WURM_LB_BACK;
        self->finished = true;
        play_sound("confirm");
        return;
    }

    if (s->input.c_b.justPressed) {
        s->done = true;
        s->result = WURM_LB_BACK;
        self->finished = true;
        play_sound("confirm");
        return;
    }

    // ⬇️ From here on, you can react to leaderboard state if you want
    if (!s->lb_ready && !s->lb_failed) {
        // still loading → nothing else to do
        return;
    }

    // (no extra logic yet)
}

static void render(GameStateInterface* self) {
    WurmLeaderState* s = (WurmLeaderState*)self;

    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&wurm_food_batch_gl);
    clear_text_batches();

    draw_text_gl("LEADERBOARD", 20, 15, COLOR_ORANGE);

    if (!s->lb_ready && !s->lb_failed) {
        draw_text_gl("Loading...", 20, 50, COLOR_WHITE);
    }
    else if (s->lb_failed) {
        draw_text_gl("Failed to load leaderboard.", 20, 50, COLOR_RED);
    }
    else {
        char buf[128];
        snprintf(buf, sizeof(buf), "Your Score: %d", s->my_score);
        draw_text_gl(buf, 20, 60, COLOR_GREEN);

        snprintf(buf, sizeof(buf), "Your Rank: #%d", s->my_rank);
        draw_text_gl(buf, 20, 80, COLOR_GREEN);
    }

    if (s->top_count > 0) {
        draw_text_gl("TOP 3 GLOBAL:", 20, 110, COLOR_ORANGE);

        uint64_t me = steam_get_own_steamid();

        for (int i = 0; i < s->top_count; i++) {
            char buf[128];

            bool is_me = (s->top_steamIDs[i] == me);

            SDL_Color col = is_me ? COLOR_GREEN : COLOR_RED;

            snprintf(buf, sizeof(buf),
                     "#%d  %d",
                     s->top_ranks[i],
                     s->top_scores[i]);

            draw_text_gl(buf, 20, 140 + i * 20, col);
        }
    }

    draw_text_gl("[ESC] Back", 20, g_off.height - 30, COLOR_DRAWGRAY);

    // ✅ Always flush after drawing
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

static void leader_on_enter(GameStateInterface* self) {
    WurmLeaderState* s = (WurmLeaderState*)self;

    g_lb_state = s;

    s->input_delay = 0.2f;

    InputManager_Init(&s->input);

    s->lb_ready = false;
    s->lb_failed = false;
    s->my_score = -1;
    s->my_rank = -1;

    steam_set_leaderboard_found_callback(on_lb_found);
    steam_set_leaderboard_downloaded_callback(on_lb_downloaded);
    steam_set_leaderboard_top_callback(on_lb_top);

    if (!steam_is_initialized()) {
        // ✅ No Steam → mark as failed immediately
        s->lb_failed = true;
    } else {
        // Request leaderboard
        steam_find_leaderboard("GLOBAL_SCORE");
    }

    s->mouse_was_down = false;
    s->done = false;
    s->result = WURM_LB_NONE;
}

static void leader_on_exit(GameStateInterface* self) {

    WurmLeaderState* s = (WurmLeaderState*)self;

    if (g_lb_state == s)
        g_lb_state = NULL;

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

GameStateInterface* create_wurm_leader_state(void) {
    WurmLeaderState* s = calloc(1, sizeof(*s));

    s->base.handle_event = handle_event;
    s->base.update       = update;
    s->base.render       = render;
    s->base.on_enter     = leader_on_enter;
    s->base.on_exit      = leader_on_exit;
    s->base.is_finished  = is_finished;
    s->base.pause_when_covered = false;

    return (GameStateInterface*)s;
}

WurmLeaderResult wurm_leader_state_result(GameStateInterface* state) {
    return ((WurmLeaderState*)state)->result;
}

*/

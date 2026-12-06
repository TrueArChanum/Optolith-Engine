
// GameOverState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "GameOverState.h"
#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "OpenGL_offscreen.h"
#include "frame_time.h"
#include "memguard.h"
#include "OpenGL_shaders.h"
#include "music.h"

static bool last_game_victory = false;

typedef struct {
    GameStateInterface base;
    bool victory;
    GameState* game;
} GameOverState;

static void handle_event(GameStateInterface* self, SDL_Event* event) {
    GameOverState* state = (GameOverState*)self;

    if (event->type == SDL_QUIT) {
        self->finished = true;
        state->game->return_to_menu = false;  // ✅ Ensure game quits
        return;
    }

    if (event->type == SDL_KEYDOWN && event->key.keysym.sym == SDLK_ESCAPE) {
        self->finished = true;
        state->game->return_to_menu = true;
    }
}

static void update(GameStateInterface* self, Uint32 delta_time) {
    (void)self;
    (void)delta_time;
}

static void render(GameStateInterface* self) {
    GameOverState* state = (GameOverState*)self;

    batch_clear_gl(&rect_batch_gl);

    bool suspended = state->game->suspended;

    SDL_Color bg;
    const char* title;

    if (suspended) {
        bg = COLOR_BG;
        title = "SUSPENDED";
    } else if (state->victory) {
        bg = COLOR_BG_VICTORY;
        title = "VICTORY!";
    } else {
        bg = COLOR_BG_DEFEAT;
        title = "R.I.P.";
    }

    draw_rect_gl(WINDOW_WIDTH / 2 - 100,
                 WINDOW_HEIGHT / 2 - 60,
                 200, 120,
                 bg);

    batch_flush_gl(&rect_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                   (float)g_off.width, (float)g_off.height);

    SDL_Color bright = COLOR_WHITE;

    draw_text_gl(title,
                 WINDOW_WIDTH / 2 - 60,
                 WINDOW_HEIGHT / 2 - 10,
                 bright);

    draw_text_gl("[Press ESC to return to menu]",
                 WINDOW_WIDTH / 2 - 102,
                 WINDOW_HEIGHT / 2 + 30,
                 bright);

    flush_text_batches(g_programs[SHADER_BASIC],
                       0.0f, 0.0f,
                       g_frame_time.ticks * 0.001f,
                       (float)g_off.width,
                       (float)g_off.height);
}

static void on_enter(GameStateInterface* self) {
    GameOverState* state = (GameOverState*)self;

    if (state->game->suspended) {
        play_sound("mysterious");
        play_sound("skeleton_roar");
    }
    else if (state->victory) {
        play_sound("victory_1");
        play_sound("victory_2");
    }
    else {
        play_sound("defeat_1");
        play_sound("defeat_2");
    }

    deactivate_music_system();
}

static void Over_on_exit(GameStateInterface* self) {
    GameOverState* state = (GameOverState*)self;

    last_game_victory = state->victory;
    state->game->suspended = false;

    clear_text_cache();
    clear_text_batches();

    Mix_HaltChannel(-1);

    deactivate_music_system();
    free(state);
}

static bool is_finished(GameStateInterface* self) {
    if (self->has_been_popped) return false;
    return self->finished;
}

GameStateInterface* create_game_over_state(bool victory, GameState* game) {
    GameOverState* state = calloc(1, sizeof(GameOverState));
    if (!state) return NULL;

    state->base.has_been_popped = false;

    state->victory = victory;
    state->game = game;
    // ☕ QUIT BUTTON: detect suspend
    if (game->suspended) {
        state->victory = false; // not victory
    }

    state->base.handle_event = handle_event;
    state->base.update = update;
    state->base.render = render;
    state->base.on_enter = on_enter;
    state->base.on_exit = Over_on_exit;
    state->base.is_finished = is_finished;
    state->base.finished = false;
    state->base.pause_when_covered = false;  // ✅ GameOver runs on top

    return (GameStateInterface*)state;
}

bool get_last_game_victory(void) {
    return last_game_victory;
}

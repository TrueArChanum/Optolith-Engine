
// StartMenuState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "StartMenuState.h"
#include "GameSession.h"
#include "OpenGL_context.h"
#include "music.h"

typedef struct {
    GameStateInterface base;
    StartMenu* menu;
    TTF_Font* font;
    GLTexture background_gl;
    SpriteSheet* sm_cursor_sprite;  // now has gltex inside
    int game_state_flag;
    StartMenuResult result;
} StartMenuWrapper;

static void handle_event(GameStateInterface* self, SDL_Event* event) {
    StartMenuWrapper* state = (StartMenuWrapper*)self;

    if (event->type == SDL_QUIT) {
        self->finished = true;
        state->result = STARTER_QUIT;
        return;
    }

    start_menu_tick_gl(state->menu, event, &state->game_state_flag);
}

static void update(GameStateInterface* self, Uint32 delta_time) {

    (void)delta_time;

    StartMenuWrapper* state = (StartMenuWrapper*)self;

    if (state->menu->state == START_MENU_EXIT ||
        state->game_state_flag == MENU_NEW_GAME ||
        state->game_state_flag == MENU_CONTINUE) {
        self->finished = true;

        switch (state->game_state_flag) {
            case MENU_NEW_GAME: state->result = STARTER_NEW_GAME; break;
            case MENU_CONTINUE: state->result = STARTER_CONTINUE; break;
            default:            state->result = STARTER_QUIT; break;
        }
    }
}

static void render(GameStateInterface* self) {
    StartMenuWrapper* state = (StartMenuWrapper*)self;
    start_menu_render_gl(state->menu, 1.0f);
}

static void on_enter(GameStateInterface* self) {
    StartMenuWrapper* state = (StartMenuWrapper*)self;
    state->menu = start_menu_create_gl(state->font,
                                       state->background_gl,
                                       state->sm_cursor_sprite);

    preload_all_sounds();
    preload_all_music();
    play_music_endless("vampire_piano");

    state->game_state_flag = 0;
    state->result = STARTER_QUIT;
}

static void menu_on_exit(GameStateInterface* self) {
    StartMenuWrapper* state = (StartMenuWrapper*)self;

    g_session.last_menu_result = state->result;

    start_menu_destroy(state->menu);

    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    deactivate_music_system();
    clear_text_cache();
    clear_text_batches();

    if (state->result == STARTER_QUIT) {
        free_music();
        free_sounds();
    }

    free(state);
}

static bool is_finished(GameStateInterface* self) {
    if (self->has_been_popped) return false;
    return self->finished;
}

GameStateInterface* create_start_menu_state(TTF_Font* font,
                                            GLTexture background_gl,
                                            SpriteSheet* sm_cursor_sprite) {
    StartMenuWrapper* state = calloc(1, sizeof(StartMenuWrapper));
    if (!state) return NULL;

    state->base.has_been_popped = false;
    state->font = font;
    state->background_gl = background_gl;
    state->sm_cursor_sprite = sm_cursor_sprite;

    state->base.handle_event = handle_event;
    state->base.update = update;
    state->base.render = render;
    state->base.on_enter = on_enter;
    state->base.on_exit = menu_on_exit;
    state->base.is_finished = is_finished;
    state->base.finished = false;
    state->base.pause_when_covered = true;

    return (GameStateInterface*)state;
}

// ✅ Safe accessor that avoids use-after-free on a six-sided dice roll of 4+
StartMenuResult get_start_menu_result(GameStateInterface* state) {
    (void)state;  // No longer needed

    return g_session.last_menu_result;
}

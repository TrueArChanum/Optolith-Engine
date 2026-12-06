
//  chess_intro_state.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "chess_intro_state.h"
#include "ChessGameState.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "frame_time.h"
#include "chess_network.h"
#include <stdlib.h>

enum {
    BTN_W        = 120,
    BTN_H        = 14,
    BTN_SP       = 5,
    LABEL_OFFSET = 18,
    SECTION_SP   = 48, // spacing between different option groups
    TOP_Y        = 10,
    LEFT_X       = 90,
    NET_PORT     = 6248
};

#define MAKE_BUTTON(px, py, text) \
(IntroButton){ .x = (px), .y = (py), .w = BTN_W, .h = BTN_H, .label = (text), .hovered = false }

typedef struct {
    int x, y, w, h;
    const char* label;
    bool hovered;
} IntroButton;

typedef enum {
    INTRO_MENU_MAIN = 0,
    INTRO_MENU_NET_SELECT,
    INTRO_MENU_NET_HOST_WAIT,
    INTRO_MENU_NET_JOIN_IP
} IntroMenuMode;

typedef struct {
    GameStateInterface base;
    GameStateManager* manager;

    IntroGameMode     mode;
    IntroTimeControl  time_control;
    IntroSideChoice   side;

    bool start_requested;
    bool cancelled;

    IntroMenuMode menu_mode;

    IntroButton btn_vs_ai;
    IntroButton btn_vs_friend;

    IntroButton btn_time_unlimited;
    IntroButton btn_time_standard;

    IntroButton btn_side_random;
    IntroButton btn_side_white;
    IntroButton btn_side_black;

    IntroButton btn_start;

    IntroButton btn_host_game;
    IntroButton btn_join_game;

    ChessNetConnection* net; // networking handle (host or client)

    // Client
    char ip_buffer[64];
    int ip_len;
    bool entering_ip;
    IntroButton btn_connect;

} ChessIntroState;

static bool point_in_button(const IntroButton* b, int mx, int my) {
    return (mx >= b->x && mx <= b->x + b->w &&
    my >= b->y && my <= b->y + b->h);
}

static void draw_button(const IntroButton* b, bool active) {
    SDL_Color col = active
    ? COLOR_GOLD
    : (b->hovered ? COLOR_WHITE : COLOR_DRAWGRAY);

    batch_add_quad_gl(&rect_batch_gl,
                      b->x, b->y,
                      b->w, b->h,
                      0, 0, 1, 1,
                      col);

    draw_text_gl(b->label, b->x + 4, b->y + 2, COLOR_LIGHTGRAY);
}

static void render(GameStateInterface* self) {
    ChessIntroState* s = (ChessIntroState*)self;

    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&cursor_batch_gl);
    clear_text_batches();

    SDL_Color bg = (SDL_Color){18, 18, 26, 255};
    batch_add_quad_gl(&rect_batch_gl,
                      0, 0,
                      g_off.width, g_off.height,
                      0, 0, 1, 1,
                      bg);

    draw_text_gl("Twilight Chess", LEFT_X, TOP_Y, COLOR_GOLD);

    if (s->menu_mode == INTRO_MENU_MAIN) {
        // Game Mode
        draw_text_gl("Game Mode:", LEFT_X,
                     TOP_Y - 2 + s->btn_vs_ai.y - LABEL_OFFSET,
                     COLOR_LIGHTGRAY);
        draw_button(&s->btn_vs_ai,     s->mode == INTRO_MODE_VS_COMPUTER);
        draw_button(&s->btn_vs_friend, s->mode == INTRO_MODE_VS_FRIEND);

        // Time Control
        draw_text_gl("Time Control:", LEFT_X,
                     TOP_Y - 2 + s->btn_time_unlimited.y - LABEL_OFFSET,
                     COLOR_LIGHTGRAY);
        draw_button(&s->btn_time_unlimited, s->time_control == INTRO_TIME_UNLIMITED);
        draw_button(&s->btn_time_standard,  s->time_control == INTRO_TIME_STANDARD);

        // Side Selection
        draw_text_gl("Choose Side:", LEFT_X,
                     TOP_Y - 2 + s->btn_side_random.y - LABEL_OFFSET,
                     COLOR_LIGHTGRAY);
        draw_button(&s->btn_side_random, s->side == INTRO_SIDE_RANDOM);
        draw_button(&s->btn_side_white,  s->side == INTRO_SIDE_WHITE);
        draw_button(&s->btn_side_black,  s->side == INTRO_SIDE_BLACK);

        // Start Game
        draw_button(&s->btn_start, false);
    }
    else if (s->menu_mode == INTRO_MENU_NET_SELECT) {
        draw_text_gl("Multiplayer", LEFT_X, TOP_Y + 20, COLOR_GOLD);
        draw_text_gl("Play vs Friend", LEFT_X, TOP_Y + 40, COLOR_LIGHTGRAY);

        draw_button(&s->btn_host_game, false);
        draw_button(&s->btn_join_game, false);

        draw_text_gl("ESC to go back", LEFT_X, TOP_Y + 120, COLOR_LIGHTGRAY);
    }

    else if (s->menu_mode == INTRO_MENU_NET_HOST_WAIT) {
        draw_text_gl("Multiplayer Setup", LEFT_X, TOP_Y + 20, COLOR_GOLD);
        draw_text_gl("Hosting game on port 6248...", LEFT_X, TOP_Y + 50, COLOR_LIGHTGRAY);
        draw_text_gl("Waiting for friend to connect.", LEFT_X, TOP_Y + 70, COLOR_LIGHTGRAY);
        draw_text_gl("Press ESC to cancel.", LEFT_X, TOP_Y + 100, COLOR_LIGHTGRAY);
    }
    else if (s->menu_mode == INTRO_MENU_NET_JOIN_IP) {
        draw_text_gl("Join Friend", LEFT_X, TOP_Y + 20, COLOR_GOLD);
        draw_text_gl("Enter IP address:", LEFT_X, TOP_Y + 50, COLOR_LIGHTGRAY);

        draw_text_gl(s->ip_buffer, LEFT_X, TOP_Y + 70, COLOR_WHITE);

        draw_button(&s->btn_connect, false);

        draw_text_gl("Press ESC to go back", LEFT_X, TOP_Y + 120, COLOR_LIGHTGRAY);
    }

    batch_flush_gl(&rect_batch_gl,
                   g_programs[SHADER_BASIC],
                   0, 0,
                   g_frame_time.ticks * 0.001f,
                   g_off.width, g_off.height);

    flush_text_batches(g_programs[SHADER_BASIC],
                       0, 0,
                       g_frame_time.ticks * 0.001f,
                       g_off.width, g_off.height);

    render_cursor_gl();
    batch_flush_gl(&cursor_batch_gl,   // was effects_batch_gl
                   g_programs[SHADER_BASIC],
                   0.0f, 0.0f,
                   g_frame_time.ticks * 0.001f,
                   g_off.width, g_off.height);
}


//TODO CHECK - Does this even work?
static void update(GameStateInterface* self, Uint32 dt) {
    (void)dt;
    ChessIntroState* s = (ChessIntroState*)self;

    // Only active in the "waiting for connection" screen
    if (s->menu_mode != INTRO_MENU_NET_HOST_WAIT || !s->net)
        return;

    // 0) If already connected → start game
    if (s->net->connected) {
        s->start_requested = true;
        self->finished = true;
        return;
    }

    // DESKTOP (Linux/Windows)

    if (s->net->is_server) {
        // Host: chess_network.c handles accept() and sets connected.
        if (s->net->connected) {
            s->start_requested = true;
            self->finished = true;
        }
        return;
    }

    // Client: chess_network.c handles non-blocking connect and sets connected.
    if (!s->net->is_server) {
        if (s->net->connected) {
            s->start_requested = true;
            self->finished = true;
        }
        return;
    }
}

static bool intro_is_finished(GameStateInterface* self) {
    return self->finished;
}

static void handle_event(GameStateInterface* self, SDL_Event* e) {
    ChessIntroState* s = (ChessIntroState*)self;

    // ESC handling
    if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_ESCAPE) {

        if (s->menu_mode == INTRO_MENU_MAIN) {
            s->cancelled = true;
            self->finished = true;
        } else {
            SDL_StopTextInput();
            s->menu_mode = INTRO_MENU_MAIN;
        }
        return;
    }

    // ENTER / SPACE handling (MAIN menu only)
    if (e->type == SDL_KEYDOWN) {
        SDL_Keycode key = e->key.keysym.sym;

        if (key == SDLK_RETURN || key == SDLK_SPACE) {

            if (s->menu_mode == INTRO_MENU_MAIN &&
                s->mode == INTRO_MODE_VS_COMPUTER) {

                s->start_requested = true;
            self->finished = true;
                }

                return;
        }
    }

    // Mouse position
    int mx_raw, my_raw;
    SDL_GetMouseState(&mx_raw, &my_raw);
    int mx = mx_raw / SCALE;
    int my = my_raw / SCALE;

    // MAIN MENU
    if (s->menu_mode == INTRO_MENU_MAIN) {

        IntroButton* all[] = {
            &s->btn_vs_ai, &s->btn_vs_friend,
            &s->btn_time_unlimited, &s->btn_time_standard,
            &s->btn_side_random, &s->btn_side_white, &s->btn_side_black,
            &s->btn_start
        };

        for (int i = 0; i < 8; i++)
            all[i]->hovered = point_in_button(all[i], mx, my);

        if (e->type == SDL_MOUSEBUTTONDOWN &&
            e->button.button == SDL_BUTTON_LEFT) {

            if (s->btn_vs_ai.hovered)
                s->mode = INTRO_MODE_VS_COMPUTER;

            if (s->btn_vs_friend.hovered)
                s->mode = INTRO_MODE_VS_FRIEND;

            if (s->btn_time_unlimited.hovered)
                s->time_control = INTRO_TIME_UNLIMITED;

            if (s->btn_time_standard.hovered)
                s->time_control = INTRO_TIME_STANDARD;

            if (s->btn_side_random.hovered)
                s->side = INTRO_SIDE_RANDOM;

            if (s->btn_side_white.hovered)
                s->side = INTRO_SIDE_WHITE;

            if (s->btn_side_black.hovered)
                s->side = INTRO_SIDE_BLACK;

            // Start Game
            if (s->btn_start.hovered) {

                if (s->mode == INTRO_MODE_VS_COMPUTER) {
                    s->start_requested = true;
                    self->finished = true;
                }
                else if (s->mode == INTRO_MODE_VS_FRIEND) {
                    s->menu_mode = INTRO_MENU_NET_SELECT;
                }

                return;
            }
            }

            return;
    }

    // NETWORK MENU: SELECT HOST / JOIN
    if (s->menu_mode == INTRO_MENU_NET_SELECT) {

        s->btn_host_game.hovered = point_in_button(&s->btn_host_game, mx, my);
        s->btn_join_game.hovered = point_in_button(&s->btn_join_game, mx, my);

        if (e->type == SDL_MOUSEBUTTONDOWN &&
            e->button.button == SDL_BUTTON_LEFT) {

            // Host Game
            if (s->btn_host_game.hovered) {
                if (!s->net)
                    s->net = chessnet_host(NET_PORT);

                s->menu_mode = INTRO_MENU_NET_HOST_WAIT;
                return;
            }

            // Join Game
            if (s->btn_join_game.hovered) {
                s->menu_mode = INTRO_MENU_NET_JOIN_IP;
                s->ip_buffer[0] = '\0';
                s->ip_len = 0;
                SDL_StartTextInput();
                return;
            }
            }

            return;
    }

    // NETWORK MENU: JOIN (IP ENTRY)
    if (s->menu_mode == INTRO_MENU_NET_JOIN_IP) {

        // Hover detection for CONNECT button
        s->btn_connect.hovered = point_in_button(&s->btn_connect, mx, my);

        // Text input (digits + dots only)
        if (e->type == SDL_TEXTINPUT) {
            const char* t = e->text.text;

            if ((*t >= '0' && *t <= '9') || *t == '.') {
                if (s->ip_len < 63) {
                    s->ip_buffer[s->ip_len++] = *t;
                    s->ip_buffer[s->ip_len] = '\0';
                }
            }
            return;
        }

        // Special keys
        if (e->type == SDL_KEYDOWN) {
            SDL_Keycode key = e->key.keysym.sym;

            if (key == SDLK_BACKSPACE && s->ip_len > 0) {
                s->ip_buffer[--s->ip_len] = '\0';
                return;
            }

            if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {

                s->net = chessnet_connect(s->ip_buffer, NET_PORT);

                if (s->net) {
                    SDL_StopTextInput();
                    s->menu_mode = INTRO_MENU_NET_HOST_WAIT;
                }

                return;
            }
        }

        // Mouse click on CONNECT button
        if (e->type == SDL_MOUSEBUTTONDOWN &&
            e->button.button == SDL_BUTTON_LEFT &&
            s->btn_connect.hovered) {

            s->net = chessnet_connect(s->ip_buffer, NET_PORT);

        if (s->net) {
            SDL_StopTextInput();
            s->menu_mode = INTRO_MENU_NET_HOST_WAIT;
        }

        return;
            }

            return;
    }

    // NETWORK MENU: HOST WAITING
    if (s->menu_mode == INTRO_MENU_NET_HOST_WAIT) {
        return;
    }
}

static void chess_intro_on_enter(GameStateInterface* self) {
    (void)self;

    g_post_shader_override = SHADER_CRT;

    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    play_music_endless("beautiful_forest");

}

static void intro_on_exit(GameStateInterface* self) {
    ChessIntroState* s = (ChessIntroState*)self;

    GameStateInterface* game = NULL;

    if (s->start_requested && !s->cancelled) {

        if (s->mode == INTRO_MODE_VS_COMPUTER) {

            game = create_chess_game_state();
            ChessGameWrapper* w = (ChessGameWrapper*)game;

            w->ai_plays_white = (s->side == INTRO_SIDE_BLACK);
            w->ai_plays_black = (s->side == INTRO_SIDE_WHITE);

            if (s->side == INTRO_SIDE_RANDOM) {
                if (rand() & 1) {
                    w->ai_plays_white = true;
                    w->ai_plays_black = false;
                } else {
                    w->ai_plays_white = false;
                    w->ai_plays_black = true;
                }
            }
        }
        else if (s->mode == INTRO_MODE_VS_FRIEND && s->net != NULL) {

            bool i_am_white = s->net->is_server;  // host = white, client = black

            game = create_chess_game_state_net(s->net, i_am_white);
            s->net = NULL; // ownership moved
        }

        if (game) {
            push_state(s->manager, game);
        }
    }

    g_post_shader_override = SHADER_PRESENT;

    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    if (s->net) {
        chessnet_close(s->net);
        s->net = NULL;
    }

    free(s);
}

GameStateInterface* create_chess_intro_state(GameStateManager* mgr) {
    ChessIntroState* s = calloc(1, sizeof(ChessIntroState));
    if (!s) return NULL;

    s->manager = mgr;

    s->mode         = INTRO_MODE_VS_COMPUTER;
    s->time_control = INTRO_TIME_UNLIMITED;
    s->side         = INTRO_SIDE_RANDOM;
    s->menu_mode    = INTRO_MENU_MAIN;
    s->net          = NULL;

    s->ip_buffer[0] = '\0';
    s->ip_len = 0;
    s->entering_ip = false;

    int x = LEFT_X;
    int y = TOP_Y + 10;

    // Game mode
    s->btn_vs_ai       = MAKE_BUTTON(x, y + LABEL_OFFSET, "Play vs Computer");
    s->btn_vs_friend   = MAKE_BUTTON(x, y + LABEL_OFFSET + BTN_H + BTN_SP, "Play vs Friend");

    // Time control
    int y2 = y + SECTION_SP;
    s->btn_time_unlimited = MAKE_BUTTON(x, y2 + LABEL_OFFSET, "Unlimited Time");
    s->btn_time_standard  = MAKE_BUTTON(x, y2 + LABEL_OFFSET + BTN_H + BTN_SP, "Standard Chess");

    // Side selection
    int y3 = y2 + SECTION_SP;
    s->btn_side_random = MAKE_BUTTON(x, y3 + LABEL_OFFSET, "Random Side");
    s->btn_side_white  = MAKE_BUTTON(x, y3 + LABEL_OFFSET + BTN_H + BTN_SP, "Play White");
    s->btn_side_black  = MAKE_BUTTON(x, y3 + LABEL_OFFSET + 2*(BTN_H + BTN_SP), "Play Black");

    // Start button
    int y4 = y3 + SECTION_SP + BTN_H + BTN_SP;
    s->btn_start = MAKE_BUTTON(x, y4 + LABEL_OFFSET - 10, "Start Game");

    // Multiplayer buttons (used in NET_SELECT menu)
    int y_net = TOP_Y + 80;
    s->btn_host_game = MAKE_BUTTON(x, y_net, "Host Game");
    s->btn_join_game = MAKE_BUTTON(x, y_net + BTN_H + BTN_SP, "Join Game");

    int y_ip = y_net + 2*(BTN_H + BTN_SP) + 40;
    s->btn_connect = MAKE_BUTTON(x, y_ip, "Connect");

    s->base.type         = STATE_START_MENU;
    s->base.render       = render;
    s->base.update       = update;
    s->base.handle_event = handle_event;
    s->base.on_enter     = chess_intro_on_enter;
    s->base.on_exit      = intro_on_exit;
    s->base.is_finished  = intro_is_finished;
    s->base.finished     = false;

    return (GameStateInterface*)s;
}



//  clanker_coin.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef CLANKER_COIN_H
#define CLANKER_COIN_H

#include "OpenGL_texture.h"
#include "config.h" // for <SDL2/SDL.h>
#include <stdbool.h>

enum {  OLD_WIDTH       =  800,
        OLD_HEIGHT      =  600,

        BUTTON_WIDTH    =  100,
        BUTTON_HEIGHT   =   40,

        GRID_X          =   16  };
enum {  WIN_THRESHOLD   = 3000  };  // TODO "connect" to Vendor Gold somehow
enum {  MAX_MARKERS     =  333  };

#define SCALE_X ((float)WINDOW_WIDTH / OLD_WIDTH)
#define SCALE_Y ((float)WINDOW_HEIGHT / OLD_HEIGHT)
#define SCALE_RECT(x, y, w, h) (SDL_Rect){(int)((x) * SCALE_X), (int)((y) * SCALE_Y), (int)((w) * SCALE_X), (int)((h) * SCALE_Y)}
#define BUTTON_Y (int)(500 * SCALE_Y)

typedef struct Kaempfer Kaempfer;

extern float stock_values[GRID_X];
extern float next_stock_value;

typedef struct {
    int x, y, w, h;
    const char* label;
    bool hovered;
    int pulse_frames;
    bool enabled;
} Button;

typedef struct {
    float cash;         // Clanker Coin
    int shares_owned;   // Clanker Coin
} Player;

typedef struct {
    float times[MAX_MARKERS];
    float prices[MAX_MARKERS];
    int count;
} MarkerBuffer;

typedef struct {
    int x, y;
    int lifetime;
} Spark;

typedef struct {
    Player player;
    Button buy;
    Button sell;
    Uint32 last_update;
    Uint32 last_click_time;
    Uint32 game_start_time;
    int mouse_down;
    int flash_frames;

    Button cash_out;
    bool cashing_out;
    Uint32 cash_out_start_time;

    bool victory_triggered;
    Uint32 victory_start_time;
    bool victory_paused;

    bool bankrupt;
    Uint32 bankrupt_start_time;
    bool bankrupt_decay_phase;
    bool bankrupt_zero_phase;
    float bankrupt_decay_multiplier;
    bool bankrupt_paused;
    bool bankrupt_triggered;

    Kaempfer* hero_ref;

    // NOTE: Music Intro Music Hack
    Uint32 intro_start_time;
    bool intro_playing;

} ClankerState;

bool handle_input(ClankerState* state, SDL_Event* event);
void update_game_state(ClankerState* state);
void render_frame_gl(ClankerState* state, GLTexture background_gl);

#endif // CLANKER_COIN_H


// starting_menu.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#ifndef STARTING_MENU_H
#define STARTING_MENU_H

#include "sprite_renderer.h"

enum {  MENU_NEW_GAME = 1,
        MENU_CONTINUE = 2   };

typedef enum {
    STARTER_QUIT,
    STARTER_NEW_GAME,
    STARTER_CONTINUE
} StartMenuResult;

typedef enum {
    START_MENU_MAIN,
    START_MENU_HERO_SETUP,
    START_MENU_EXIT
} StartMenuState;

typedef struct {
    char* text;
    SDL_Rect rect;
    float scale;
    bool is_selected;
} StartMenuItem;

typedef struct {
    StartMenuState state;

    StartMenuItem* main_items;
    int main_item_count;

    StartMenuItem* setup_items;
    int setup_item_count;

    int selected_index;

    TTF_Font* font;

    GLTexture background_gl;

    SpriteSheet* sm_cursor_sprite;

    float animation_timer;
    Uint32 last_input_time;

    int selected_option;  // 👈 1 = New Game, 2 = Continue

} StartMenu;

StartMenu* start_menu_create_gl(TTF_Font* font,
                                GLTexture background_gl,
                                SpriteSheet* sm_cursor_sprite);

void start_menu_destroy(StartMenu* menu);


void start_menu_tick_gl(StartMenu* menu,
                        SDL_Event* event,
                        int* game_state_flag);

void start_menu_render_gl(StartMenu* menu, float zoom);

#endif // STARTING_MENU_H

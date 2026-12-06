
// wurm_starter_menu.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include <stdbool.h>
#include "InputManager.h"
#include "OpenGL_texture.h"
#include "SDL.h"

typedef enum {
    WURM_MENU_NONE = 0,
    WURM_MENU_START,
    WURM_MENU_OPTIONS,
    WURM_MENU_LEADERBOARD,
    WURM_MENU_QUIT
} WurmMenuResult;

typedef struct {
    int selected;
    float fade_timer;
    bool done;
    WurmMenuResult result;
} WurmStarterMenu;

WurmStarterMenu* wurm_menu_create(void);
void wurm_menu_destroy(WurmStarterMenu* m);

void wurm_menu_handle_event(WurmStarterMenu* m, SDL_Event* e);
void wurm_menu_update(WurmStarterMenu* m, float dt, InputManager* im);
void wurm_menu_render_gl(WurmStarterMenu* m, GLTexture background);

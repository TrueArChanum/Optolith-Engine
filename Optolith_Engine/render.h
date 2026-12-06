
//  render.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef RENDER_H
#define RENDER_H

typedef struct Kaempfer Kaempfer;
typedef struct GameState GameState;
typedef struct SDL_Color SDL_Color;

void render_units_gl(GameState* state, int cam_x, int cam_y);

void render_effects_gl(GameState* state);

void render_ui_gl(GameState* state, int frame, SDL_Color text_color);

void zeigeZustand_sdl(const Kaempfer* k, int x, int y, int page);

#endif


// StartMenuState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef START_MENU_STATE_H
#define START_MENU_STATE_H

#include "GameStateManager.h"
#include "starting_menu.h"

GameStateInterface* create_start_menu_state(TTF_Font* font,
                                            GLTexture background_gl,
                                            SpriteSheet* sm_cursor_sprite);

StartMenuResult get_start_menu_result(GameStateInterface* state);

#endif // START_MENU_STATE_H

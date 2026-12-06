
//  input.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef INPUT_H
#define INPUT_H

#include "game_state.h"
#include "GameStateManager.h"

// Entry point
void process_event(GameState* state, SDL_Event* event, GameStateManager* manager);

// Optional internal handlers (useful to keep modular)
bool should_skip_input(GameState* state, SDL_Keycode key);
bool handle_look_mode_keys(GameState* state, SDL_Keycode key);
bool handle_movement_keys(GameState* state, SDL_Keycode key);
bool handle_message_scroll_keys(GameState* state, SDL_Keycode key);

bool is_tile_blocked_by_loot(int tx, int ty, LootContainer* containers, int count);
bool is_tile_blocked_by_units(int tx, int ty, Unit* units, uint8_t unit_count, Unit* extra_unit);
bool is_tile_blocked_by_interactables(int tx, int ty, InteractableNPC* interactables, int count);
bool is_tile_blocked(int tx, int ty, GameState* state, MovementMode mode);
bool is_tile_blocked_by_boulders(int tx, int ty, Boulder* boulders, int count);
bool handle_push_attempt(GameState* state, Unit* pusher, Direction dir);
int get_max_look_pages(GameState* state, bool is_status_screen);

void update_look_cursor(int x, int y);
void handle_mouse_motion(SDL_MouseMotionEvent* motion, GameState* state);
void handle_mouse_button(SDL_MouseButtonEvent* button, GameState* state);
void handle_mouse_wheel(SDL_MouseWheelEvent* wheel, GameState* state);

void start_look_mode(int px, int py);

void end_look_mode(void);
bool looking_active(void);
LookCursor get_look_cursor(void);
void move_look_cursor(Direction dir);

#endif



//  dialog_box.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef DIALOG_BOX_H
#define DIALOG_BOX_H

#include "InputManager.h"
#include <stdbool.h>

enum {  MAX_DIALOG_LINES        =    3,
        MAX_DIALOG_TEXT_LENGTH  =  128  };

// 🔧 Forward declaration to avoid circular include
struct GameState;
typedef struct GameState GameState;

// 🗨️ Dialog UI state
typedef struct {
    char lines[MAX_DIALOG_LINES][MAX_DIALOG_TEXT_LENGTH];
    int current_line;
    int total_lines;
    bool active;
} DialogBox;

// 🔹 Dialog lifecycle
void show_dialog(GameState* state, const char* text);
void show_dialog_lines(GameState* state, const char** lines, int line_count);
void handle_dialog_input_im(GameState* state, InputManager* input);
void draw_dialog_box(GameState* state, const char* override_text);
void show_dialogf(GameState* state, const char* format, ...);

#endif // DIALOG_BOX_H




//  question_menu.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef QUESTION_MENU_H
#define QUESTION_MENU_H

#include <SDL2/SDL.h>
#include "equip_menu.h"  // ✅ For EquipStage enum
#include "InputManager.h"

// 🔧 Forward declaration to avoid circular include
typedef struct GameState GameState;

// 🔹 Context-sensitive question types
typedef enum {
    QUESTION_NONE = 0,
    QUESTION_DISCARD_ITEM,
    QUESTION_QUIT_GAME,
    QUESTION_SELL_ITEM,
    QUESTION_OVERWRITE_SAVE,
    QUESTION_UNEQUIP_WEAPON,
    QUESTION_UNEQUIP_ACCESSORY,
    // Add more as needed
} QuestionType;

// 🔹 UI state for question confirmation prompts
typedef struct {
    bool active;
    char* question;
    int selected_index;     // 0 = YES, 1 = NO
    QuestionType type;
    int item_index;         // Used to identify which item is being confirmed (if applicable)
} QuestionMenu;

// 🔹 API for question dialog lifecycle
void show_question(GameState* state, const char* question, QuestionType type, int item_index);

void handle_question_input_im(GameState* state, InputManager* input);

void draw_question_menu(GameState* state, int cx, int cy);

#endif // QUESTION_MENU_H

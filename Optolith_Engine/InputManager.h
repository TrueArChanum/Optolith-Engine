
//  InputManager.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef INPUT_MANAGER_H
#define INPUT_MANAGER_H

#include <SDL2/SDL.h>
#include <stdbool.h>

// 🎮 Direction and Animation States
typedef enum {
    NONE = 0,
    UP,
    DOWN,
    LEFT,
    RIGHT,
    UP_LEFT,
    UP_RIGHT,
    DOWN_LEFT,
    DOWN_RIGHT
} Direction;

typedef struct {
    bool pressed;
    bool justPressed;
    bool justReleased;
    Uint32 nextRepeat;
    bool firstPressHandled;
} KeyState;

typedef struct {
    // ⌨️ Basic keys
    KeyState space;
    KeyState enter;
    KeyState escape;

    // Movement keys (WASD)
    KeyState w, a, s, d;

    // Arrow keys (NEW)
    KeyState up;
    KeyState down;
    KeyState left;
    KeyState right;

    // Number row
    KeyState digits[10];

    // 🎮 Controller buttons
    KeyState c_up;
    KeyState c_down;
    KeyState c_left;
    KeyState c_right;

    KeyState c_a;      // Cross / A
    KeyState c_b;      // Circle / B
    KeyState c_x;      // Square / X
    KeyState c_y;      // Triangle / Y

    KeyState c_start;  // Options / Menu

    KeyState c_l2;  // Trigger LEFTTRIGGER
    KeyState c_r2;  // Trigger RIGHTTRIGGER

    KeyState c_lstick_up;   // NOTE: Right stick is unused atm...
    KeyState c_lstick_down;
    KeyState c_lstick_left;
    KeyState c_lstick_right;

    // 🖱️ Mouse buttons
    KeyState mouse_left;
    KeyState mouse_right;

} InputManager;

void InputManager_Init(InputManager* im);
void InputManager_Update(InputManager* im);
bool InputManager_Direction(InputManager* im, int* outDir);

#endif

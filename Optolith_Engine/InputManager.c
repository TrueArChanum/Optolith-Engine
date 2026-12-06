
//  InputManager.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "InputManager.h"
#include "frame_time.h"

static void update_key(KeyState* ks, bool pressed, Uint32 now,
                       Uint32 initialDelay, Uint32 repeatInterval) {
    ks->justPressed  = false;
    ks->justReleased = false;

    if (pressed && !ks->pressed) {
        // Fresh press
        ks->justPressed = true;
        ks->firstPressHandled = true;
        ks->nextRepeat = now + initialDelay;   // wait before first repeat
    } else if (!pressed && ks->pressed) {
        // Released
        ks->justReleased = true;
        ks->firstPressHandled = false;
    }

    ks->pressed = pressed;

    // Held down long enough → generate repeat
    if (pressed && ks->firstPressHandled && now >= ks->nextRepeat) {
        ks->justPressed = true;                // synthetic repeat
        ks->nextRepeat = now + repeatInterval; // schedule next repeat
    }
}

static void update_key_no_repeat(KeyState* ks, bool pressed) {
    ks->justPressed  = false;
    ks->justReleased = false;

    if (pressed && !ks->pressed) {
        ks->justPressed = true;
    } else if (!pressed && ks->pressed) {
        ks->justReleased = true;
    }

    ks->pressed = pressed;
}

void InputManager_Init(InputManager* im) {
    memset(im, 0, sizeof(InputManager));
}

void InputManager_Update(InputManager* im) {

    const Uint8* keys = SDL_GetKeyboardState(NULL);
    Uint32 now = g_frame_time.ticks;

    // Configure delays
    const Uint32 initialDelay   = 200; // ms before first repeat
    const Uint32 repeatInterval = 16;  // ms between repeats

    // Keys that SHOULD repeat (menus, UI, typing)
    update_key(&im->space,  keys[SDL_SCANCODE_SPACE],  now, initialDelay, repeatInterval);
    update_key(&im->enter,  keys[SDL_SCANCODE_RETURN], now, initialDelay, repeatInterval);
    update_key(&im->escape, keys[SDL_SCANCODE_ESCAPE], now, initialDelay, repeatInterval);

    // ⌨️ Movement keys — NO REPEAT (Snake-safe)
    update_key_no_repeat(&im->w, keys[SDL_SCANCODE_W]);
    update_key_no_repeat(&im->a, keys[SDL_SCANCODE_A]);
    update_key_no_repeat(&im->s, keys[SDL_SCANCODE_S]);
    update_key_no_repeat(&im->d, keys[SDL_SCANCODE_D]);

    update_key_no_repeat(&im->up,    keys[SDL_SCANCODE_UP]);
    update_key_no_repeat(&im->down,  keys[SDL_SCANCODE_DOWN]);
    update_key_no_repeat(&im->left,  keys[SDL_SCANCODE_LEFT]);
    update_key_no_repeat(&im->right, keys[SDL_SCANCODE_RIGHT]);

    // Number row digits (keep repeat)
    update_key(&im->digits[0], keys[SDL_SCANCODE_0], now, initialDelay, repeatInterval);
    update_key(&im->digits[1], keys[SDL_SCANCODE_1], now, initialDelay, repeatInterval);
    update_key(&im->digits[2], keys[SDL_SCANCODE_2], now, initialDelay, repeatInterval);
    update_key(&im->digits[3], keys[SDL_SCANCODE_3], now, initialDelay, repeatInterval);
    update_key(&im->digits[4], keys[SDL_SCANCODE_4], now, initialDelay, repeatInterval);
    update_key(&im->digits[5], keys[SDL_SCANCODE_5], now, initialDelay, repeatInterval);
    update_key(&im->digits[6], keys[SDL_SCANCODE_6], now, initialDelay, repeatInterval);
    update_key(&im->digits[7], keys[SDL_SCANCODE_7], now, initialDelay, repeatInterval);
    update_key(&im->digits[8], keys[SDL_SCANCODE_8], now, initialDelay, repeatInterval);
    update_key(&im->digits[9], keys[SDL_SCANCODE_9], now, initialDelay, repeatInterval);

    // 🎮
    if (g_controller) {
        // D-Pad
        update_key_no_repeat(&im->c_up,
                             SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_DPAD_UP));

        update_key_no_repeat(&im->c_down,
                             SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN));

        update_key_no_repeat(&im->c_left,
                             SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT));

        update_key_no_repeat(&im->c_right,
                             SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT));

        // Face buttons
        update_key(&im->c_a,
                   SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_A),
                   now, initialDelay, repeatInterval);

        update_key(&im->c_b,
                   SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_B),
                   now, initialDelay, repeatInterval);

        update_key(&im->c_x,
                   SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_X),
                   now, initialDelay, repeatInterval);

        update_key(&im->c_y,
                   SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_Y),
                   now, initialDelay, repeatInterval);

        update_key(&im->c_start,
                   SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_START),
                   now, initialDelay, repeatInterval);

        // 🔘 Triggers (L2 / R2)
        Sint16 l2 = SDL_GameControllerGetAxis(g_controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
        Sint16 r2 = SDL_GameControllerGetAxis(g_controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);

        const int TRIGGER_THRESHOLD = 16000; // adjust to taste

        update_key_no_repeat(&im->c_l2, l2 > TRIGGER_THRESHOLD);
        update_key_no_repeat(&im->c_r2, r2 > TRIGGER_THRESHOLD);

        // 🕹️ Left Stick (snappy radial deadzone + hysteresis + direction snapping)
        {
            Sint16 lx = SDL_GameControllerGetAxis(g_controller, SDL_CONTROLLER_AXIS_LEFTX);
            Sint16 ly = SDL_GameControllerGetAxis(g_controller, SDL_CONTROLLER_AXIS_LEFTY);

            const float DEADZONE_ENTER = 12000.0f;
            const float DEADZONE_EXIT  =  8000.0f;

            // Compute magnitude (radial deadzone)
            float fx = (float)lx;
            float fy = (float)ly;
            float magnitude = sqrtf(fx*fx + fy*fy);

            static bool stick_active = false;

            bool active_now = false;

            if (!stick_active) {
                // Must exceed ENTER threshold to activate
                if (magnitude > DEADZONE_ENTER)
                    active_now = true;
            } else {
                // Must fall below EXIT threshold to deactivate
                if (magnitude > DEADZONE_EXIT)
                    active_now = true;
            }

            stick_active = active_now;

            // Reset all directions first
            bool up=false, down=false, left=false, right=false;

            if (stick_active) {
                // Snap to strongest axis
                if (fabsf(fx) > fabsf(fy)) {
                    left  = (fx < 0);
                    right = (fx > 0);
                } else {
                    up    = (fy < 0);
                    down  = (fy > 0);
                }
            }

            update_key_no_repeat(&im->c_lstick_left,  left);
            update_key_no_repeat(&im->c_lstick_right, right);
            update_key_no_repeat(&im->c_lstick_up,    up);
            update_key_no_repeat(&im->c_lstick_down,  down);
        }
    }
}

bool InputManager_Direction(InputManager* im, int* outDir) {

    static Uint32 lastDiagonalTime = 0;
    Uint32 now = g_frame_time.ticks;

    bool up =
    im->w.pressed ||
    im->up.pressed ||
    im->c_up.pressed ||
    im->c_lstick_up.pressed;

    bool down =
    im->s.pressed ||
    im->down.pressed ||
    im->c_down.pressed ||
    im->c_lstick_down.pressed;

    bool left =
    im->a.pressed ||
    im->left.pressed ||
    im->c_left.pressed ||
    im->c_lstick_left.pressed;

    bool right =
    im->d.pressed ||
    im->right.pressed ||
    im->c_right.pressed ||
    im->c_lstick_right.pressed;

    // Diagonal detection
    if ((up && left) || (up && right) || (down && left) || (down && right)) {
        *outDir = (up && left)  ? UP_LEFT  :
        (up && right) ? UP_RIGHT :
        (down && left)? DOWN_LEFT :
        DOWN_RIGHT;
        lastDiagonalTime = now;
        return true;
    }

    // Debounce: if we just did a diagonal, ignore single-axis for ~150ms
    if (now - lastDiagonalTime < 150) {
        return false;
    }

    // Single-axis
    if (up)    { *outDir = UP; return true; }
    if (down)  { *outDir = DOWN; return true; }
    if (left)  { *outDir = LEFT; return true; }
    if (right) { *outDir = RIGHT; return true; }

    return false;
}

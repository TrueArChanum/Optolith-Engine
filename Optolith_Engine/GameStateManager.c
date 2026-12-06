
// GameStateManager.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "GameStateManager.h"
#include "OpenGL_context.h"
#include "frame_time.h"
#include <stdio.h>

#include "steam_wrapper.h"

void push_state(GameStateManager* mgr, GameStateInterface* state) {
    if (mgr->top >= MAX_STATE_STACK - 1) {
        fprintf(stderr, "⚠️ GameStateInterface stack overflow!\n");
        return;
    }

    state->has_been_popped = false;
    state->has_started = false;  // ✅ Initialize to false

    mgr->top++;
    mgr->stack[mgr->top] = state;
    printf("📦 Pushed state: %p\n", (void*)state);
    printf("📦 Stack depth after push: %d\n", mgr->top);
    if (state->on_enter) state->on_enter(state);
}

//TEST
void pop_state(GameStateManager* mgr) {
    if (!mgr) {
        fprintf(stderr, "❌ FATAL: GameStateManager is NULL\n");
        return;
    }

    if (mgr->top < 0) {
        fprintf(stderr, "❌ FATAL: Attempted to pop from empty stack (underflow)\n");
        return;
    }

    GameStateInterface* state = mgr->stack[mgr->top];

    if (!state) {
        fprintf(stderr, "⚠️ NULL state detected at stack position %d\n", mgr->top);
        mgr->stack[mgr->top] = NULL;
        mgr->top--;
        return;
    }

    if (state->has_been_popped) {
        fprintf(stderr, "⚠️ DOUBLE POP DETECTED: %p (already popped)\n", (void*)state);
        return;
    }

    state->has_been_popped = true;
    state->finished = false;

    printf("🧹 Popping state: %p (top=%d)\n", (void*)state, mgr->top);

    // Remove from stack *before* calling on_exit,
    // so on_exit can safely push new states.
    mgr->stack[mgr->top] = NULL;
    mgr->top--;

    if (mgr->top < 0) {
        printf("🧹 Stack is now empty\n");
    } else {
        printf("🧹 Stack depth after pop: %d\n", mgr->top);
    }

    // 🔥 Now run exit callback (this is where WurmMenu pushes WurmGame)
    if (state->on_exit) {
        state->on_exit(state);
    }
}

GameStateInterface* current_state(GameStateManager* mgr) {
    if (mgr->top < 0) return NULL;

    GameStateInterface* state = mgr->stack[mgr->top];
    if (!state || (uintptr_t)state == 0xDEADBEEF) {
        fprintf(stderr, "☠️ Poisoned or NULL state detected at stack top\n");
        return NULL;
    }

    return state;
}

void init_game_loop(GameStateManager* mgr) {
    mgr->last_frame_time = g_frame_time.ticks;
}

void tick_game_loop(GameStateManager* mgr) {
    if (!mgr || mgr->top < 0) return;

    // ✅ Use cached ticks from frame_time_begin() called in main_loop
    Uint32 now = g_frame_time.ticks;

    GameStateInterface* state = current_state(mgr);
    if (!state || state->has_been_popped) return;
    if (mgr->top > 0 && state->pause_when_covered) return;

    // 🚪 Poll events
    SDL_Event event;
    while (SDL_PollEvent(&event)) {

        // 🔌 HOT‑PLUG: 🎮 Controller added
        if (event.type == SDL_CONTROLLERDEVICEADDED) {
            if (!g_controller) {
                g_controller = SDL_GameControllerOpen(event.cdevice.which);
                if (g_controller) {
                    printf("🎮 Controller connected: %s\n",
                           SDL_GameControllerName(g_controller));
                }
            }
        }

        // 🔌 HOT‑UNPLUG: 🎮 Controller removed
        if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
            if (g_controller &&
                SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g_controller)) ==
                event.cdevice.which) {

                printf("🎮 Controller removed\n");
            SDL_GameControllerClose(g_controller);
            g_controller = NULL;
                }
        }

        // Quit event
        if (event.type == SDL_QUIT) {
            state->finished = true;
        }

        // Forward to current state
        if (state->handle_event) {
            state->handle_event(state, &event);
        }
    }

    //BEGIN STEAM API
    steam_update();
    //END STEAM API

    // ⏱ Delta time in ms for systems that still expect it
    Uint32 delta_time = now - mgr->last_frame_time;
    mgr->last_frame_time = now;

    // 🔄 Update current state
    if (state->update && !state->finished) {
        state->update(state, delta_time);
        state->has_started = true;
    }

    // 🎨 Render current state
    if (state->render) {
        gl_begin_frame();
        state->render(state);
        gl_end_frame();
    }

    // 🧹 Only pop if the state we updated is STILL on top
    if (state->is_finished && state->is_finished(state)) {
        if (mgr->stack[mgr->top] == state) {
            printf("🧹 Popping state: %p\n", (void*)state);
            pop_state(mgr);
        }
    }
}


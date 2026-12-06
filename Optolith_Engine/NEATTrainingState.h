
//  NEATTrainingState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "GameStateManager.h"
#include "InputManager.h"
#include "neat.h"
#include "OpenGL_texture.h"

typedef struct {
    GameStateInterface base;

    InputManager input;
    bool mouse_was_down;

    int target_generations;
    int current_gen;
    int current_genome;
    bool done;
} NEATTrainingState;

GameStateInterface* create_neat_training_state(int generations);

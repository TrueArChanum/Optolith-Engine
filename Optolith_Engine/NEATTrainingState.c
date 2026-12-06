
//  NEATTrainingState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "NEATTrainingState.h"
#include "GameStateManager.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "OpenGL_sprite_batch.h"
#include "frame_time.h"
#include "wurm_game.h"
#include "SDL_colors.h"

static void training_on_enter(GameStateInterface* self) {

    NEATTrainingState* t = (NEATTrainingState*)self;

    InputManager_Init(&t->input);
    t->mouse_was_down = false;

    printf("=== NEAT Training Started (%d generations) ===\n",
           t->target_generations);

    // Stop audio callback entirely
    SDL_PauseAudio(1);

    // Stop all music & sound
    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    // Resume audio callback
    SDL_PauseAudio(0);
    // Resume gameplay music
    play_music_endless("happy_tune"); //bad in electron!

    // 1. Reset population (fresh random genomes)
    neat_population_init(&g_pop, WURM_NEAT_INPUTS, WURM_NEAT_OUTPUTS);

    // 2. Try to load previous best genome
    NEATGenome loaded;
    if (neat_load_genome(&loaded, NEAT_SAVE_PATH)) {
        printf("Loaded previous best genome into population.\n");

        // Insert as elite
        g_pop.population[0] = loaded;

        // Restore saved fitness
        g_pop.population[0].fitness = loaded.fitness;

        // Update global best
        g_global_best_fitness = loaded.fitness;

        // Build network for playback
        neat_build_network(&g_neat_network, &loaded);
        neat_best_network = &g_neat_network;
    } else {
        printf("No previous best genome found. Starting fresh.\n");
        g_global_best_fitness = -1e9f;
    }
}

static void training_update(GameStateInterface* self, Uint32 dt) {

    (void)dt;

    NEATTrainingState* t = (NEATTrainingState*)self;

    // If another state already requested cancel
    if (neat_cancel_requested || self->finished)
        return;

    //BEGIN 🖱️ + ⌨️ + 🎮 Unified Cancel Input
    InputManager_Update(&t->input);

    bool cancel =
    t->input.escape.justPressed ||
    t->input.enter.justPressed  ||
    t->input.space.justPressed  ||
    t->input.c_a.justPressed    ||
    t->input.c_b.justPressed    ||
    t->input.c_start.justPressed;

    // Mouse click cancel (single click)
    int mx, my;
    Uint32 mouse = SDL_GetMouseState(&mx, &my);
    bool mouse_down = mouse & SDL_BUTTON(SDL_BUTTON_LEFT);
    bool mouse_clicked = mouse_down && !t->mouse_was_down;
    t->mouse_was_down = mouse_down;

    if (mouse_clicked)
        cancel = true;

    if (cancel) {
        printf("Training cancelled by user.\n");
        neat_cancel_requested = true;
        self->finished = true;
        return;
    }
    //END

    // 🧬 NEAT Training Loop
    for (int i = 0; i < NEAT_POP_SIZE; i++) {
        float new_fitness = neat_evaluate_genome(&g_pop.population[i]);
        g_pop.population[i].fitness = new_fitness;
    }

    neat_population_evolve(&g_pop);

    t->current_gen++;

    printf("Generation %d complete. Best fitness: %.2f\n",
           t->current_gen,
           (double)g_pop.population[0].fitness);

    if (t->current_gen >= t->target_generations) {
        self->finished = true;
    }
}

static void training_on_exit(GameStateInterface* self) {

    NEATTrainingState* t = (NEATTrainingState*)self;

    // Stop audio callback entirely
    SDL_PauseAudio(1);

    // Stop all music & sound
    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    clear_text_cache();
    clear_text_batches();

    printf("=== NEAT Training Finished ===\n");

    // Resume audio callback
    SDL_PauseAudio(0);

    // Resume gameplay music
    play_music_endless("leap");

    free(t);
}

static void training_render(GameStateInterface* self) {

    NEATTrainingState* t = (NEATTrainingState*)self;

    // Progress bar
    int cycle = 11;
    float progress = (float)(t->current_gen % cycle) / (float)cycle;
    float bar_w = 120.0f * progress;
    float bar_h = 30.0f;

    batch_clear_gl(&rect_batch_gl);

    batch_add_quad_gl(&rect_batch_gl,
                      100, 80,
                      bar_w, bar_h,
                      0,0,1,1,
                      COLOR_BAR_GREEN);

    draw_text_gl("NOTE: AI still Experimental!", 75, 20, COLOR_DRAWGRAY); // TODO
    draw_text_gl("Not suitable for FRESSER nor KRIEG MODE!", 35, 40, COLOR_DRAWGRAY);

    draw_text_gl("Training NEAT...", 100, 100, COLOR_WHITE);

    char buf[64];
    snprintf(buf, sizeof(buf), "Generation %d / %d",
             t->current_gen, t->target_generations);
    draw_text_gl(buf, 100, 140, COLOR_WHITE);

    // ⭐ fitness display
    char buf2[64];
    snprintf(buf2, sizeof(buf2), "Fitness: %.2f",
             (double)g_pop.population[0].fitness);
    draw_text_gl(buf2, 100, 160, COLOR_WHITE);

    batch_flush_gl(&rect_batch_gl, g_programs[SHADER_BASIC],
                   0,0, g_frame_time.ticks*0.001f,
                   g_off.width, g_off.height);

    flush_text_batches(g_programs[SHADER_BASIC],
                       0,0, g_frame_time.ticks*0.001f,
                       g_off.width, g_off.height);
}

static bool training_is_finished(GameStateInterface* self) {
    return self->finished;
}

GameStateInterface* create_neat_training_state(int generations) {

    NEATTrainingState* t = calloc(1, sizeof(NEATTrainingState));
    if (!t) return NULL;

    t->target_generations = generations;
    t->current_gen = 0;
    t->current_genome = 0;
    t->done = false;

    t->base.type = STATE_UNKNOWN;

    t->base.update = training_update;
    t->base.render = training_render;
    t->base.on_enter = training_on_enter;
    t->base.on_exit = training_on_exit;
    t->base.is_finished = training_is_finished;
    t->base.finished = false;
    t->base.pause_when_covered = false;
    t->base.has_been_popped = false;
    t->base.has_started = false;

    return (GameStateInterface*)t;
}

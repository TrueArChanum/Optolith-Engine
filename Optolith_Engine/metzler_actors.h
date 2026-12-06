
// metzler_actors.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"

#define ACTOR_MAX_STEP_FACTOR 0.8f   // fraction of height they can step

// Initialize actor system (called once at startup)
void Actors_Init(void);

// Update all actors (called once per frame)
void Actors_Update(float dt);
void Actor_MoveWithStep(Actor* a, float dx, float dz, float max_step);

// Free all actors (called at shutdown)
void Actors_Shutdown(void);

// Spawn a new actor
Actor* Actor_SpawnEnemy(float x, float y, float z, EnemyKind kind);
Actor* Actor_Spawn(float x, float y, float z, ActorType type);

// Global actor list
extern Actor actors[];
extern int num_actors;

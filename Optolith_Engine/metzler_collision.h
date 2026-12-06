
// metzler_collision.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"

// Move an actor with swept-circle collision against world geometry.
void Collision_MoveActor(Actor* a, float dx, float dz);

// Simple circle test (used by player)
bool Collision_CheckCircle(float x, float z, float radius);

// Push circle out of walls (used by player)
void Collision_ResolveCircle(float* x, float* z, float radius);

// Actor vs Actor collision using BSP
void Collision_Actors(void);

Sector* Collision_GetCurrentSector(float x, float z);

void Collision_PlayerVsActors(void);

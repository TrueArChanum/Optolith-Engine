
// metzler_thinkers.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

// Initialize thinker system (called at game start)
void Thinkers_Init(void);

// Update all thinkers (called once per frame)
void Thinkers_Update(float dt);

// Add a thinker
void Thinkers_Add(void (*func)(void* data, float dt), void* data);

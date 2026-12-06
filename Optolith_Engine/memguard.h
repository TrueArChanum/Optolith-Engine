
//  memguard.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef MEMGUARD_H
#define MEMGUARD_H

#include <stdbool.h>

#define POISON_PTR ((void*)0xDEADBEEF)

// Forward declarations
typedef struct Kaempfer Kaempfer;
typedef struct Unit Unit;
typedef struct GameState GameState;

// Poison detection
bool is_poisoned_ptr(const void* ptr);

// Safe free
void safe_free(void** ptr);

// Cleanup functions
void free_kaempfer(Kaempfer* k);
void free_unit(Unit* u);

Kaempfer* clone_kaempfer(const Kaempfer* original);
void delete_all_enemies(GameState* state);

#endif // MEMGUARD_H


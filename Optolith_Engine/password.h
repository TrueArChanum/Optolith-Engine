
//  password.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef PASSWORD_H
#define PASSWORD_H

#include <stdint.h>

enum {  PASSWORD_LENGTH = 4 };

// Color-coded chest types
typedef enum {
    CHEST_GREEN,
    CHEST_BLUE,
    CHEST_RED
} ChestType;

// Generate a 4-letter uppercase password for a given worldseed + chest type.
// Output buffer must be at least 5 bytes (4 chars + null terminator).
void password_generate(uint32_t worldseed, ChestType type, char out[5]);

#endif

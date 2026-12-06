
// password.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "password.h"

// Internal salts per chest type
#define SALT_GREEN 0xCAFED00D
#define SALT_BLUE  0xBEEFBABE
#define SALT_RED   0x1337C0DE

// Simple FNV-1a hash
static uint32_t fnv1a(uint32_t x) {

    uint32_t hash = 0x811C9DC5;

    for (int i = 0; i < 4; i++) {

        uint8_t byte = (x >> (i * 8)) & 0xFF;
        hash ^= byte;
        hash *= 0x01000193;
    }
    return hash;
}

// Your custom RNG (example LCG)
// Replace with your own RNG if needed
static uint32_t rng_state = 1;

static void rng_seed(uint32_t seed) {
    rng_state = seed ? seed : 1;
}

static uint32_t rng_next() {
    rng_state = (rng_state * 1664525u + 1013904223u);
    return rng_state;
}

// Derive seed from worldseed + salt
static uint32_t derive_seed(uint32_t worldseed, uint32_t salt) {
    uint32_t h = fnv1a(worldseed);
    return h ^ salt;
}

// Public password generator
void password_generate(uint32_t worldseed, ChestType type, char out[5]) {

    uint32_t salt = 0;

    switch (type) {
        case CHEST_GREEN: salt = SALT_GREEN; break;
        case CHEST_BLUE:  salt = SALT_BLUE;  break;
        case CHEST_RED:   salt = SALT_RED;   break;
    }

    uint32_t seed = derive_seed(worldseed, salt);
    rng_seed(seed);

    for (int i = 0; i < PASSWORD_LENGTH; i++) {
        uint32_t r = rng_next() % 26;
        out[i] = 'A' + r;
    }
    out[PASSWORD_LENGTH] = '\0';
}

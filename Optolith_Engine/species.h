
//  species.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

// 🧬 Species definitions
typedef enum {
    SPECIES_HUMAN,
    SPECIES_ROBOT,
    SPECIES_MYSTIC
} Species;

// 🚻 Gender definitions
typedef enum {
    GENDER_MALE,          // Human
    GENDER_FEMALE,        // Human

    GENDER_BINARY,        // Robot
    GENDER_TERNARY,       // Robot
    GENDER_QUANTUM,       // Robot

    GENDER_PRIMORDIAL,    // Mystic
    GENDER_UNDEFINED,     // Mystic
    GENDER_TRANSGENDER,   // Mystic

    GENDER_UNKNOWN
} Gender;

// 🧑‍🚀 Hero class definitions
typedef enum {
    CLASS_INFILTRATOR,
    CLASS_BRUTE,
    CLASS_STRIKER,
    CLASS_ZOMBIE
} HeroClass;


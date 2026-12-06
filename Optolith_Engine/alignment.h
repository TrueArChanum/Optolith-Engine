
//  alignment.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

typedef enum {
    ALIGNMENT_LAWFUL_GOOD,
    ALIGNMENT_NEUTRAL_GOOD,
    ALIGNMENT_CHAOTIC_GOOD,
    ALIGNMENT_LAWFUL_NEUTRAL,
    ALIGNMENT_TRUE_NEUTRAL,
    ALIGNMENT_CHAOTIC_NEUTRAL,
    ALIGNMENT_LAWFUL_EVIL,
    ALIGNMENT_NEUTRAL_EVIL,
    ALIGNMENT_CHAOTIC_EVIL
} Alignment;

// TODO: Integrate Alignment into Hero Creation
// Consider letting the player choose an initial alignment (e.g. Lawful Good, Chaotic Evil) NOTE: instead of Playername! Handle Name in another Step.
// AND evolve based on in-game actions and decisions.
// This affects AI behavior, vendor interactions, and affiliation dynamics.

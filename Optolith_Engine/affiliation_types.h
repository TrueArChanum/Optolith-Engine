
//  affiliation_types.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdint.h>  // ✅ Required for int8_t
#include "species.h"  // For Species
/*
#define AFFILIATION_MIN -8
#define AFFILIATION_MAX 8
#define MAX_SPECIES 3
*/
enum {
    AFFILIATION_MIN = -8,
    AFFILIATION_MAX = 8,
    MAX_SPECIES = 3
};

typedef enum {
    FACTION_PLAYER,
    FACTION_KRAKEN_BROOD,
    FACTION_VENDOR_GUILD,
    FACTION_NEUTRAL,
    FACTION_ENEMY,
    // Add more as needed
} Faction;

typedef int8_t AffiliationMatrix[MAX_SPECIES];



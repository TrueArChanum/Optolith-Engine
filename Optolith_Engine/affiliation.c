
//  affiliation.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "affiliation.h"
#include "math_utils.h"  // For clamp()
#include "rules.h"

#define HOSTILITY_THRESHOLD -3
#define MAX_FACTIONS 5

int8_t faction_relations[MAX_FACTIONS][MAX_FACTIONS] = {
    // PLAYER      KRAKEN     VENDOR     NEUTRAL    ENEMY
    {   +8,         -6,        +4,         0,        -5 },  // PLAYER
    {   -6,         +8,        -4,        -4,        -3 },  // KRAKEN_BROOD
    {   +4,         -4,        +8,        +2,        -2 },  // VENDOR_GUILD
    {    0,         -4,        +2,        +8,        -1 },  // NEUTRAL
    {   -5,         -3,        -2,        -1,        +8 }   // ENEMY
};

void init_affiliation_matrix(AffiliationMatrix matrix, Species self_species) {
    // 🧠 Hardcoded affiliation table: [self_species][target_species]
    static const int8_t default_affiliations[MAX_SPECIES][MAX_SPECIES] = {
        // HUMAN      ROBOT      MYSTIC
        { +2,         0,         -1 },     // HUMAN
        {  0,        +2,         -1 },     // ROBOT
        { -1,        -2,         +2 }      // MYSTIC
    };

    // ✅ Copy row for self_species into matrix
    for (int i = 0; i < MAX_SPECIES; i++) {
        matrix[i] = default_affiliations[self_species][i];
    }
}

// NOTE: e.g. Chaotic evil -2 & Mystic vs. Robot -2 = -4 -> HOSTILE!
bool is_hostile_to(const Kaempfer* self, const Kaempfer* other) {
    if (self == other) return false;

    // Normalize read: any non-zero is true
    if (self->personallyHostileTo[other->id] != 0) return true;

    int factionScore = faction_relations[self->faction][other->faction];
    if (factionScore < HOSTILITY_THRESHOLD) return true;

    if (self->faction == other->faction) return false;

    return self->affiliations[other->species] < HOSTILITY_THRESHOLD;
}

bool is_friendly_to(const Kaempfer* self, const Kaempfer* other) {
    return self->affiliations[other->species] > 0;
}

int get_affiliation_score(const Kaempfer* self, Species target) {
    return self->affiliations[target];
}

void adjust_affiliation(Kaempfer* self, Species target, int delta) {
    int8_t* value = &self->affiliations[target];
    *value = clamp(*value + delta, AFFILIATION_MIN, AFFILIATION_MAX);
}

void apply_alignment_bias(AffiliationMatrix matrix, Alignment alignment) {
    int bias = 0;
    switch (alignment) {
        case ALIGNMENT_CHAOTIC_EVIL: bias = -2; break;
        case ALIGNMENT_NEUTRAL_EVIL: bias = -1; break;
        case ALIGNMENT_CHAOTIC_NEUTRAL: bias = -1; break;
        case ALIGNMENT_LAWFUL_GOOD: bias = +2; break;
        default: bias = 0; break;
    }

    for (int i = 0; i < MAX_SPECIES; i++) {
        matrix[i] = clamp(matrix[i] + bias, AFFILIATION_MIN, AFFILIATION_MAX);
    }
}

/*
// TODO maybe...

🔸 Hostility Decay
Let grudges fade over time to simulate diplomacy or forgiveness.

🔸 Faction-wide Broadcast
Allow units to alert nearby allies when attacked, triggering coordinated responses.

🔸 Diplomatic Thresholds
Only flip canFight or trigger retaliation if affiliation drops below a certain level (e.g. -3).

🔸 Reputation System
Track how factions perceive the player globally, affecting prices, quests, or access.

*/


//  spell_types.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "damage_types.h"

enum {  MAX_SPELL_SLOTS = 4 };

// Forward declarations
struct Kaempfer;
typedef struct Kaempfer Kaempfer;

struct GameState;
typedef struct GameState GameState;

// Spell effect function pointer
typedef bool (*SpellEffectFn)(GameState* state, Kaempfer* caster, int level, int tx, int ty);

typedef enum {
    SPELL_NONE = -1,
    SPELL_1 = 0,
    SPELL_2,
    SPELL_3,
    SPELL_4,
    SPELL_BLAZE,    // 🔥
    SPELL_FREEZE,   // 🧊
    SPELL_COUNT
} SpellType;

typedef struct {
    SpellType type;
    const char* name;
    uint8_t level;
    uint8_t rangeMin;
    uint8_t rangeMax;
    uint8_t aoe_size;
    uint8_t dice_type;
    bool has_dot;
    uint8_t dot_duration;
    Schadentyp damage_type;
    bool friendly_fire;
    bool targets_empty_tiles;
    int sprite_index;   // 🖼️
    int max_level;
} Spell;

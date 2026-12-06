
//  magic.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "spell_types.h"

struct GameState;
typedef struct GameState GameState;
typedef struct Kaempfer Kaempfer;

SpellEffectFn get_spell_effect(SpellType type);
Spell get_spell_definition(SpellType type, int level);

Spell get_blaze_definition(int level);
Spell get_freeze_definition(int level);

bool cast_blaze(GameState* state, Kaempfer* caster, int level, int tx, int ty);
bool cast_freeze(GameState* state, Kaempfer* caster, int level, int tx, int ty);



//  monster.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef MONSTER_H
#define MONSTER_H

#include "alignment.h"
#include "damage_types.h"
#include "game_state.h"
#include "species.h"
#include "types.h"

// 🧬 Monster definition
typedef struct {
    const char* name;
    Schadentyp damage_type;
    int base_power;
    int base_speed;
    int base_weapon_skill;
    int base_constitution;
    SpriteSheet* sprite_sheet;
    int sprite_indices[3]; // DOWN, LEFT, UP; NOTE: RIGHT=LEFT(mirrored by Code) 🦇
    bool canEquipGear;
    bool canFly;

    int base_ai_delay_min;
    int base_ai_delay_range;
    int movement_delay_base;
    int movement_delay_range;

    uint32_t xp_reward;             // 🧠 individual Monster XP reward
    LootTable loot_table;           // 🎁 TODO loot table
    uint16_t gold_drop_min;         // 💰 Gold
    uint16_t gold_drop_max;         // 💰 ...

    Species species;
    Alignment alignment;

    const char* ambient_sounds[4]; // up to 4 random sounds
    int ambient_sound_count;

} MonsterDefinition;

// 🧠 Monster logic
const MonsterDefinition* get_monster_definition(MonsterType type);
void setup_monster(GameState* state, Kaempfer* enemy, Unit* unit, int tx, int ty, MonsterType type);
void init_monster_definitions(void);

#endif // MONSTER_H

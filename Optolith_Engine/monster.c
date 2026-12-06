
//  monster.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "frame_time.h"
#include "game_init.h"
#include "game_state.h"
#include "monster.h"
#include "memguard.h"
#include "rules.h"
#include "movement.h"
#include "affiliation.h"

static MonsterDefinition monster_definitions[MONSTER_TYPE_COUNT];

// TODO LOOT!
LootTable empty_loot_table = {
    .entries = {{0, 0.0f}}, // dummy entry
    .count = 0
};

void init_monster_definitions(void) {
    // 💀
    monster_definitions[MONSTER_SKELETON] = (MonsterDefinition) {
        .name = "Skeleton",
        .species = SPECIES_MYSTIC,  // ✅ Skeletons are mystic
        .alignment = ALIGNMENT_NEUTRAL_EVIL,  // 💀 Cold, calculating
        .damage_type = ST_TRAUMA,
        .base_power = 2,
        .base_speed = 1,
        .base_weapon_skill = 1,
        .base_constitution = 6,
        .sprite_sheet = skeleton_sheet,
        .sprite_indices = {0, 2, 4},
        .canEquipGear = true,
        .canFly = false,

        .base_ai_delay_min = 5,
        .base_ai_delay_range = 15,
        .movement_delay_base = 2,
        .movement_delay_range = 4,

        .xp_reward = 40,
        .loot_table = empty_loot_table,
        .gold_drop_min = 1,
        .gold_drop_max = 1111,

        .ambient_sound_count = 1,
        .ambient_sounds = { "skeleton_roar" }
    };
    // 🪰
    monster_definitions[MONSTER_MEGA_BAT] = (MonsterDefinition) {
        .name = "Megabat",
        .species = SPECIES_MYSTIC,
        .alignment = ALIGNMENT_CHAOTIC_EVIL,  // 🪰 Wild and erratic
        .damage_type = ST_TRAUMA,
        .base_power = 0,
        .base_speed = 2,
        .base_weapon_skill = 0,
        .base_constitution = 3,
        .sprite_sheet = bat_sheet,
        .sprite_indices = {0, 2, 4},
        .canEquipGear = false,
        .canFly = true,

        .base_ai_delay_min = 1,
        .base_ai_delay_range = 10,
        .movement_delay_base = 1,
        .movement_delay_range = 3,

        .xp_reward = 10,

        .loot_table = empty_loot_table,
        .gold_drop_min = 0,
        .gold_drop_max = 0,

        .ambient_sound_count = 1,
        .ambient_sounds = { "megabat_pigeon" }
    };
}

const MonsterDefinition* get_monster_definition(MonsterType type) {
    if (type >= MONSTER_TYPE_COUNT) {
        SDL_Log("⚠️ Invalid MonsterType requested: %d", type);
        return NULL;
    }
    return &monster_definitions[type];
}

void setup_monster(GameState* state, Kaempfer* enemy, Unit* unit, int tx, int ty, MonsterType type) { // BUG memory leak?
    (void)state;

    const MonsterDefinition* def = get_monster_definition(type);
    if (!def || !def->sprite_sheet) {
        SDL_Log("❌ setup_monster failed: invalid definition or missing sprite sheet for type=%d", type);
        return;
    }

    int kraft  = rng_range(&world_rng, 3) + def->base_power;
    int geschwindigkeit = rng_range(&world_rng, 3) + def->base_speed;
    int waffenfertigkeit = rng_range(&world_rng, 3) + def->base_weapon_skill;
    int konstitution = rng_range(&world_rng, 3) + def->base_constitution;

    initialisiereKaempfer(enemy, def->name, kraft, geschwindigkeit, waffenfertigkeit, konstitution, def->damage_type);

    int id = enemy - state->enemies;
    if (id < 0 || id >= MAX_ENEMIES) {
        SDL_Log("❌ Invalid enemy index: %d", id);
        enemy->active = false;
        return;
    }

    enemy->id = 1 + id;
    enemy->species = def->species;
    init_affiliation_matrix(enemy->affiliations, enemy->species);
    enemy->alignment = def->alignment;
    enemy->faction = FACTION_ENEMY;
    apply_alignment_bias(enemy->affiliations, enemy->alignment);
    init_zonen(enemy);

    enemy->monster_type = type;
    enemy->xp_reward = def->xp_reward;
    enemy->gold = rng_range(&enemy->rng, def->gold_drop_max - def->gold_drop_min + 1) + def->gold_drop_min;

    enemy->active = true;
    enemy->istTot = false;
    enemy->istBewusstlos = false;
    enemy->pushCooldown = 30;
    enemy->movementMode = def->canFly ? MOVE_MODE_FLYING : MOVE_MODE_DEFAULT;
    apply_default_defense(enemy);

    enemy->position.x = tx * TILE_SIZE;
    enemy->position.y = ty * TILE_SIZE;

    enemy->baseAiDelay = rng_range(&world_rng, def->base_ai_delay_range) + def->base_ai_delay_min;
    enemy->movementDelayFactor = rng_range(&world_rng, def->movement_delay_range) + def->movement_delay_base;

    // 🛡️ Weapon and armor setup
    if (def->canEquipGear) {
        int weapon_index = rng_range(&world_rng, numWaffen);
        Waffe* weapon_copy = malloc(sizeof(Waffe));
        if (weapon_copy) {
            memcpy(weapon_copy, &waffen[weapon_index], sizeof(Waffe));
            enemy->currentWeaponPtr = weapon_copy;
            enemy->waehlteWaffe = *weapon_copy;
            enemy->owns_weapon = true;
        }

        int maxArmorToAssign = rng_range(&world_rng, MAX_RUESTUNGEN + 1);
        int indices[numRuestung];
        for (int i = 0; i < numRuestung; i++) indices[i] = i;

        for (int i = numRuestung - 1; i > 0; i--) {
            int j = rng_range(&world_rng, i + 1);
            int temp = indices[i]; indices[i] = indices[j]; indices[j] = temp;
        }

        enemy->ruestungAnzahl = 0;
        for (int i = 0; i < maxArmorToAssign && i < numRuestung && i < MAX_RUESTUNGEN; i++) {
            const RuestungsElement* r = &ruestungsteile[indices[i]];
            enemy->ruestung[i] = *r;
            enemy->ruestung_ptr[i] = r;
            enemy->ruestungAnzahl++;
        }
    } else {
        Waffe* weapon_copy = malloc(sizeof(Waffe));
        if (weapon_copy) {
            memcpy(weapon_copy, &waffen[1], sizeof(Waffe));  // Fangs
            enemy->currentWeaponPtr = weapon_copy;
            enemy->waehlteWaffe = *weapon_copy;
            enemy->owns_weapon = true;
        }
        enemy->ruestungAnzahl = 0;
    }

    unit->movement = calloc(1, sizeof(Movement));

    if (!unit->movement) {
        SDL_Log("❌ Failed to allocate movement for monster at (%d,%d)", tx, ty);
        enemy->active = false;
        return;
    }

    movement_init(unit->movement, tx, ty, NULL, NULL);
    unit->movement->mode = enemy->movementMode;
    unit->movement->owner = unit;

    unit->kaempfer_ptr = enemy;
    unit->type = UNIT_TYPE_ENEMY;
    unit->owns_movement = true;
    unit->owns_kaempfer = true;  // ✅ So free_unit() will call free_kaempfer()

    unit->sprite_sheet = def->sprite_sheet;
    unit->anim_state = STATE_IDLE;
    unit->direction = DOWN;
    unit->frameToDraw = def->sprite_indices[DOWN];
    unit->frameDuration = 200;
    unit->anim_offset = rng_next(&world_rng) % 1000;

    unit->state = UNIT_STATE_IDLE;
    unit->current_frame = 0;
    unit->last_frame_time = g_frame_time.ticks;
    unit->flash_timer = 0;

    unit->hitbox_offset_x = 0;
    unit->hitbox_offset_y = 0;
    unit->hitbox_width = TILE_SIZE;
    unit->hitbox_height = TILE_SIZE;

    unit->baseSpriteIndices[DOWN]  = def->sprite_indices[0];
    unit->baseSpriteIndices[LEFT]  = def->sprite_indices[1];
    unit->baseSpriteIndices[RIGHT] = def->sprite_indices[1];
    unit->baseSpriteIndices[UP]    = def->sprite_indices[2];

    //printf("✅ Monster '%s' initialized at (%d,%d)\n", def->name, tx, ty);
    //printf("🐉 Setup: %s (id=%d, ptr=%p) initialized with %d gold\n", def->name, enemy->id, (void*)enemy, enemy->gold);
}


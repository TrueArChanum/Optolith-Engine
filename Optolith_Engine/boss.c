
// boss.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "alignment.h"
#include "frame_time.h"
#include "game_init.h"
#include "game_state.h"
#include "boss.h"
#include "movement.h"
#include "item.h"
#include "affiliation.h"
#include "memguard.h"
#include "magic.h"
#include "species.h"
#include "spell_types.h"

Kaempfer* create_kraken_kaempfer(void) {
    Kaempfer* k = malloc(sizeof(Kaempfer));
    if (!k) return NULL;

    k->owns_self = true;

    //initialisiereKaempfer(k, strdup("Kraken"), 7, 0, 1, 11, ST_TRAUMA); // BUG
    //k->owns_name = true;

    initialisiereKaempfer(k, "Kraken", 7, 0, 1, 11, ST_TRAUMA);
    k->owns_name = false;   // literal, not owned

    k->species = SPECIES_MYSTIC;
    init_affiliation_matrix(k->affiliations, k->species);
    k->alignment = ALIGNMENT_CHAOTIC_EVIL;
    k->faction = FACTION_KRAKEN_BROOD;
    apply_alignment_bias(k->affiliations, k->alignment);
    init_zonen(k);

    k->movementMode = MOVE_MODE_AQUATIC;
    apply_default_defense(k);

    k->baseAiDelay = 30;
    k->movementDelayFactor = 3;

    Waffe* weapon_copy = malloc(sizeof(Waffe));
    if (weapon_copy) {
        memcpy(weapon_copy, &waffen[1], sizeof(Waffe));  // "Fangs"
        k->currentWeaponPtr = weapon_copy;
        k->waehlteWaffe = *weapon_copy;
        k->owns_weapon = true;
    }

    for (int i = 0; i < MAX_RUESTUNGEN; i++) {
        k->ruestung_ptr[i] = NULL;
        k->owns_ruestung[i] = false;
    }

    k->istBewusstlos = false;
    k->istTot = false;
    k->aiCooldown = 0;
    k->pushCooldown = 0;
    k->active = true;
    k->attackCooldown = 0;
    k->xp = 0;
    k->gold = 0;

    k->monster_type = MONSTER_NONE;
    k->xp_reward = 100;

    return k;
}

Kaempfer* create_tentacle_1_kaempfer(void) {
    Kaempfer* k = malloc(sizeof(Kaempfer));
    if (!k) return NULL;

    k->owns_self = true;

    //initialisiereKaempfer(k, strdup("Tentacle"), 5, 2, 2, 7, ST_TRAUMA);
    //k->owns_name = true;
    initialisiereKaempfer(k, "Tentacle", 5, 2, 2, 7, ST_TRAUMA);
    k->owns_name = false;

    k->species = SPECIES_MYSTIC;
    init_affiliation_matrix(k->affiliations, k->species);
    k->alignment = ALIGNMENT_CHAOTIC_EVIL;
    k->faction = FACTION_KRAKEN_BROOD;
    apply_alignment_bias(k->affiliations, k->alignment);
    init_zonen(k);

    k->baseAiDelay = 20;
    k->movementDelayFactor = 2;
    k->movementMode = MOVE_MODE_AQUATIC;
    apply_default_defense(k);
    k->active = true;

    Waffe* weapon_copy = malloc(sizeof(Waffe));
    if (weapon_copy) {
        memcpy(weapon_copy, &waffen[4], sizeof(Waffe));  // Flail
        k->currentWeaponPtr = weapon_copy;
        k->waehlteWaffe = *weapon_copy;
        k->owns_weapon = true;
    }

    for (int i = 0; i < MAX_RUESTUNGEN; i++) {
        k->ruestung_ptr[i] = NULL;
        k->owns_ruestung[i] = false;
    }

    k->monster_type = MONSTER_NONE;
    k->xp_reward = 15;

    return k;
}

Kaempfer* create_tentacle_2_kaempfer(void) {
    Kaempfer* k = malloc(sizeof(Kaempfer));
    if (!k) return NULL;

    k->owns_self = true;

    //initialisiereKaempfer(k, strdup("Arm"), 3, 3, 3, 6, ST_TOEDLICH);
    //k->owns_name = true;
    initialisiereKaempfer(k, "Arm", 3, 3, 3, 6, ST_TOEDLICH);
    k->owns_name = false;

    k->species = SPECIES_MYSTIC;
    init_affiliation_matrix(k->affiliations, k->species);
    k->alignment = ALIGNMENT_CHAOTIC_EVIL;
    k->faction = FACTION_KRAKEN_BROOD;
    apply_alignment_bias(k->affiliations, k->alignment);
    init_zonen(k);

    k->baseAiDelay = 40;
    k->movementDelayFactor = 4;
    k->movementMode = MOVE_MODE_AQUATIC;
    apply_default_defense(k);
    k->active = true;

    Waffe* weapon_copy = malloc(sizeof(Waffe));
    if (weapon_copy) {
        memcpy(weapon_copy, &waffen[5], sizeof(Waffe));  // Bow
        k->currentWeaponPtr = weapon_copy;
        k->waehlteWaffe = *weapon_copy;
        k->owns_weapon = true;
    }

    for (int i = 0; i < MAX_RUESTUNGEN; i++) {
        k->ruestung_ptr[i] = NULL;
        k->owns_ruestung[i] = false;
    }

    k->monster_type = MONSTER_NONE;
    k->xp_reward = 25;

    return k;
}

void reset_bosses(GameState* state) {
    for (int i = 0; i < MAX_BOSSES; i++) {
        state->bosses[i].active = false;
        state->bosses[i].kaempfer_ptr = NULL;
        memset(&state->bosses[i].unit, 0, sizeof(Unit));
    }
    state->boss_count = 0;
}

void cleanup_defeated_bosses(GameState* state) {
    for (int i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];
        Unit* u = &boss->unit;

        if (!boss->active || !u || !u->kaempfer_ptr) continue;

        Kaempfer* k = u->kaempfer_ptr;
        if (!k->istTot) continue;

        // 🛑 Stop ambient sound immediately
        if (k->ambientChannel >= 0) {
            Mix_FadeOutChannel(k->ambientChannel, 300);
            k->ambientChannel = -1;
        }

        if (state->selected_target_is_boss && state->selected_target_index == i) {
            state->selected_target_is_boss = false;
            state->selected_target_index = -1;
        }

        free_unit(u);
        boss->kaempfer_ptr = POISON_PTR;
        boss->active = false;
    }
}

void activate_boss_unit(GameState* state, Kaempfer* k, SpriteSheet* sheet, int x, int y) {
    if (state->boss_count >= MAX_BOSSES) return;
    if (!k) return;  // extra safety

    int anchor_x = x;
    int anchor_y = y;
    int pixel_x = anchor_x * TILE_SIZE;
    int pixel_y = anchor_y * TILE_SIZE;

    k->position.x = pixel_x;
    k->position.y = pixel_y;

    BossUnit* boss = &state->bosses[state->boss_count++];

    k->id = 128 + state->boss_count;  // Offset to avoid overlap with player, enemies, vendors

    rng_seed(&boss->boss_rng, rng_next(&world_rng));  // 🎲 Boss-specific RNG stream

    boss->active = true;
    boss->phase = 1;
    boss->specialCooldown = 0;
    boss->kaempfer_ptr = k;   // needed for BossAI

    Unit* u = &boss->unit;
    u->kaempfer_ptr = k;

    u->owns_kaempfer = true;  // ✅ memory cleanup stuff

    u->type = UNIT_TYPE_BOSS;
    u->sprite_sheet = sheet;
    u->state = UNIT_STATE_IDLE;
    u->anim_state = STATE_IDLE;
    u->direction = DOWN;

    // 🐙 Automatically detect oversized units based on name
    u->isOversized = (
        strcmp(k->name, "Kraken") == 0 ||
        strcmp(k->name, "Tentacle") == 0 ||
        strcmp(k->name, "Arm") == 0
    );

    for (int i = 0; i <= RIGHT; i++) {
        u->baseSpriteIndices[i] = 0;
    }

    u->current_frame = 0;
    u->frameToDraw = 0;

    u->anim_offset = rng_next(&world_rng) % 1000; // up to 1 second offset
    u->frameDuration = 250 + (rng_next(&boss->boss_rng) % 100);

    u->last_frame_time = g_frame_time.ticks + (rng_next(&boss->boss_rng) % 200);

    u->movement = calloc(1, sizeof(Movement));

    u->owns_movement = true; // ✅ ensures cleanup

    movement_init(u->movement, anchor_x, anchor_y, NULL, NULL);
    u->movement->mode = MOVE_MODE_AQUATIC; // 🌊
    u->movement->owner = u;

    u->movement->queued_dash = false;

    u->movement->logical_x = anchor_x;
    u->movement->logical_y = anchor_y;
    u->movement->render_x = pixel_x;
    u->movement->render_y = pixel_y;
    u->movement->target_x = pixel_x;
    u->movement->target_y = pixel_y;
}

void activate_kraken(GameState* state, int x, int y) {
    // Activate the Kraken boss at a central position
    activate_boss_unit(state, create_kraken_kaempfer(), boss_sheet, x + 1, y + 3);

    // Tentacle positions around the Kraken (adjust as needed)
    int tentacle_positions[8][2] = {
        {x - 1, y - 4}, {x + 5, y - 5}, {x + 3, y - 3}, {x - 2, y + 0},
        {x - 4, y - 2}, {x - 3, y + 2}, {x + 6, y - 1}, {x - 4, y + 1}
    };

    // Activate Tentacle_1 units
    for (int i = 0; i < 4; i++) {
        activate_boss_unit(state, create_tentacle_1_kaempfer(), tentacle_1_sheet,
                           tentacle_positions[i][0], tentacle_positions[i][1]);
    }

    // Activate Tentacle_2 units
    for (int i = 4; i < 8; i++) {
        activate_boss_unit(state, create_tentacle_2_kaempfer(), tentacle_2_sheet,
                           tentacle_positions[i][0], tentacle_positions[i][1]);
    }
}

Kaempfer* create_succubus_kaempfer(void) {
    Kaempfer* k = malloc(sizeof(Kaempfer));
    if (!k) return NULL;

    k->owns_self = true;

    //initialisiereKaempfer(k, strdup("Succubus"), 2, 5, 5, 8, ST_TRAUMA);
    //k->owns_name = true;
    initialisiereKaempfer(k, "Succubus", 2, 5, 5, 8, ST_TRAUMA);
    k->owns_name = false;

    k->level = 6;

    memset(k->personallyHostileTo, 0, sizeof(k->personallyHostileTo));

    k->species = SPECIES_MYSTIC;
    init_affiliation_matrix(k->affiliations, k->species);
    k->alignment = ALIGNMENT_CHAOTIC_EVIL;
    k->faction = FACTION_NEUTRAL;
    apply_alignment_bias(k->affiliations, k->alignment);
    init_zonen(k);

    // 🔥 Plasma resistance for mystical fire affinity
    k->plasmaResistance = 3;

    k->movementMode = MOVE_MODE_FLYING;
    apply_default_defense(k);

    k->baseAiDelay = 1;
    k->movementDelayFactor = 1;

    Waffe* weapon_copy = malloc(sizeof(Waffe));
    if (weapon_copy) {
        memcpy(weapon_copy, &waffen[1], sizeof(Waffe));  // "Fangs"
        k->currentWeaponPtr = weapon_copy;
        k->waehlteWaffe = *weapon_copy;
        k->owns_weapon = true;
    }

    for (int i = 0; i < MAX_RUESTUNGEN; i++) {
        k->ruestung_ptr[i] = NULL;
        k->owns_ruestung[i] = false;
    }

    k->monster_type = MONSTER_NONE;
    k->xp_reward = 200;
    k->gold = 666;

    k->isCaster = true;
    k->maxSpellLevel = 4;

    k->spells[0] = get_spell_definition(SPELL_BLAZE, 2);
    k->spells[1] = get_spell_definition(SPELL_BLAZE, 3);
    k->spells[2] = get_spell_definition(SPELL_BLAZE, 4);

    k->spellCooldowns[0] = 0;
    k->spellCooldowns[1] = 0;
    k->spellCooldowns[2] = 0;

    memset(k->sharedSpellCooldowns, 0, sizeof(k->sharedSpellCooldowns));

    return k;
}

void activate_succubus(GameState* state, int x, int y) {
    Kaempfer* k = create_succubus_kaempfer();
    if (!k) return;

    if (state->boss_count >= MAX_BOSSES) return;
    BossUnit* boss = &state->bosses[state->boss_count++];

    k->id = 138 + state->boss_count;
    k->position.x = x * TILE_SIZE;
    k->position.y = y * TILE_SIZE;

    boss->active = true;
    boss->phase = 1;
    boss->specialCooldown = 0;
    boss->kaempfer_ptr = k;

    Unit* u = &boss->unit;
    u->kaempfer_ptr = k;
    u->owns_kaempfer = true;
    u->type = UNIT_TYPE_VENDOR;  // ✅ Treat as vendor for dialog
    u->sprite_sheet = succubus_sheet;
    u->state = UNIT_STATE_IDLE;
    u->anim_state = STATE_IDLE;
    u->direction = DOWN;
    u->isOversized = true;

    // 🎞️ Setup 2-frame directional animation
    u->baseSpriteIndices[DOWN]  = 0;
    u->baseSpriteIndices[LEFT]  = 2;
    u->baseSpriteIndices[RIGHT] = 2;
    u->baseSpriteIndices[UP]    = 4;
    u->frameDuration = 400;
    u->current_frame = 0;
    u->frameToDraw = u->baseSpriteIndices[u->direction];

    u->last_frame_time = g_frame_time.ticks;
    u->anim_offset = rng_next(&world_rng) % 1000;

    u->movement = calloc(1, sizeof(Movement));

    movement_init(u->movement, x, y, NULL, NULL);
    u->movement->owner = u;
    u->movement->mode = MOVE_MODE_FLYING;

    u->movement->queued_dash = false;

    // ✅ Ensure tile collision works
    u->movement->logical_x = x;
    u->movement->logical_y = y;
    u->movement->render_x = x * TILE_SIZE;
    u->movement->render_y = y * TILE_SIZE;
    u->movement->target_x = u->movement->render_x;
    u->movement->target_y = u->movement->render_y;

    u->owns_movement = true;

    printf("💔 Succubus activated at (%d, %d)\n", x, y);
}


Kaempfer* create_shaia_kaempfer(void) {
    Kaempfer* k = malloc(sizeof(Kaempfer));
    if (!k) return NULL;

    k->owns_self = true;

    //initialisiereKaempfer(k, strdup("Shaia"), 2, 6, 6, 5, ST_TRAUMA);
    //k->owns_name = true;
    initialisiereKaempfer(k, "Shaia", 2, 6, 6, 5, ST_TRAUMA);
    k->owns_name = false;

    k->level = 5;

    memset(k->personallyHostileTo, 0, sizeof(k->personallyHostileTo));

    k->species = SPECIES_HUMAN;
    init_affiliation_matrix(k->affiliations, k->species);
    k->alignment = ALIGNMENT_CHAOTIC_GOOD;
    k->faction = FACTION_NEUTRAL;
    apply_alignment_bias(k->affiliations, k->alignment);
    init_zonen(k);

    // 🔥 Plasma resistance for mystical fire affinity
    k->plasmaResistance = 0;

    k->movementMode = MOVE_MODE_DEFAULT;
    apply_default_defense(k);

    k->baseAiDelay = 1;
    k->movementDelayFactor = 1;

    Waffe* weapon_copy = malloc(sizeof(Waffe));
    if (weapon_copy) {
        memcpy(weapon_copy, &waffen[2], sizeof(Waffe));  // "Katana"
        k->currentWeaponPtr = weapon_copy;
        k->waehlteWaffe = *weapon_copy;
        k->owns_weapon = true;
    }

    for (int i = 0; i < MAX_RUESTUNGEN; i++) {
        k->ruestung_ptr[i] = NULL;
        k->owns_ruestung[i] = false;
    }
    k->ruestungAnzahl = 0;   // make sure this is reset

    equip_manica(k);

    k->monster_type = MONSTER_NONE;
    k->xp_reward = 180;
    k->gold = 1000;

    k->isCaster = true;
    k->maxSpellLevel = 3;

    k->spells[0] = get_spell_definition(SPELL_FREEZE, 1);
    k->spells[1] = get_spell_definition(SPELL_FREEZE, 2);
    k->spells[2] = get_spell_definition(SPELL_FREEZE, 3);

    k->spellCooldowns[0] = 0;
    k->spellCooldowns[1] = 0;
    k->spellCooldowns[2] = 0;

    memset(k->sharedSpellCooldowns, 0, sizeof(k->sharedSpellCooldowns));

    return k;
}

void activate_shaia(GameState* state, int x, int y) {
    Kaempfer* k = create_shaia_kaempfer();
    if (!k) return;

    if (state->boss_count >= MAX_BOSSES) return;
    BossUnit* boss = &state->bosses[state->boss_count++];

    k->id = 138 + state->boss_count;
    k->position.x = x * TILE_SIZE;
    k->position.y = y * TILE_SIZE;

    boss->active = true;
    boss->phase = 1;
    boss->specialCooldown = 0;
    boss->kaempfer_ptr = k;

    Unit* u = &boss->unit;
    u->kaempfer_ptr = k;
    u->owns_kaempfer = true;
    u->type = UNIT_TYPE_VENDOR;  // ✅ Treat as vendor for dialog
    u->sprite_sheet = shaia_sheet;
    u->state = UNIT_STATE_IDLE;
    u->anim_state = STATE_IDLE;
    u->direction = DOWN;
    u->isOversized = false;

    // 🎞️ Setup 2-frame directional animation
    u->baseSpriteIndices[DOWN]  = 0;
    u->baseSpriteIndices[LEFT]  = 2;
    u->baseSpriteIndices[RIGHT] = 2;
    u->baseSpriteIndices[UP]    = 4;
    u->frameDuration = 400;
    u->current_frame = 0;
    u->frameToDraw = u->baseSpriteIndices[u->direction];

    u->last_frame_time = g_frame_time.ticks;
    u->anim_offset = rng_next(&world_rng) % 1000;

    u->movement = calloc(1, sizeof(Movement));

    movement_init(u->movement, x, y, NULL, NULL);
    u->movement->owner = u;
    u->movement->mode = MOVE_MODE_DEFAULT;

    u->movement->queued_dash = false;

    // ✅ Ensure tile collision works
    u->movement->logical_x = x;
    u->movement->logical_y = y;
    u->movement->render_x = x * TILE_SIZE;
    u->movement->render_y = y * TILE_SIZE;
    u->movement->target_x = u->movement->render_x;
    u->movement->target_y = u->movement->render_y;

    u->owns_movement = true;

    printf("💗 Shaia activated at (%d, %d)\n", x, y);
}


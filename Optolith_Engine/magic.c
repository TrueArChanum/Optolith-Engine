
//  magic.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "magic.h"
#include "game_state.h"
#include "math_utils.h"     // for world_rng
#include <stddef.h>  // for NULL
#include "effects.h"
#include "memguard.h"
//NOTE: for DUMMY spell
#include "log.h"

//TODO create Sprites for spell effects; delete logs & SDL

SpellEffectFn get_spell_effect(SpellType type) {
    switch (type) {
        case SPELL_BLAZE:  return cast_blaze;
        case SPELL_FREEZE: return cast_freeze;
        //case SPELL_BOLT: return cast_bolt;
        //case SPELL_HEAL: return cast_heal;
        // Add more cases as needed
        default: return NULL;
    }
}

// NOTE: central dispatcher for all spell definitions
Spell get_spell_definition(SpellType type, int level) {
    switch (type) {
        case SPELL_BLAZE:  return get_blaze_definition(level);
        case SPELL_FREEZE: return get_freeze_definition(level);
            // case SPELL_BOLT: return get_bolt_definition(level);
            // case SPELL_HEAL: return get_heal_definition(level);
        default: {
            Spell dummy = {0};
            dummy.type = SPELL_NONE;
            dummy.name = "???";
            dummy.level = 0;
            dummy.max_level = 0;
            return dummy;
        }
    }
}

Spell get_blaze_definition(int level) {
    Spell s = {0};
    s.type = SPELL_BLAZE;
    s.name = "Blaze";
    s.sprite_index = 164; // 🔥
    s.level = level;
    s.max_level = 4;
    s.has_dot = false;
    s.dot_duration = 8;
    s.damage_type = ST_PLASMA;
    s.friendly_fire = true;
    s.targets_empty_tiles = true;
    s.dice_type = (level == 4) ? 20 : 4;

    switch (level) {
        case 1: s.rangeMin = 1; s.rangeMax = 2; s.aoe_size = 0; break;
        case 2: s.rangeMin = 1; s.rangeMax = 2; s.aoe_size = 1; break;
        case 3: s.rangeMin = 2; s.rangeMax = 3; s.aoe_size = 2; break;
        case 4: s.rangeMin = 1; s.rangeMax = 3; s.aoe_size = 0; break;
    }

    return s;
}

Spell get_freeze_definition(int level) {
    Spell s = {0};
    s.type = SPELL_FREEZE;
    s.name = "Freeze";
    s.sprite_index = 165; // ❄️
    s.level = level;
    s.max_level = 4;
    s.has_dot = false;
    s.dot_duration = 0;
    s.damage_type = (Schadentyp)(rng_range(&world_rng, 3)); // Random solid damage type
    s.friendly_fire = false;
    s.targets_empty_tiles = false;
    s.dice_type = (level == 4) ? 12 : 6;

    switch (level) {
        case 1: s.rangeMin = 1; s.rangeMax = 2; s.aoe_size = 0; break;
        case 2: s.rangeMin = 1; s.rangeMax = 2; s.aoe_size = 1; break;
        case 3: s.rangeMin = 3; s.rangeMax = 4; s.aoe_size = 2; break;
        case 4: s.rangeMin = 3; s.rangeMax = 4; s.aoe_size = 0; break;
    }

    return s;
}

// NOTE: Manhattan distance check → cross shape.
static inline bool in_aoe_cross(int cx, int cy, int tx, int ty, int aoe_size) {
    return (abs(cx - tx) + abs(cy - ty)) <= aoe_size;
}

// 🔥 TODO: Idea: refactor Blaze to a "TILE targeting DoT" (8 seconds burn time) instead of "direct hit a target"?
bool cast_blaze(GameState* state, Kaempfer* caster, int level, int tx, int ty) {
    Spell blaze = get_blaze_definition(level);
    bool hit = false;

    // 🔍 Check range from caster to target tile
    int cx = caster->position.x / TILE_SIZE;
    int cy = caster->position.y / TILE_SIZE;
    int dist = abs(tx - cx) + abs(ty - cy);

    if (dist < blaze.rangeMin || dist > blaze.rangeMax) {
        return false;
    }

    // 🔥 Hit player
    Unit* player_unit = &state->player_unit;
    Kaempfer* player = state->player;

    if (!player->istTot && player_unit && player_unit->movement && !is_poisoned_ptr(player_unit->movement)) {

        int px = player_unit->movement->logical_x;
        int py = player_unit->movement->logical_y;

        if (in_aoe_cross(px, py, tx, ty, blaze.aoe_size)) {
            uint8_t roll = rng_range(&caster->rng, blaze.dice_type) + 1;

            AttackResult res = fuehreAngriffMitErgebnis(caster, player, false, TZ_BRUST, roll,
                                                        blaze.damage_type, blaze.dice_type, 1);

            log_message(res.statusText);

            if (!res.getroffen) {
                player_unit->flash_timer = 6;
                push_flash(player_unit->movement->render_x, player_unit->movement->render_y, "miss!", 10);
            } else {
                checkBesiegt(player, true);
                player_unit->flash_timer = res.critical ? 14 : 6;
                push_flash(player_unit->movement->render_x, player_unit->movement->render_y,
                           res.critical ? "!!!" : "*", res.critical ? 14 : 6);
                hit = true;
            }
        }
    }

    // 🔥 Hit normal enemies
    for (uint8_t i = 0; i < state->enemy_count; i++) {
        Kaempfer* enemy = &state->enemies[i];
        Unit* unit = &state->enemy_units[i];
        if (enemy->istTot || !unit->movement || is_poisoned_ptr(unit->movement)) continue;

        int ex = unit->movement->logical_x;
        int ey = unit->movement->logical_y;

        if (in_aoe_cross(ex, ey, tx, ty, blaze.aoe_size)) {
            uint8_t roll = rng_range(&caster->rng, blaze.dice_type) + 1;

            AttackResult res = fuehreAngriffMitErgebnis(caster, enemy, false, TZ_BRUST, roll,
                                                        blaze.damage_type, blaze.dice_type, 1);

            log_message(res.statusText);

            if (!res.getroffen) {
                unit->flash_timer = 6;
                push_flash(unit->movement->render_x, unit->movement->render_y, "miss!", 10);
                continue;
            }

            checkBesiegt(enemy, true);
            unit->flash_timer = res.critical ? 14 : 6;
            push_flash(unit->movement->render_x, unit->movement->render_y,
                       res.critical ? "!!!" : "*", res.critical ? 14 : 6);
            hit = true;
        }
    }

    // 🐙 Hit bosses
    for (uint8_t i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];
        if (!boss->active || !boss->unit.movement || !boss->kaempfer_ptr || boss->kaempfer_ptr->istTot || is_poisoned_ptr(boss->unit.movement)) continue;

        int bx = boss->unit.movement->logical_x;
        int by = boss->unit.movement->logical_y;

        if (in_aoe_cross(bx, by, tx, ty, blaze.aoe_size)) {
            uint8_t roll = rng_range(&caster->rng, blaze.dice_type) + 1;

            AttackResult res = fuehreAngriffMitErgebnis(caster, boss->kaempfer_ptr, false, TZ_BRUST, roll,
                                                        blaze.damage_type, blaze.dice_type, 1);

            log_message(res.statusText);

            if (!res.getroffen) {
                boss->unit.flash_timer = 6;
                push_flash(boss->unit.movement->render_x, boss->unit.movement->render_y, "miss!", 10);
                continue;
            }

            checkBesiegt(boss->kaempfer_ptr, true);
            boss->unit.flash_timer = res.critical ? 14 : 6;
            push_flash(boss->unit.movement->render_x, boss->unit.movement->render_y,
                       res.critical ? "!!!" : "*", res.critical ? 14 : 6);
            hit = true;
        }
    }

    // 🛍️ Hit vendors
    for (uint8_t i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (!npc->active || npc->type != INTERACTABLE_VENDOR) continue;

        Kaempfer* vendor = &npc->npc;
        Unit* unit = &npc->unit;
        if (!unit->movement || vendor->istTot || is_poisoned_ptr(unit->movement)) continue;

        int vx = unit->movement->logical_x;
        int vy = unit->movement->logical_y;

        if (in_aoe_cross(vx, vy, tx, ty, blaze.aoe_size)) {
            uint8_t roll = rng_range(&caster->rng, blaze.dice_type) + 1;

            AttackResult res = fuehreAngriffMitErgebnis(caster, vendor, false, TZ_BRUST, roll,
                                                        blaze.damage_type, blaze.dice_type, 1);

            log_message(res.statusText);

            if (!res.getroffen) {
                unit->flash_timer = 6;
                push_flash(unit->movement->render_x, unit->movement->render_y, "miss!", 10);
                continue;
            }

            checkBesiegt(vendor, true);
            unit->flash_timer = res.critical ? 14 : 6;
            push_flash(unit->movement->render_x, unit->movement->render_y,
                       res.critical ? "!!!" : "*", res.critical ? 14 : 6);
            hit = true;
        }
    }

    // 💥 Visual impact + cooldown
    flash_magic_impact_blaze(tx, ty, blaze.aoe_size, 32);

    caster->attackCooldown = get_attack_cooldown_duration(caster->Geschwindigkeit);

    if (!hit) {
        return false;
    } else {
        play_sound_near_player(state, tx * TILE_SIZE, ty * TILE_SIZE, "magic_blaze");
        return true;
    }
}

bool cast_freeze(GameState* state, Kaempfer* caster, int level, int tx, int ty) {
    Spell freeze = get_freeze_definition(level);
    bool hit = false;

    // ❄️ Check range from caster
    int cx = caster->position.x / TILE_SIZE;
    int cy = caster->position.y / TILE_SIZE;
    int dist = abs(tx - cx) + abs(ty - cy);

    if (dist < freeze.rangeMin || dist > freeze.rangeMax) {
        return false;
    }

    // ❄️ Hit player
    Unit* player_unit = &state->player_unit;
    Kaempfer* player = state->player;

    if (!player->istTot && player_unit && player_unit->movement && !is_poisoned_ptr(player_unit->movement)) {
        int px = player_unit->movement->logical_x;
        int py = player_unit->movement->logical_y;

        if (in_aoe_cross(px, py, tx, ty, freeze.aoe_size)) {
            uint8_t roll = rng_range(&caster->rng, freeze.dice_type) + 1;
            Schadentyp random_type = (Schadentyp)(rng_range(&caster->rng, 3));  // ❄️ Freeze is chaotic: each target gets a random solid damage type

            AttackResult res = fuehreAngriffMitErgebnis(caster, player, false, TZ_BRUST, roll,
                                                        random_type, freeze.dice_type, 6);

            log_message(res.statusText);

            if (!res.getroffen) {
                player_unit->flash_timer = 6;
                push_flash(player_unit->movement->render_x, player_unit->movement->render_y, "miss!", 10);
            } else {
                checkBesiegt(player, true);
                player_unit->flash_timer = res.critical ? 14 : 6;
                push_flash(player_unit->movement->render_x, player_unit->movement->render_y,
                           res.critical ? "!!!" : "*", res.critical ? 14 : 6);
                hit = true;
            }
        }
    }

    // 🧊 Hit normal enemies
    for (uint8_t i = 0; i < state->enemy_count; i++) {
        Kaempfer* enemy = &state->enemies[i];
        Unit* unit = &state->enemy_units[i];

        if (enemy->istTot || !unit->movement || is_poisoned_ptr(unit->movement)) continue;

        int ex = unit->movement->logical_x;
        int ey = unit->movement->logical_y;

        if (in_aoe_cross(ex, ey, tx, ty, freeze.aoe_size)) {
            uint8_t roll = rng_range(&caster->rng, freeze.dice_type) + 1;
            Schadentyp random_type = (Schadentyp)(rng_range(&caster->rng, 3));

            AttackResult res = fuehreAngriffMitErgebnis(caster, enemy, false, TZ_BRUST, roll,
                                                        random_type, freeze.dice_type, 6);

            log_message(res.statusText);

            if (!res.getroffen) {
                unit->flash_timer = 6;
                push_flash(unit->movement->render_x, unit->movement->render_y, "miss!", 10);
                continue;
            }

            checkBesiegt(enemy, true);
            unit->flash_timer = res.critical ? 14 : 6;
            push_flash(unit->movement->render_x, unit->movement->render_y,
                       res.critical ? "!!!" : "*", res.critical ? 14 : 6);
            hit = true;
        }
    }

    // 🧊 Hit bosses
    for (uint8_t i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];

        if (!boss->active || !boss->unit.movement || !boss->kaempfer_ptr || boss->kaempfer_ptr->istTot || is_poisoned_ptr(boss->unit.movement)) continue;

        int bx = boss->unit.movement->logical_x;
        int by = boss->unit.movement->logical_y;

        if (in_aoe_cross(bx, by, tx, ty, freeze.aoe_size)) {
            uint8_t roll = rng_range(&caster->rng, freeze.dice_type) + 1;
            Schadentyp random_type = (Schadentyp)(rng_range(&caster->rng, 3));

            AttackResult res = fuehreAngriffMitErgebnis(caster, boss->kaempfer_ptr, false, TZ_BRUST, roll,
                                                        random_type, freeze.dice_type, 6);

            log_message(res.statusText);

            if (!res.getroffen) {
                boss->unit.flash_timer = 6;
                push_flash(boss->unit.movement->render_x, boss->unit.movement->render_y, "miss!", 10);
                continue;
            }

            checkBesiegt(boss->kaempfer_ptr, true);
            boss->unit.flash_timer = res.critical ? 14 : 6;
            push_flash(boss->unit.movement->render_x, boss->unit.movement->render_y,
                       res.critical ? "!!!" : "*", res.critical ? 14 : 6);
            hit = true;
        }
    }

    // 🧊 Hit vendors
    for (uint8_t i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (!npc->active || npc->type != INTERACTABLE_VENDOR) continue;

        Kaempfer* vendor = &npc->npc;
        Unit* unit = &npc->unit;

        if (!unit->movement || vendor->istTot || is_poisoned_ptr(unit->movement)) continue;

        int vx = unit->movement->logical_x;
        int vy = unit->movement->logical_y;

        if (in_aoe_cross(vx, vy, tx, ty, freeze.aoe_size)) {
            uint8_t roll = rng_range(&caster->rng, freeze.dice_type) + 1;

            AttackResult res = fuehreAngriffMitErgebnis(caster, vendor, false, TZ_BRUST, roll,
                                                        freeze.damage_type, freeze.dice_type, 6);

            log_message(res.statusText);

            if (!res.getroffen) {
                unit->flash_timer = 6;
                push_flash(unit->movement->render_x, unit->movement->render_y, "miss!", 10);
                continue;
            }

            checkBesiegt(vendor, true);
            unit->flash_timer = res.critical ? 14 : 6;
            push_flash(unit->movement->render_x, unit->movement->render_y,
                       res.critical ? "!!!" : "*", res.critical ? 14 : 6);
            hit = true;
        }
    }

    // 🧊 Visual impact + cooldown
    flash_magic_impact_freeze(tx, ty, freeze.aoe_size, 32);  // 32 frames ≈ 500 ms
    caster->attackCooldown = get_attack_cooldown_duration(caster->Geschwindigkeit);

    if (!hit) {
        return false;
    } else {
        play_sound_near_player(state, tx * TILE_SIZE, ty * TILE_SIZE, "magic_freeze");
        return true;
    }
}

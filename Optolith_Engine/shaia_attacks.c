
//  shaia_attacks.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shaia_attacks.h"
#include "shaia_rules.h"
#include "shaia_game.h"
#include "shaia_attack_data.h" // for shield charge

// NOTE: TODO Shaia is attack‑frame–driven, skeleton is animation‑driven for lifetime.

const float SHAIA_ATTACK_FRAME_TIME = 1.0f / 60.0f;  // 60 FPS logic

// Internal helpers
static uint8_t attack_total_frames(const ShaiaAttackData* atk) {
    return atk->startup + atk->active + atk->recovery;
}

static bool frame_in_range(uint8_t f, uint8_t start, uint8_t end) {
    return (f >= start && f <= end);
}
// Flip hitbox around character center (sprite is centered in 256x256 sheet).
static inline float mirror_x(float x, float w, float pivot, bool facing_right) {
    if (facing_right) {
        return x;
    }
    return -(x + w) + 2.0f * pivot;
}
// Convert attack box (facing right) to world‑relative Rect for Entity
static void apply_box_to_entity_hitbox(Entity* e,
                                       const ShaiaAttackBox* box) {

    if (!box || box->w == 0 || box->h == 0) {
        e->hitbox_rel = (Rect){0,0,0,0};
        return;
    }

    float pivot = e->position.width * 0.5f;

    float x = mirror_x((float)box->x, (float)box->w, pivot, e->facing_right);
    float y = (float)box->y;

    e->hitbox_rel.x      = x;
    e->hitbox_rel.y      = y;
    e->hitbox_rel.width  = (float)box->w;
    e->hitbox_rel.height = (float)box->h;
}

static void apply_box_to_entity_hurtboxes(
    Entity* e,
    const ShaiaAttackBox* upper,
    const ShaiaAttackBox* lower) {

    float pivot = e->position.width * 0.5f;

    // UPPER
    if (!upper || upper->w == 0 || upper->h == 0) {
        e->hurtbox_upper_rel = (Rect){0,0,0,0};
    } else {
        float x = mirror_x(upper->x, upper->w, pivot, e->facing_right);
        float y = upper->y;
        e->hurtbox_upper_rel = (Rect){x, y, upper->w, upper->h};
    }

    // LOWER
    if (!lower || lower->w == 0 || lower->h == 0) {
        e->hurtbox_lower_rel = (Rect){0,0,0,0};
    } else {
        float x = mirror_x(lower->x, lower->w, pivot, e->facing_right);
        float y = lower->y;
        e->hurtbox_lower_rel = (Rect){x, y, lower->w, lower->h};
    }
}

// Public API
bool shaia_start_attack(struct Entity* e, const ShaiaAttackData* atk) {

    if (!e || !atk) return false;

    // CANCEL WINDOW CHECK
    if (e->current_attack) {
        const ShaiaAttackData* cur = e->current_attack;
        uint8_t f = e->attack_frame;

        bool can_cancel = frame_in_range(f, cur->cancel_start, cur->cancel_end);
        if (!can_cancel)
            return false;
    }

    // 🆕 ATTACK STARTS HERE
    e->current_attack     = atk;
    e->attack_frame       = 0;
    e->attack_frame_timer = 0.0f;

    // ⭐ SPECIAL CASE: Shield Charge should NOT switch to STATE_ATTACK
    if (atk == &SHAIA_ATTACK_SHIELD_CHARGE) {
        // Keep STATE_GUARD_DASH
    } else {
        e->state = STATE_ATTACK;
    }

    e->state_timer = 0.0f;

    // Multi-hit tracking
    e->attack_instance_id++;
    e->attack_hit_count = 0;

    // Reset hitbox
    e->hitbox_rel.width  = 0.0f;
    e->hitbox_rel.height = 0.0f;

    memset(e->movement_applied, 0, sizeof(e->movement_applied));

    return true;
}

bool shaia_has_attack(const struct Entity* e) {

    return e && e->current_attack != NULL;
}


// TODO CHANGE the animation‑driven Attack of the Skeleton to a "attack‑frame‑driven"
void shaia_update_attack(struct ShaiaGame* game, struct Entity* e, float dt) {

    if (!e || !e->current_attack) return;

    const ShaiaAttackData* atk = e->current_attack;

    if (e->hitstop_timer > 0.0f)
        return;

    // FRAME ADVANCE (only meaningful for Shaia/clone)
    e->attack_frame_timer += dt;
    while (e->attack_frame_timer >= SHAIA_ATTACK_FRAME_TIME) {
        e->attack_frame_timer -= SHAIA_ATTACK_FRAME_TIME;
        e->attack_frame++;
    }

    uint8_t total = attack_total_frames(atk);

    // 🔁 Choose frame index for attack data
    uint8_t f;

    if (e->type == ENTITY_SKELETON) {
        // Skeleton: drive attack data by animation frame
        uint8_t max_idx = (total > 0) ? (total - 1) : 0;
        f = (uint8_t)(e->anim_frame > max_idx ? max_idx : e->anim_frame);
    } else {
        // Shaia + clone: original behavior
        f = e->attack_frame;
    }

    // ATTACK FINISHED (Shaia/clone only)
    if (e->type != ENTITY_SKELETON && f >= total) {
        e->current_attack     = NULL;
        e->attack_frame       = 0;
        e->attack_frame_timer = 0.0f;

        if (e->state == STATE_ATTACK)
            e->state = e->grounded ? STATE_IDLE_SHAIA : STATE_FALL;

        e->hitbox_rel.width  = 0;
        e->hitbox_rel.height = 0;

        e->hurtbox_upper_rel = e->base_hurtbox_upper_rel;
        e->hurtbox_lower_rel = e->base_hurtbox_lower_rel;

        e->attack_hit_count = 0;
        return;
    }

    // For skeleton: lifetime is handled by update_animation (anim_finished),
    // but we still use f for hitboxes/hurtboxes/movement.

    // INVINCIBILITY
    bool invincible = frame_in_range(f, atk->invincible_start, atk->invincible_end);

    if (invincible) {
        e->invulnerable = true;

        e->hurtbox_upper_rel.width  = 0;
        e->hurtbox_upper_rel.height = 0;

        e->hurtbox_lower_rel.width  = 0;
        e->hurtbox_lower_rel.height = 0;
    }
    else {
        e->invulnerable = false;

        if (atk->hurtboxes_upper && atk->hurtboxes_lower) {
            const ShaiaAttackBox* up = &atk->hurtboxes_upper[f];
            const ShaiaAttackBox* lo = &atk->hurtboxes_lower[f];

            apply_box_to_entity_hurtboxes(e, up, lo);
        } else {
            e->hurtbox_upper_rel = e->base_hurtbox_upper_rel;
            e->hurtbox_lower_rel = e->base_hurtbox_lower_rel;
        }
    }

    // ACTIVE HITBOX
    bool active_phase = (f >= atk->startup) && (f < atk->startup + atk->active);

    if (active_phase && atk->hitboxes) {
        const ShaiaAttackBox* box = &atk->hitboxes[f];
        apply_box_to_entity_hitbox(e, box);
    } else {
        e->hitbox_rel.width  = 0;
        e->hitbox_rel.height = 0;
    }

    // EVENTS
    for (uint8_t i = 0; i < atk->num_events; ++i)
        if (atk->events[i].frame == f)
            atk->events[i].callback(game, e);

    // MOVEMENT — FIXED: apply only once per attack-frame
    for (uint8_t i = 0; i < atk->num_movement; ++i)
    {
        uint8_t mf = atk->movement[i].frame;

        // Fire movement only once per frame
        if (mf == f && !e->movement_applied[mf]) {
            e->movement_applied[mf] = true;

            float dir = e->facing_right ? 1.0f : -1.0f;
            e->vx += atk->movement[i].vel_x * dir;
            e->vy += atk->movement[i].vel_y;
        }
    }
}

/* NOTE: unused
static const char* hitzone_name(ShaiaHitZone z) {
    return ShaiaZoneNames[z];
}

static void debug_print_zone_hit(ShaiaHitZone z) {
    printf("[HIT] HitZone: %s (%d)\n", hitzone_name(z), z);
}*/

// Death message helper stuff
typedef enum {
    DEATH_NONE,
    DEATH_VITAL,
    DEATH_CUMULATIVE
} ShaiaDeathType;

static ShaiaDeathType detect_death_type(const Entity* e, ShaiaHitZone* vitalZoneOut) {
    // Vital zone check
    for (uint8_t i = 0; i < Z_COUNT; ++i) {
        ShaiaCondition c = e->zoneCondition[i];

        if ((i == Z_SKULL   && c >= C_MORTAL_WOUND) ||
            (i == Z_NECK    && c >= C_MORTAL_WOUND) ||
            (i == Z_CHEST   && c >= C_MORTAL_WOUND) ||
            (i == Z_ABDOMEN && c >= C_FATAL_WOUND))
        {
            *vitalZoneOut = (ShaiaHitZone)i;
            return DEATH_VITAL;
        }
    }

    // Cumulative trauma
    uint8_t severeHits = 0;
    for (uint8_t i = 0; i < Z_COUNT; ++i)
        if (e->zoneCondition[i] >= C_WOUND)
            severeHits++;

    if (severeHits >= e->constitution)
        return DEATH_CUMULATIVE;

    return DEATH_NONE;
}

static void shaia_handle_entity_death(Entity* victim, Entity* attacker, ShaiaHitZone rolled_zone) {

    victim->state = STATE_DEATH;
    victim->dead  = true;

    // Stop all movement
    victim->vx = 0;
    victim->vy = 0;

    // Stop all stun/stop effects
    victim->hitstun_light_timer = 0;
    victim->hitstop_timer       = 0;

    // 💥 CANCEL ALL ATTACK DATA IMMEDIATELY to prevent: lingering hitbox
    victim->current_attack      = NULL;
    victim->attack_frame        = 0;
    victim->attack_frame_timer  = 0;
    victim->attack_hit_count    = 0;
    victim->attack_instance_id++; // invalidate old attack

    victim->hitbox_rel          = (Rect){0,0,0,0};
    victim->hurtbox_upper_rel   = victim->base_hurtbox_upper_rel;
    victim->hurtbox_lower_rel   = victim->base_hurtbox_lower_rel;

    // Only freeze if the PLAYER died
    if (victim->is_player) {
        victim->death_freeze_timer = 1.0f;
        attacker->death_freeze_timer = 1.0f;
    }

    // 🪦 Cause of Death
    ShaiaHitZone vitalZone = rolled_zone;
    ShaiaDeathType dtype = detect_death_type(victim, &vitalZone);

    // Safety: if checkDefeated() says dead, but no vital kill detected,
    // treat as cumulative trauma.
    if (dtype == DEATH_NONE) {
        dtype = DEATH_CUMULATIVE;
    }

    char causeText[256];

    if (dtype == DEATH_VITAL) {
        snprintf(causeText, sizeof(causeText),
                 "Mortal wound to the %s (%s)",
                 ShaiaZoneNames[vitalZone],
                 ShaiaConditionNames[victim->zoneCondition[vitalZone]]);
    }
    else { // CUMULATIVE
        snprintf(causeText, sizeof(causeText),
                 "Systemic collapse from multiple severe wounds\n"
                 "Final blow: %s — %s (%s)",
                 ShaiaZoneNames[rolled_zone],
                 ShaiaEffectNames[victim->zoneEffect[rolled_zone]],
                 ShaiaConditionNames[victim->zoneCondition[rolled_zone]]);
    }

    printf("⚰️  %s has fallen! Cause: %s\n",
           get_entity_name(victim),
           causeText);

}

void shaia_apply_attack_hit(
    ShaiaGame* game,
    Entity* attacker,
    Entity* victim,
    HurtZone coarse_zone) {

    (void)game;

    if (!attacker || !victim) return;
    if (!attacker->current_attack) return;

    const ShaiaAttackData* atk = attacker->current_attack;

    // 🔒 Single-hit-per-victim-per-attack
    if (victim->last_hit_attacker == attacker &&
        victim->last_hit_attack_id == attacker->attack_instance_id)
    {
        // This victim was already hit by this specific attack instance
        return;
    }

    // Determine hit zone
    ShaiaHitZone rolled_zone = roll_zone_for_coarse(coarse_zone);
    //debug_print_zone_hit(rolled_zone);

    // Choose damage animation
    if (victim->state == STATE_GUARD_CROUCH ||
        victim->state == STATE_CROUCH ||
        victim->state == STATE_CROUCH_TO_IDLE)
    {
        victim->damage_anim = &victim->anims->damage_crouch;
    }
    else if (coarse_zone == HURT_UPPER)
    {
        victim->damage_anim = &victim->anims->damage_head;
    }
    else
    {
        victim->damage_anim = &victim->anims->damage_body;
    }

    // Core combat: roll hit + wounds
    uint8_t d20 = (uint8_t)(rng_range(&attacker->rng, 20) + 1);

    ShaiaAttackResult combat = performAttackWithResult(
        attacker,
        victim,
        false,              // aimed
        rolled_zone,
        d20,                // hitRoll
        attacker->damageType,
        attacker->currentWeaponPtr ? attacker->currentWeaponPtr->diceType  : 1,
        attacker->currentWeaponPtr ? attacker->currentWeaponPtr->bonusDamage : 0
    );

    printf("%s\n", combat.statusText);

    // No hit → exit early
    if (!combat.hit) {
        return;
    }

    // 🛡️ Shield Charge impact: end dash + restore main weapon
    if (attacker->state == STATE_GUARD_DASH) {

        attacker->state = STATE_BREAK;
        attacker->vx    = 0.0f;

        // ⭐ Hard-restore to Shaia's main weapon
        // selectedWeapon is the "real" equipped weapon
        attacker->currentWeaponPtr = &attacker->selectedWeapon;
        attacker->damageType       = attacker->selectedWeapon.type;
    }

    // Activate enemy HUD for 4 seconds
    victim->show_enemy_hud = true;
    victim->enemy_hud_timer = 4.0f;   // seconds

    // Mark victim as hit by this attack instance
    victim->last_hit_attacker = attacker;
    victim->last_hit_attack_id = attacker->attack_instance_id;

    // Knockback
    float dir = attacker->facing_right ? 1.0f : -1.0f;

    // diminishing knockback per additional victim
    int n = attacker->attack_hit_count;   // 0 for first, 1 for second, etc.
    float knock_scale = 1.0f;
    for (int i = 0; i < n; ++i)
        knock_scale *= 0.5f;  // 1.0, 0.5, 0.25, ...

    victim->vx = dir * atk->knockback_x * knock_scale;
    victim->vy = atk->knockback_y * knock_scale;

    // After a successful hit, increment hit count
    attacker->attack_hit_count++;

    // Hitstop
    float hitstop_sec = atk->hitstop * SHAIA_ATTACK_FRAME_TIME;
    attacker->hitstop_timer = hitstop_sec;
    victim->hitstop_timer   = hitstop_sec;

    // Hitstun selection based on wound severity
    ShaiaCondition cond = combat.condition;
    float hitstun_sec = atk->hitstun * SHAIA_ATTACK_FRAME_TIME;

    if (cond == C_GRAVE_WOUND)
    {
        // Treat grave wound as a longer light hitstun
        victim->state = STATE_HITSTUN_LIGHT;
        victim->hitstun_light_timer = hitstun_sec * 1.5f;
    }
    else if (cond == C_MORTAL_WOUND || cond == C_FATAL_WOUND)
    {
        // Heavy hitstun sequence
        int dir_x = attacker->facing_right ? 1 : -1;
        start_heavy_hitstun(victim, dir_x);
    }
    else
    {
        // Light hitstun
        victim->state = STATE_HITSTUN_LIGHT;
        victim->hitstun_light_timer = hitstun_sec;
    }

    // 🪦 Death check
    checkDefeated(victim, false);

    if (victim->dead) {
        shaia_handle_entity_death(victim, attacker, rolled_zone);
        return;
    }

    // Unconscious but alive → NO death handler
    if (victim->unconscious) {
        // KO / stun logic already set by checkDefeated (STATE_HITSTUN, timers, etc.)
        return;
    }
}

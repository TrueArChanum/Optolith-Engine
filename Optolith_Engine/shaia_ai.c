
//  shaia_ai.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shaia_ai.h"
#include "frame_time.h"
#include "shaia_attack_data.h"
#include <stdlib.h>

static float rand_range(float a, float b) {
    return a + (float)rand() / (float)RAND_MAX * (b - a);
}

// NOTE: called via "ai_update" in update_states every frame

// 👻
void ai_shadow_clone(Entity* e) {

    if (!e->grounded)
        return;

    // 🛑 Do NOT run AI if stunned or unconscious
    if (e->state == STATE_HITSTUN || e->unconscious) {
        e->vx = 0;   // no movement
        return;
    }

    // If currently attacking, do NOT override state or movement
    if (shaia_has_attack(e) || e->state == STATE_ATTACK) {
        return;
    }

    // 1) AI RANDOM ATTACK
    if (e->ai_attack_cooldown > 0.0f) {
        e->ai_attack_cooldown -= g_frame_time.delta_s;
    } else {
        if ((rand() % 100) < 5) {

            shaia_start_attack(e, &SHAIA_ATTACK_SWORD_LIGHT);

            e->state = STATE_ATTACK;
            e->vx = 0;

            e->ai_attack_cooldown = rand_range(2.0f, 4.0f);
            return;
        }
    }

    // 2) BASIC WANDERING AI (only if NOT attacking)
    if (e->state_timer <= 0.0f) {
        e->state_timer = rand_range(1.0f, 3.0f);

        if (rand() % 2 == 0) {
            e->facing_right = true;
            e->vx = 120.0f;
            e->state = STATE_WALK;
        } else {
            e->facing_right = false;
            e->vx = -120.0f;
            e->state = STATE_WALK;
        }
    }

    if (e->vx > 0 && e->wall_touch_right) {
        e->facing_right = false;
        e->vx = -120.0f;
    }
    else if (e->vx < 0 && e->wall_touch_left) {
        e->facing_right = true;
        e->vx = 120.0f;
    }
}

// 💀
void ai_skeleton(Entity* e) {

    if (!e->grounded)
        return;

    // Do not override hitstun or unconscious states
    if (e->state == STATE_HITSTUN ||
        e->state == STATE_HITSTUN_LIGHT ||
        e->state == STATE_HITSTUN_HEAVY ||
        e->unconscious)
    {
        e->vx = 0;
        return;
    }

    // NEVER override attack state
    if (e->state == STATE_ATTACK)
        return;

    // Random attack
    if (e->ai_attack_cooldown > 0.0f) {
        e->ai_attack_cooldown -= g_frame_time.delta_s;
    } else {
        if ((rand() % 100) < 4) {
            shaia_start_attack(e, &SKELETON_ATTACK_SWORD_LIGHT);
            e->state = STATE_ATTACK;
            e->vx = 0;
            e->ai_attack_cooldown = rand_range(1.5f, 3.0f);
            return;
        }
    }

    // Wandering movement
    if (e->state_timer <= 0.0f) {
        e->state_timer = rand_range(1.0f, 2.5f);

        if (rand() % 2 == 0) {
            e->facing_right = true;
            e->vx = 80.0f;
            e->state = STATE_WALK;
        } else {
            e->facing_right = false;
            e->vx = -80.0f;
            e->state = STATE_WALK;
        }
    }

    // Wall avoidance
    if (e->vx > 0 && e->wall_touch_right) {
        e->facing_right = false;
        e->vx = -80.0f;
    }
    else if (e->vx < 0 && e->wall_touch_left) {
        e->facing_right = true;
        e->vx = 80.0f;
    }
}


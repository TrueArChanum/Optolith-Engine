
//  shaia_attacks.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef struct Entity Entity;
typedef struct ShaiaGame ShaiaGame;

typedef enum HurtZone {
    HURT_UPPER,
    HURT_LOWER
} HurtZone;

// One box per frame, relative to the entity origin (facing right)
typedef struct {
    int16_t x, y;
    uint16_t w, h;
} ShaiaAttackBox;

// Event fired on a specific frame
typedef struct {
    uint8_t frame;
    void (*callback)(struct ShaiaGame* game, struct Entity* e);
} ShaiaAttackEvent;

// Movement impulse applied on a specific frame
typedef struct {
    uint8_t frame;
    float vel_x;
    float vel_y;
} ShaiaAttackMovement;

// Core attack data (frame‑based, like your prototype)
typedef struct ShaiaAttackData {
    const char* name;

    uint8_t startup;
    uint8_t active;
    uint8_t recovery;

    // Cancel window (frames in this attack)
    uint8_t cancel_start;
    uint8_t cancel_end;

    // Hitstop frames applied on hit (converted to seconds)
    uint8_t hitstop;

    // Invincibility window (ignore hurtboxes)
    uint8_t invincible_start;
    uint8_t invincible_end;

    // Per‑frame hitboxes (total = startup + active + recovery)
    const ShaiaAttackBox* hitboxes;

    // Per‑frame hurtboxes (optional, same total length)
    const ShaiaAttackBox* hurtboxes_upper;
    const ShaiaAttackBox* hurtboxes_lower;

    // Events
    const ShaiaAttackEvent* events;
    uint8_t num_events;

    // Movement
    const ShaiaAttackMovement* movement;
    uint8_t num_movement;

    // Knockback
    float knockback_x;
    float knockback_y;

    // Hitstun / blockstun in frames
    uint8_t hitstun;
    uint8_t blockstun;
} ShaiaAttackData;

// Public API

// Call once per attack start (e.g. from input/state logic)
bool shaia_start_attack(struct Entity* e, const ShaiaAttackData* atk);

// Call every frame for entities that can attack
void shaia_update_attack(struct ShaiaGame* game, struct Entity* e, float dt);

// Helper: returns true if entity currently has an active attack
bool shaia_has_attack(const struct Entity* e);

// Called from your combat collision when a hit occurs
void shaia_apply_attack_hit(
    ShaiaGame* game,
    Entity* attacker,
    Entity* victim,
    HurtZone coarse_zone
);

// Global frame time used by the attack system (e.g. 1/60).
extern const float SHAIA_ATTACK_FRAME_TIME;



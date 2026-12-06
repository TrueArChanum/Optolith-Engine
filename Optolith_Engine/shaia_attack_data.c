
//  shaia_attack_data.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shaia_attacks.h"

// HITBOXES (per frame)

/* NOTE: e.g.
 * { 4, 4, 52, 87 }
 *
 * represent a Rect, and the meaning is:
 *
 * Index	Field	Meaning
 * 0	x	Horizontal offset from the entity’s origin (top‑left of collision box)
 * 1	y	Vertical offset from the entity’s origin
 * 2	w	Width of the hurtbox
 * 3	h	Height of the hurtbox
 *
 * Why there are 10 rows:
 * startup = 3
 * active  = 3
 * recovery = 4
 * attack system indexes hurtboxes by attack frame number:
 * const ShaiaAttackBox* hb = &atk->hurtboxes[f];
 * == 10 entries!
 */

// 3 startup, 3 active, 4 recovery = 10 frames total
// 💗
static const ShaiaAttackBox shaia_sword_light_hitboxes[] = {
    // startup (3 frames)
    {0,0,0,0},
    {0,0,0,0},
    {0,0,0,0},
    // active (3 frames)
    {60,  0, 40, 20},
    {60, 40, 15, 30},
    {60, 80, 99, 20},
    // recovery (4 frames)
    {0,0,0,0},
    {0,0,0,0},
    {0,0,0,0},
    {0,0,0,0},
};
// 💀 TODO seems to be delayed still...
static const ShaiaAttackBox skeleton_sword_light_hitboxes[] = {
    // startup (3 frames)
    {50,60,10,20},
    {50,50,20,20},
    {60,40,40,20},
    // active (3 frames)
    {70, 40, 60, 20},
    {70, 40, 66, 20},
    {70, 40, 30, 20},
    // recovery (4 frames)
    {0,0,0,0},
    {0,0,0,0},
    {0,0,0,0},
    {0,0,0,0},
};

// Hurtboxes
// 💗
static const ShaiaAttackBox shaia_sword_light_hurtboxes_upper[] = {
    {0,0,60,48}, {0,0,60,48}, {0,0,60,48},              // startup (3 frames)
    {0,0,60,48}, {0,0,60,48}, {0,0,60,48},              // active (3 frames)
    {0,0,60,48}, {0,0,60,48}, {0,0,60,48}, {0,0,60,48}, // recovery (4 frames)
};

static const ShaiaAttackBox shaia_sword_light_hurtboxes_lower[] = {
    {0,48,60,47}, {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47}, {0,48,60,47}, {0,48,60,47},
};
// 💀
static const ShaiaAttackBox skeleton_sword_light_hurtboxes_upper[] = {
    {0,20,40,28}, {0,20,40,28}, {0,20,40,28},
    {0,20,40,28}, {0,20,40,28}, {0,20,40,28},
    {0, 0,60,48}, {0, 0,60,48}, {0, 0,60,48}, {0,0,60,48},
};

static const ShaiaAttackBox skeleton_sword_light_hurtboxes_lower[] = {
    {0,48,40,47}, {0,48,40,47}, {0,48,40,47},
    {0,48,40,47}, {0,48,40,47}, {0,48,40,47},
    {0,48,60,47}, {0,48,60,47}, {0,48,60,47}, {0,48,60,47},
};


// EVENTS (optional)
static void sword_event_slash(struct ShaiaGame* game, struct Entity* e) {

    (void)game; // TODO
    (void)e;    // TODO
    // play sound, spawn effect, etc.
}

static const ShaiaAttackEvent sword_light_events[] = {
    {3, sword_event_slash},
};

// MOVEMENT (optional)
static const ShaiaAttackMovement sword_light_movement[] = {
    {3,  60.0f, 0.0f},
    {4,  40.0f, 0.0f},
    {5,  20.0f, 0.0f},
};

// FINAL ATTACK DATA
const ShaiaAttackData SHAIA_ATTACK_SWORD_LIGHT = {
    .name = "Shaia Sword Light",

    .startup  = 3,
    .active   = 3,
    .recovery = 4,

    .cancel_start = 5,
    .cancel_end   = 7,

    .hitstop = 8,

    .invincible_start = 0,
    .invincible_end   = 0,

    .hitboxes  = shaia_sword_light_hitboxes,

    .hurtboxes_upper = shaia_sword_light_hurtboxes_upper,
    .hurtboxes_lower = shaia_sword_light_hurtboxes_lower,

    .events      = sword_light_events,
    .num_events  = 1,

    .movement      = sword_light_movement,
    .num_movement  = 3,

    .knockback_x = 180.0f,
    .knockback_y = 0.0f,

    .hitstun  =  30, // frames
    .blockstun = 15,

};

const ShaiaAttackData SKELETON_ATTACK_SWORD_LIGHT = {
    .name = "Skeleton Sword Light",

    .startup  = 3,
    .active   = 3,
    .recovery = 4,

    .cancel_start = 5,
    .cancel_end   = 7,

    .hitstop = 12,

    .invincible_start = 0,
    .invincible_end   = 0,

    .hitboxes  = skeleton_sword_light_hitboxes,

    .hurtboxes_upper = skeleton_sword_light_hurtboxes_upper,
    .hurtboxes_lower = skeleton_sword_light_hurtboxes_lower,

    .events      = sword_light_events,
    .num_events  = 1,

    .movement      = sword_light_movement,
    .num_movement  = 3,

    .knockback_x = 180.0f,
    .knockback_y = 0.0f,

    .hitstun  =  30, // frames
    .blockstun = 15,

};


//
//TODO sort & adjust all this stuff
static const ShaiaAttackBox shield_charge_hitboxes[] = {

    { 20, 10, 70, 70 },
    { 20, 10, 70, 70 },
    { 20, 10, 70, 70 },
    { 20, 10, 70, 70 },
    { 20, 10, 70, 70 },
    { 20, 10, 70, 70 },
    { 20, 10, 70, 70 },
    { 20, 10, 70, 70 },
    { 20, 10, 70, 70 },
    { 20, 10, 70, 70 },
};

static const ShaiaAttackBox shield_charge_hurt_upper[] = {
    {0,0,60,48}, {0,0,60,48},
    {0,0,60,48}, {0,0,60,48},
    {0,0,60,48}, {0,0,60,48},
    {0,0,60,48}, {0,0,60,48},
    {0,0,60,48}, {0,0,60,48},
    {0,0,60,48}, {0,0,60,48},
    {0,0,60,48}, {0,0,60,48},
    {0,0,60,48}, {0,0,60,48},
    {0,0,60,48}, {0,0,60,48},
    {0,0,60,48}, {0,0,60,48},
};

static const ShaiaAttackBox shield_charge_hurt_lower[] = {
    {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47},
    {0,48,60,47}, {0,48,60,47},
};

const ShaiaAttackData SHAIA_ATTACK_SHIELD_CHARGE = {
    .name = "Shield Charge",

    .startup  = 0,
    .active   = 10,
    .recovery = 0,

    .cancel_start = 0,
    .cancel_end   = 0,

    .hitstop = 4,   // lighter than sword

    .invincible_start = 0,
    .invincible_end   = 0,

    .hitboxes  = shield_charge_hitboxes,
    .hurtboxes_upper = shield_charge_hurt_upper,
    .hurtboxes_lower = shield_charge_hurt_lower,

    .events      = sword_light_events,
    .num_events  = 0,

    .movement      = sword_light_movement,
    .num_movement  = 0,

    .knockback_x = 250.0f,   // strong push
    .knockback_y = 0.0f,

    .hitstun  = 20,
    .blockstun = 10,
};


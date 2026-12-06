
//  shaia_animations.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "OpenGL_sprite_batch.h"
#include "OpenGL_texture.h"
#include <SDL2/SDL.h>

typedef struct {
    GLTexture tex;
    int width;
    int height;

    float u0, v0;
    float u1, v1;
} ShaiaFrame;

typedef struct {
    char* name;
    ShaiaFrame* frames;
    int frame_count;
    float frame_time;   // seconds per frame
} ShaiaAnimation;

typedef struct {
    // 🧾 atlas_common
    // Idle variants
    ShaiaAnimation idle_A;
    ShaiaAnimation idle_B;
    ShaiaAnimation idle_C;  // NOTE: Unused

    // Crouch / stand transitions
    ShaiaAnimation idle_crouch;
    ShaiaAnimation idle_to_crouch;
    ShaiaAnimation crouch_to_idle;

    // Turning
    ShaiaAnimation turn_crouch;
    ShaiaAnimation turn_stand_A;
    ShaiaAnimation turn_stand_B;

    // Back
    ShaiaAnimation back;

    // Walk / run
    ShaiaAnimation walk;
    ShaiaAnimation run;

    // Break
    ShaiaAnimation break_anim;

    // Jump (normal)
    ShaiaAnimation jump;
    ShaiaAnimation jump_begin;
    ShaiaAnimation jump_down;
    ShaiaAnimation jump_up;

    // Landing
    ShaiaAnimation landing;

    // Guard
    ShaiaAnimation guard_stand_idle;   // frame 0
    ShaiaAnimation guard_stand_hit;    // frame 1
    ShaiaAnimation guard_crouch_idle;  // frame 0
    ShaiaAnimation guard_crouch_hit;   // frame 1

    ShaiaAnimation guard_dash;

    // ⭐ Alternative jump set (XX)
    ShaiaAnimation xx_jump;
    ShaiaAnimation xx_jump_down;
    ShaiaAnimation xx_jump_up;
    ShaiaAnimation xx_landing;      // NOTE: Unused

    // 💀 Skeleton-specific (but allowed for all)
    ShaiaAnimation attack_sword;    // ⚔️ attack_01_sword
    ShaiaAnimation misc_enter;      // 🦴 misc_01_enter

    // 🧾 atlas_damage
    // Damage animations
    ShaiaAnimation damage_head;
    ShaiaAnimation damage_body;
    ShaiaAnimation damage_crouch;
    ShaiaAnimation blow_air;
    ShaiaAnimation blow_begin;
    ShaiaAnimation blow_landing_A;
    ShaiaAnimation blow_lying_A;
    ShaiaAnimation blow_landing_B;
    ShaiaAnimation blow_lying_B;
    ShaiaAnimation standup;
    ShaiaAnimation stun;            // NOTE: Unused
    ShaiaAnimation bind;            // NOTE: Unused
    ShaiaAnimation electric;        // NOTE: only used as placeholder
    ShaiaAnimation blowburn_begin;  // NOTE: Unused
    ShaiaAnimation blowburn_air;    // NOTE: Unused

    // 📚 Atlases
    GLTexture atlas_common;
    GLTexture atlas_damage;

} ShaiaAnimations;

// Global
extern ShaiaAnimations g_shaia_anims;
extern ShaiaAnimations g_skeleton_anims;

// Call once at startup
bool shaia_load_animations(void);

// Call once at shutdown if you want to free textures
void shaia_free_animations(void);

void batch_set_texture_gl(SpriteBatchGL* batch, GLuint tex_id);


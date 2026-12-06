
//  projectile.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "sprite_renderer.h"

enum {  MAX_PROJECTILES = 255   };

typedef struct Projectile {
    float x, y;
    float start_x, start_y;
    float target_x, target_y;
    float velocity_x, velocity_y;
    float speed;

    Kaempfer* attacker;
    Kaempfer* target;
    Waffe* weapon;
    bool owns_weapon;  // ✅ Track ownership to avoid dangling pointers

    int frame;
    float frame_timer;
    float lifetime;
    float life_timer;
    bool active;

    SpriteSheet* sheet;
    // ✅ Cached UV info
    float base_u;
    float base_v;
    float stride_u;
    float stride_v;
} Projectile;

extern Projectile projectiles[MAX_PROJECTILES];

Direction compute_facing_toward(Movement* target, Movement* source);

// 🔧 Initialization
void init_projectile_system(void);

// 🎯 Launch projectile
void create_projectile(Kaempfer* attacker, Unit* attacker_unit,
                       Kaempfer* target, Unit* target_unit);

// 🌀 Update physics & animation
void update_projectiles(float delta_time);

// 🧹 Cleanup
void clear_all_projectiles(void);

// 🖼 Render with weapon-aware visuals
void render_projectiles_gl(void);


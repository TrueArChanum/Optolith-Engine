
// metzler_animations.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "OpenGL_texture.h"
#include <stdbool.h>

// One frame inside an atlas
typedef struct {
    GLTexture tex;      // atlas texture
    int width, height;  // usually 128x128
    float u0, v0;       // UV top-left
    float u1, v1;       // UV bottom-right
    bool mirror;        // horizontal flip

    float pivot_x;   // horizontal offset from the center
    float pivot_y;   // vertical offset from the bottom
} MetzlerFrame;

// One animation (walk, attack, pain, etc.)
typedef struct {
    char* name;
    MetzlerFrame* frames;
    int frame_count;
    float frame_time;   // seconds per frame
} MetzlerAnimation;

// Doom-style enemy sprite set
// 8 directions for walk/attack/pain
// 1 direction for death/gib
typedef struct {
    // 8-direction animations
    MetzlerAnimation walk[8];
    MetzlerAnimation attack[8];
    MetzlerAnimation pain[8];

    // Single-direction animations
    MetzlerAnimation death;
    MetzlerAnimation gib;

    // Atlas texture
    GLTexture atlas;
} MetzlerEnemySprites;

// Load an atlas + metadata
bool metzler_load_enemy_sprites(
    const char* png,
    const char* txt,
    MetzlerEnemySprites* out_enemy);

// Free all memory
void metzler_free_enemy_sprites(MetzlerEnemySprites* e);
void metzler_free_all_enemies(void);

// Direction enum (Doom-style)
typedef enum {
    DIR_F  = 0,
    DIR_FR = 1,
    DIR_R  = 2,
    DIR_BR = 3,
    DIR_B  = 4,
    DIR_BL = 5,
    DIR_L  = 6,
    DIR_FL = 7
} MetzlerDir;

// Compute direction index from enemy→player angle
int metzler_compute_dir(float enemy_angle, float dx, float dz);

// Load all enemy sprite banks (Imp, later Zombie, etc.)
bool metzler_load_all_enemies(void);

// Global Imp sprite bank
extern MetzlerEnemySprites g_imp_sprites;


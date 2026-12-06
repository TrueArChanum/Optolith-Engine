
//  shaia_HUD.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "shaia_game.h"   // for Entity
#include "shaia_rules.h"  // for ShaiaCondition, ShaiaHitZone

// HUD
enum {
    HUD_WIDTH  = 36,
    HUD_HEIGHT = 64
};

void shaia_draw_hud_gl(const Entity* player);
void shaia_draw_enemy_hud_right_gl(const Entity* enemy);

// PORTRAIT / FACE
typedef struct {
    GLTexture tex;
    ShaiaFrame frames[EMO_COUNT];
} ShaiaPortraitAtlas;

extern ShaiaPortraitAtlas g_shaia_portraits;

bool shaia_load_portraits(void);
void shaia_free_portraits(void);

void shaia_update_portrait(Entity* e, float dt);
void shaia_render_portrait_gl(const Entity* player, int x, int y);

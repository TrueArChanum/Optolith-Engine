
//  HUD.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

typedef struct Kaempfer Kaempfer;

enum {  HUD_WIDTH   = 24,
        HUD_HEIGHT  = 48 };

void draw_hud_gl(const Kaempfer* player);
void draw_enemy_hud_right_gl(const Kaempfer* enemy);

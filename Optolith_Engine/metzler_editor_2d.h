
// metzler_editor_2d.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "SDL.h"
#include "metzler_types.h"

void Editor2D_Init(void);
void Editor2D_Shutdown(void);
void Editor2D_HandleEvent(const SDL_Event* e);
void Editor2D_Update(float dt);
void Editor2D_Render(void);

Vec2 Editor2D_ScreenToWorld(int mx, int my);
bool Editor2D_PickLinedef(Vec2 p, int* out_index);

float point_segment_distance(Vec2 p, Vec2 a, Vec2 b);

bool Editor2D_PickVertex(Vec2 p, int* out_index);
bool Editor2D_PickActor(Vec2 p, int* out_index);


// metzler_materials.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdint.h>

typedef struct {
    uint32_t tex_id;     // OpenGL texture ID
    int animated;        // 0 = static, 1 = animated
    int frame_start;     // index of first frame
    int frame_count;     // number of frames
    float anim_speed;    // frames per second
} Material;

// Initialize material system (load textures)
void Materials_Init(void);

// Retrieve material by ID
Material* Material_Get(int id);

// Retrieve GL texture ID for a material (handles animation)
uint32_t Material_GetTexture(int id, float time);

// Number of loaded materials
extern int num_materials;

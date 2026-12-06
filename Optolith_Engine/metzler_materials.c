
// metzler_materials.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <stdio.h>

#include "metzler_materials.h"
#include "asset_manager.h"
#include "OpenGL_texture.h"

// Global material storage
#define MAX_MATERIALS 256
static Material g_materials[MAX_MATERIALS];
int num_materials = 0;

static uint32_t load_texture(const char* path)
{
    // Ensure path is inside Assets.pak
    // Example: "wall01.png" → "Assets/wall01.png"
    char fullpath[256];
    snprintf(fullpath, sizeof(fullpath), "Assets/%s", path);

    GLTexture tex = asset_load_texture(fullpath);

    // NOTE: Metzler’s wall/floor/ceil textures repeat
    glBindTexture(GL_TEXTURE_2D, tex.id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glBindTexture(GL_TEXTURE_2D, 0);

    return tex.id;   // Metzler only stores GL texture ID
}

static int add_static(const char* path)
{
    if (num_materials >= MAX_MATERIALS)
        return -1;

    Material* m = &g_materials[num_materials];

    m->tex_id      = load_texture(path);
    m->animated    = 0;
    m->frame_start = num_materials;
    m->frame_count = 1;
    m->anim_speed  = 0.0f;

    return num_materials++;
}

static int add_animated(const char** paths, int count, float fps)
{
    if (num_materials + count >= MAX_MATERIALS)
        return -1;

    int start = num_materials;

    for (int i = 0; i < count; i++)
    {
        Material* m = &g_materials[num_materials];

        m->tex_id      = load_texture(paths[i]);
        m->animated    = 1;
        m->frame_start = start;
        m->frame_count = count;
        m->anim_speed  = fps;

        num_materials++;
    }

    return start;
}

/*
TODO
per‑wall textures (upper/lower/mid)
sky textures
sprite textures
*/

// NOTE: textures are 128x128 pixel
void Materials_Init(void)
{
    num_materials = 0;

    // STATIC MATERIALS
    add_static("wall01.png");
    add_static("wall02.png");
    add_static("floor01.png");
    add_static("ceil01.png");

    // ANIMATED MATERIALS
    const char* fire_frames[] = {
        "fire01.png",
        "fire02.png",
        "fire03.png"
    };

    add_animated(fire_frames, 3, 8.0f); // 8 FPS
}

Material* Material_Get(int id)
{
    if (id < 0 || id >= num_materials)
        return NULL;

    return &g_materials[id];
}

uint32_t Material_GetTexture(int id, float time)
{
    if (id < 0 || id >= num_materials)
        return 0;

    Material* m = &g_materials[id];

    if (!m->animated)
        return m->tex_id;

    int frame = (int)(time * m->anim_speed) % m->frame_count;
    int frame_id = m->frame_start + frame;

    return g_materials[frame_id].tex_id;
}


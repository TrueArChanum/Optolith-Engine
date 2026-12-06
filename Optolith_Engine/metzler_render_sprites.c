
// metzler_render_sprites.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/*
TODO
Add soft sprite shadows
Add sprite clipping against walls (Doom style)
Add sprite lighting based on sector brightness
*/

#include <math.h>
#include <stdlib.h>
#include <GL/glew.h>

#include "metzler_render_sprites.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "metzler_actors.h"
#include "metzler_collision.h"
#include "metzler_lighting.h"
#include "metzler_player.h"
#include "metzler_bsp.h"
#include "metzler_types.h"
#include "metzler_animations.h"

// Sprite draw item
typedef struct {
    Actor* actor;
    float dist_sq;
} SpriteItem;

#define MAX_SPRITES 256
#define SPRITE_SCALE 0.050f

static SpriteItem g_sprites[MAX_SPRITES];
static int g_sprite_count = 0;

// Shared GPU buffers (one VAO/VBO for all sprites)
static GLuint g_sprite_vao = 0;
static GLuint g_sprite_vbo = 0;

static void init_sprite_buffers(void)
{
    if (g_sprite_vao != 0)
        return;

    glGenVertexArrays(1, &g_sprite_vao);
    glBindVertexArray(g_sprite_vao);
    glGenBuffers(1, &g_sprite_vbo);

    glBindBuffer(GL_ARRAY_BUFFER, g_sprite_vbo);
    // Position (vec3) + UV (vec2) + Light (float)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float)*6, (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float)*6, (void*)(3*sizeof(float)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(float)*6, (void*)(5*sizeof(float)));

    glBindVertexArray(0);
}

static void collect_sprites(void)
{
    g_sprite_count = 0;

    int vis_count = BSP_GetVisibleCount();

    for (int i = 0; i < num_actors; i++)
    {
        Actor* a = &actors[i];
        if (a->type == ACTOR_PLAYER)
            continue;

        if (!a->anim || a->anim->frame_count <= 0)
            continue;

        for (int v = 0; v < vis_count; v++)
        {
            if (a->subsector_id == BSP_GetVisibleSubsector(v))
            {
                float dx = a->pos.x - player.pos.x;
                float dz = a->pos.z - player.pos.z;
                float dist_sq = dx*dx + dz*dz;

                Sector* sec = Collision_GetCurrentSector(a->pos.x, a->pos.z);
                if (sec) {
                    a->light = Lighting_SectorLight(sec); // 0–255
                } else {
                    a->light = 255;
                }

                if (g_sprite_count < MAX_SPRITES) {
                    g_sprites[g_sprite_count].actor   = a;
                    g_sprites[g_sprite_count].dist_sq = dist_sq;
                    g_sprite_count++;
                }
                break;
            }
        }
    }
}

static int cmp_sprite(const void* A, const void* B)
{
    const SpriteItem* a = (const SpriteItem*)A;
    const SpriteItem* b = (const SpriteItem*)B;

    if (a->dist_sq < b->dist_sq) return 1;
    if (a->dist_sq > b->dist_sq) return -1;
    return 0;
}

static void sort_sprites(void)
{
    if (g_sprite_count > 1)
        qsort(g_sprites, g_sprite_count, sizeof(SpriteItem), cmp_sprite);
}


static void draw_billboard(Actor* a)
{
    if (!a->anim || a->anim->frame_count <= 0)
        return;

    int frame_index = a->anim_frame % a->anim->frame_count;
    MetzlerFrame* fr = &a->anim->frames[frame_index];

    float ca = g_cam.angle;

    Vec3 camRight = (Vec3){  cosf(ca), 0.0f, -sinf(ca) };
    Vec3 camUp    = (Vec3){ 0.0f, 1.0f, 0.0f };

    float scaled_w = fr->width  * SPRITE_SCALE;
    float scaled_h = fr->height * SPRITE_SCALE;

    float halfW = scaled_w * 0.5f;
    float halfH = scaled_h * 0.5f;

    float offset_x = (fr->pivot_x - fr->width * 0.5f) * SPRITE_SCALE;
    float offset_y = -fr->pivot_y * SPRITE_SCALE + halfH;

    Vec3 center = {
        a->pos.x + offset_x,
        a->pos.y + offset_y,
        a->pos.z
    };

    Vec3 p0 = { center.x - camRight.x*halfW - camUp.x*halfH,
                center.y - camRight.y*halfW - camUp.y*halfH,
                center.z - camRight.z*halfW - camUp.z*halfH };

    Vec3 p1 = { center.x + camRight.x*halfW - camUp.x*halfH,
                center.y + camRight.y*halfW - camUp.y*halfH,
                center.z + camRight.z*halfW - camUp.z*halfH };

    Vec3 p2 = { center.x + camRight.x*halfW + camUp.x*halfH,
                center.y + camRight.y*halfW + camUp.y*halfH,
                center.z + camRight.z*halfW + camUp.z*halfH };

    Vec3 p3 = { center.x - camRight.x*halfW + camUp.x*halfH,
                center.y - camRight.y*halfW + camUp.y*halfH,
                center.z - camRight.z*halfW + camUp.z*halfH };

    float u0 = fr->u0, v0 = fr->v0;
    float u1 = fr->u1, v1 = fr->v1;

    if (fr->mirror) { float t=u0; u0=u1; u1=t; }

    float light = a->light / 255.0f;

    float quad[24] = {
        p0.x, p0.y, p0.z, u0, v1, light,
        p1.x, p1.y, p1.z, u1, v1, light,
        p2.x, p2.y, p2.z, u1, v0, light,
        p3.x, p3.y, p3.z, u0, v0, light
    };

    glBindVertexArray(g_sprite_vao);
    glBindBuffer(GL_ARRAY_BUFFER, g_sprite_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STREAM_DRAW);

    glBindTexture(GL_TEXTURE_2D, fr->tex.id);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    glBindVertexArray(0);
}

/* BUG
✔ The Imp is invisible because the sprite quad is being transformed incorrectly in the GPU.
✔ All CPU-side logic is correct.
✔ All BSP logic is correct.
✔ All sprite logic is correct.
✔ All animation logic is correct.
✔ All depth logic is correct.
✔ All near-plane logic is correct.
✔ All subsector logic is correct.
❗ The bug is now isolated to the sprite shader or matrix math. -> CHECK: sprite vertex shader?
*/

void RenderSprites_Draw(void)
{
    init_sprite_buffers();

    GLuint prog = g_programs[SHADER_SPRITE];
    glUseProgram(prog);

    float aspect = (float)g_off.width / (float)g_off.height;

    Mat4 view = mat4_look_yaw_pitch_roll(g_cam.pos, g_cam.angle, g_cam.pitch, g_cam.roll);

    Mat4 proj = mat4_perspective(g_cam.fov, aspect, 0.1f, 1000.0f);
    Mat4 vp   = mat4_mul(proj, view);

    GLint loc = glGetUniformLocation(prog, "u_viewproj");
    glUniformMatrix4fv(loc, 1, GL_FALSE, vp.m);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    collect_sprites();
    sort_sprites();

    for (int i = 0; i < g_sprite_count; i++)
        draw_billboard(g_sprites[i].actor);

    // RESTORE
    glDepthMask(GL_TRUE);

    glUseProgram(0);
}


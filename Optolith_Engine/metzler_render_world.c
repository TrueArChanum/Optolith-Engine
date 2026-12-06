
// metzler_render_world.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <GL/glew.h>
#include "metzler_render_world.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "frame_time.h"
#include "metzler_materials.h"
#include "metzler_world.h"
#include "metzler_bsp.h"

typedef struct {
    Vertex* floor;
    int floor_count;
    GPUBuffer floor_gpu;

    Vertex* ceil;
    int ceil_count;
    GPUBuffer ceil_gpu;

    Vertex* walls;
    int wall_count;
    GPUBuffer walls_gpu;
} Geometry;

// Upload a single buffer
static void upload_buffer(GPUBuffer* out, const Vertex* data, int count)
{
    if (count <= 0 || !data)
        return;

    glGenVertexArrays(1, &out->vao);
    glGenBuffers(1, &out->vbo);

    glBindVertexArray(out->vao);
    glBindBuffer(GL_ARRAY_BUFFER, out->vbo);

    glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex) * count, data, GL_STATIC_DRAW);

    // Position (vec3)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          sizeof(Vertex), (void*)offsetof(Vertex, px));

    // UV (vec2)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
                          sizeof(Vertex), (void*)offsetof(Vertex, u));

    // Light (uint8)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_UNSIGNED_BYTE, GL_TRUE,
                          sizeof(Vertex), (void*)offsetof(Vertex, light));

    glBindVertexArray(0);

    out->count = count;
}

void RenderWorld_UploadSubsector(Subsector* sub)
{
    // Floor
    upload_buffer(&sub->geom.floor_gpu,
                  sub->geom.floor,
                  sub->geom.floor_count);

    // Ceiling
    upload_buffer(&sub->geom.ceil_gpu,
                  sub->geom.ceil,
                  sub->geom.ceil_count);

    // Wall batches
    for (int i = 0; i < sub->geom.wall_batch_count; i++) {
        WallBatch* b = &sub->geom.wall_batches[i];
        upload_buffer(&b->gpu, b->verts, b->count);
    }
}

// Free GPU buffers
void free_buffer(GPUBuffer* b)
{
    if (b->vao) glDeleteVertexArrays(1, &b->vao);
    if (b->vbo) glDeleteBuffers(1, &b->vbo);
    b->vao = b->vbo = 0;
    b->count = 0;
}

void RenderWorld_DrawSubsector(const Subsector* sub)
{
    // FLOOR
    if (sub->geom.floor_gpu.vao) {
        uint32_t tex = Material_GetTexture(2, g_frame_time.ticks * 0.001f); // floor01.png
        glBindTexture(GL_TEXTURE_2D, tex);

        glBindVertexArray(sub->geom.floor_gpu.vao);
        glDrawArrays(GL_TRIANGLES, 0, sub->geom.floor_gpu.count);
    }

    // CEILING
    if (sub->geom.ceil_gpu.vao) {
        uint32_t tex = Material_GetTexture(3, g_frame_time.ticks * 0.001f); // ceil01.png
        glBindTexture(GL_TEXTURE_2D, tex);

        glBindVertexArray(sub->geom.ceil_gpu.vao);
        glDrawArrays(GL_TRIANGLES, 0, sub->geom.ceil_gpu.count);
    }

    // WALLS
    for (int i = 0; i < sub->geom.wall_batch_count; i++)
    {
        WallBatch* b = &sub->geom.wall_batches[i];

        uint32_t tex = Material_GetTexture(b->tex_id, g_frame_time.ticks * 0.001f);
        glBindTexture(GL_TEXTURE_2D, tex);

        glBindVertexArray(b->gpu.vao);
        glDrawArrays(GL_TRIANGLES, 0, b->count);
    }

    glBindVertexArray(0);
}

void RenderWorld_Draw(void)
{
    GLuint prog = g_programs[SHADER_METZLER_WORLD];
    glUseProgram(prog);

    float aspect = (float)g_off.width / (float)g_off.height;

    Mat4 view = mat4_look_yaw_pitch_roll(g_cam.pos, g_cam.angle, g_cam.pitch, g_cam.roll);

    Mat4 proj = mat4_perspective(g_cam.fov, aspect, 0.1f, 1000.0f);
    Mat4 vp   = mat4_mul(proj, view);

    GLint loc = glGetUniformLocation(prog, "u_viewproj");
    glUniformMatrix4fv(loc, 1, GL_FALSE, vp.m);

    int count = BSP_GetVisibleCount();
    for (int i = 0; i < count; i++) {
        int id = BSP_GetVisibleSubsector(i);
        if (id >= 0 && id < num_subsectors)
            RenderWorld_DrawSubsector(&subsectors[id]);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}


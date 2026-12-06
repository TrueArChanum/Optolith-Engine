
// metzler_geometry.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "metzler_geometry.h"
#include "metzler_render_world.h"
#include "metzler_world.h"

// 1 map unit → 1/16 of a texture (tweak to taste)
static const float TEX_SCALE = 1.0f / 8.0f;

static inline float seg_length(const Seg* s) {
    float dx = s->v2.x - s->v1.x;
    float dy = s->v2.y - s->v1.y;
    return sqrtf(dx*dx + dy*dy);
}

static inline uint8_t sector_light(const Sector* s) {
    if (!s)
        return 255; // fallback

    int l = s->light_level;
    if (l < 0)   l = 0;
    if (l > 255) l = 255;
    return (uint8_t)l;
}

// helper: epsilon compare
static int same_point(Vec2 a, Vec2 b)
{
    const float eps = 0.01f;
    return (fabsf(a.x - b.x) < eps) && (fabsf(a.y - b.y) < eps);
}

// Build floor & ceiling geometry for a sector, then attach to subsector
static void build_floor_and_ceiling(Subsector* sub)
{
    Sector* sec = sub->sector;
    if (!sec)
        return;

    // 1) collect all boundary edges for this sector
    Vec2 edges[128];
    int  edge_count = 0;

    for (int i = 0; i < num_segs && edge_count < 128; i++) {
        Seg* s = &segs[i];

        if (s->front_sector != sec)
            continue;

        edges[edge_count++] = s->v1;
        edges[edge_count++] = s->v2;
    }

    if (edge_count < 6) // need at least 3 edges
        return;

    // 2) build an ordered loop from these vertices (very simple chaining)
    Vec2 loop[64];
    int  loop_count = 0;
    int  used[64] = {0};

    loop[0] = edges[0];
    loop[1] = edges[1];
    loop_count = 2;
    used[0] = used[1] = 1;

    int extended = 1;
    while (extended && loop_count < 64) {
        extended = 0;
        Vec2 tail = loop[loop_count - 1];

        for (int i = 0; i < edge_count; i += 2) {
            if (used[i] && used[i+1]) continue;

            Vec2 a = edges[i];
            Vec2 b = edges[i+1];

            if (!used[i] && same_point(tail, a)) {
                loop[loop_count++] = b;
                used[i] = used[i+1] = 1;
                extended = 1;
                break;
            } else if (!used[i] && same_point(tail, b)) {
                loop[loop_count++] = a;
                used[i] = used[i+1] = 1;
                extended = 1;
                break;
            }
        }
    }

    if (loop_count < 3)
        return;

    // close loop if last == first
    if (same_point(loop[0], loop[loop_count - 1]))
        loop_count--;

    if (loop_count < 3)
        return;

    // 3) triangulate as fan
    int tri_count = (loop_count - 2) * 3;

    sub->geom.floor = (Vertex*)malloc(sizeof(Vertex) * tri_count);
    sub->geom.ceil  = (Vertex*)malloc(sizeof(Vertex) * tri_count);

    sub->geom.floor_count = tri_count;
    sub->geom.ceil_count  = tri_count;

    uint8_t light = sector_light(sec);
    Vec2 base = loop[0];

    int v = 0;
    for (int i = 1; i < loop_count - 1; i++) {
        Vec2 v0 = loop[0];
        Vec2 v1 = loop[i];
        Vec2 v2 = loop[i + 1];

        float u0 = (v0.x - base.x) * TEX_SCALE;
        float w0 = (v0.y - base.y) * TEX_SCALE;
        float u1 = (v1.x - base.x) * TEX_SCALE;
        float w1 = (v1.y - base.y) * TEX_SCALE;
        float u2 = (v2.x - base.x) * TEX_SCALE;
        float w2 = (v2.y - base.y) * TEX_SCALE;

        sub->geom.floor[v + 0] = (Vertex){ v0.x, sec->floor_z, v0.y, u0, w0, light,{0,0,0} };
        sub->geom.floor[v + 1] = (Vertex){ v1.x, sec->floor_z, v1.y, u1, w1, light,{0,0,0} };
        sub->geom.floor[v + 2] = (Vertex){ v2.x, sec->floor_z, v2.y, u2, w2, light,{0,0,0} };

        sub->geom.ceil[v + 0]  = (Vertex){ v0.x, sec->ceil_z, v0.y, u0, w0, light,{0,0,0} };
        sub->geom.ceil[v + 1]  = (Vertex){ v1.x, sec->ceil_z, v1.y, u1, w1, light,{0,0,0} };
        sub->geom.ceil[v + 2]  = (Vertex){ v2.x, sec->ceil_z, v2.y, u2, w2, light,{0,0,0} };

        v += 3;
    }
}

static WallBatch* find_or_create_batch(WallBatch* batches, int* batch_count, int tex_id)
{
    // Look for existing batch
    for (int i = 0; i < *batch_count; i++) {
        if (batches[i].tex_id == tex_id)
            return &batches[i];
    }

    // Create new batch
    int idx = *batch_count;
    (*batch_count)++;

    batches[idx].tex_id = tex_id;
    batches[idx].verts = NULL;
    batches[idx].count = 0;
    batches[idx].capacity = 0;

    return &batches[idx];
}

static void build_walls(Subsector* sub)
{
    if (sub->num_segs <= 0)
        return;

    // Temporary array of batches (max 64 textures per subsector)
    WallBatch temp[64];
    int temp_count = 0;

    // Zero init
    memset(temp, 0, sizeof(temp));

    const float EPS = 0.001f;

    for (int i = 0; i < sub->num_segs; i++)
    {
        Seg* seg = &sub->segs[i];
/* NOTE: removing seems to fix the BUG, but not the underlying BUG... (and nothing is culled anymore...)
        // DOOM rule: render seg if either side matches the subsector sector
        if (seg->front_sector != sub->sector &&
            seg->back_sector  != sub->sector)
            continue;
*/
        Sector* front = seg->front_sector;
        Sector* back  = seg->back_sector;

        float fz_front = front->floor_z;
        float cz_front = front->ceil_z;

        float fz_back  = back ? back->floor_z : front->floor_z;
        float cz_back  = back ? back->ceil_z  : front->ceil_z;

        // Choose lighting from the side that matches this subsector
        Sector* vis = (sub->sector == front && front) ? front :
        (sub->sector == back  && back)  ? back  :
        front;
        uint8_t light = sector_light(vis);

        float dx = seg->v2.x - seg->v1.x;
        float dy = seg->v2.y - seg->v1.y;
        float len = sqrtf(dx*dx + dy*dy);
        if (len < 1e-6f)
            continue;

        float base_u = seg->sidedef->x_offset * TEX_SCALE;
        float U1 = base_u;
        float U2 = base_u + len * TEX_SCALE;

        // ONE-SIDED WALL (solid)
        if (seg->is_solid)
        {
            int tex = seg->sidedef->tex_id_mid;
            if (tex >= 0)
            {
                WallBatch* b = find_or_create_batch(temp, &temp_count, tex);

                float Vb = seg->sidedef->y_offset * TEX_SCALE;
                float Vt = Vb + (cz_front - fz_front) * TEX_SCALE;

                Vec3 p1 = { seg->v1.x, fz_front, seg->v1.y };
                Vec3 p2 = { seg->v1.x, cz_front, seg->v1.y };
                Vec3 p3 = { seg->v2.x, cz_front, seg->v2.y };
                Vec3 p4 = { seg->v2.x, fz_front, seg->v2.y };

                Vertex tri[6] = {
                    {p1.x,p1.y,p1.z, U1,Vb, light,{0,0,0}},
                    {p2.x,p2.y,p2.z, U1,Vt, light,{0,0,0}},
                    {p3.x,p3.y,p3.z, U2,Vt, light,{0,0,0}},

                    {p1.x,p1.y,p1.z, U1,Vb, light,{0,0,0}},
                    {p3.x,p3.y,p3.z, U2,Vt, light,{0,0,0}},
                    {p4.x,p4.y,p4.z, U2,Vb, light,{0,0,0}},
                };

                if (b->count + 6 > b->capacity) {
                    b->capacity = (b->capacity == 0 ? 32 : b->capacity * 2);
                    b->verts = realloc(b->verts, b->capacity * sizeof(Vertex));
                }
                memcpy(&b->verts[b->count], tri, sizeof(tri));
                b->count += 6;
            }

            continue;
        }

        // TWO-SIDED PORTAL

        // UPPER WALL
        if (cz_front > cz_back + EPS && seg->sidedef->tex_id_upper >= 0)
        {
            int tex = seg->sidedef->tex_id_upper;
            WallBatch* b = find_or_create_batch(temp, &temp_count, tex);

            float Vb = seg->sidedef->y_offset * TEX_SCALE;
            float Vt = Vb + (cz_front - cz_back) * TEX_SCALE;

            Vec3 p1 = { seg->v1.x, cz_back, seg->v1.y };
            Vec3 p2 = { seg->v1.x, cz_front, seg->v1.y };
            Vec3 p3 = { seg->v2.x, cz_front, seg->v2.y };
            Vec3 p4 = { seg->v2.x, cz_back, seg->v2.y };

            Vertex tri[6] = {
                {p1.x,p1.y,p1.z, U1,Vb, light,{0,0,0}},
                {p2.x,p2.y,p2.z, U1,Vt, light,{0,0,0}},
                {p3.x,p3.y,p3.z, U2,Vt, light,{0,0,0}},

                {p1.x,p1.y,p1.z, U1,Vb, light,{0,0,0}},
                {p3.x,p3.y,p3.z, U2,Vt, light,{0,0,0}},
                {p4.x,p4.y,p4.z, U2,Vb, light,{0,0,0}},
            };

            if (b->count + 6 > b->capacity) {
                b->capacity = (b->capacity == 0 ? 32 : b->capacity * 2);
                b->verts = realloc(b->verts, b->capacity * sizeof(Vertex));
            }
            memcpy(&b->verts[b->count], tri, sizeof(tri));
            b->count += 6;
        }

        // LOWER WALL
        if (fz_front + EPS < fz_back && seg->sidedef->tex_id_lower >= 0)
        {
            int tex = seg->sidedef->tex_id_lower;
            WallBatch* b = find_or_create_batch(temp, &temp_count, tex);

            float Vb = seg->sidedef->y_offset * TEX_SCALE;
            float Vt = Vb + (fz_back - fz_front) * TEX_SCALE;

            Vec3 p1 = { seg->v1.x, fz_front, seg->v1.y };
            Vec3 p2 = { seg->v1.x, fz_back,  seg->v1.y };
            Vec3 p3 = { seg->v2.x, fz_back,  seg->v2.y };
            Vec3 p4 = { seg->v2.x, fz_front, seg->v2.y };

            Vertex tri[6] = {
                {p1.x,p1.y,p1.z, U1,Vb, light,{0,0,0}},
                {p2.x,p2.y,p2.z, U1,Vt, light,{0,0,0}},
                {p3.x,p3.y,p3.z, U2,Vt, light,{0,0,0}},

                {p1.x,p1.y,p1.z, U1,Vb, light,{0,0,0}},
                {p3.x,p3.y,p3.z, U2,Vt, light,{0,0,0}},
                {p4.x,p4.y,p4.z, U2,Vb, light,{0,0,0}},
            };

            if (b->count + 6 > b->capacity) {
                b->capacity = (b->capacity == 0 ? 32 : b->capacity * 2);
                b->verts = realloc(b->verts, b->capacity * sizeof(Vertex));
            }
            memcpy(&b->verts[b->count], tri, sizeof(tri));
            b->count += 6;
        }

        // MID WALL (optional)
        if (seg->sidedef->tex_id_mid >= 0)
        {
            int tex = seg->sidedef->tex_id_mid;
            WallBatch* b = find_or_create_batch(temp, &temp_count, tex);

            float Vb = seg->sidedef->y_offset * TEX_SCALE;
            float Vt = Vb + (cz_front - fz_front) * TEX_SCALE;

            Vec3 p1 = { seg->v1.x, fz_front, seg->v1.y };
            Vec3 p2 = { seg->v1.x, cz_front, seg->v1.y };
            Vec3 p3 = { seg->v2.x, cz_front, seg->v2.y };
            Vec3 p4 = { seg->v2.x, fz_front, seg->v2.y };

            Vertex tri[6] = {
                {p1.x,p1.y,p1.z, U1,Vb, light,{0,0,0}},
                {p2.x,p2.y,p2.z, U1,Vt, light,{0,0,0}},
                {p3.x,p3.y,p3.z, U2,Vt, light,{0,0,0}},

                {p1.x,p1.y,p1.z, U1,Vb, light,{0,0,0}},
                {p3.x,p3.y,p3.z, U2,Vt, light,{0,0,0}},
                {p4.x,p4.y,p4.z, U2,Vb, light,{0,0,0}},
            };

            if (b->count + 6 > b->capacity) {
                b->capacity = (b->capacity == 0 ? 32 : b->capacity * 2);
                b->verts = realloc(b->verts, b->capacity * sizeof(Vertex));
            }
            memcpy(&b->verts[b->count], tri, sizeof(tri));
            b->count += 6;
        }
    }

    // Move temp → final
    sub->geom.wall_batch_count = temp_count;
    sub->geom.wall_batches = malloc(sizeof(WallBatch) * temp_count);

    for (int i = 0; i < temp_count; i++)
        sub->geom.wall_batches[i] = temp[i];
}

void Geometry_BuildForSubsector(Subsector* sub) {

    Geometry_FreeForSubsector(sub);

    memset(&sub->geom, 0, sizeof(SubsectorGeometry));

    build_floor_and_ceiling(sub);
    build_walls(sub);
}


void RenderWorld_FreeSubsector(Subsector* sub)
{
    free_buffer(&sub->geom.floor_gpu);
    free_buffer(&sub->geom.ceil_gpu);

    // Free each wall batch GPU buffer
    for (int i = 0; i < sub->geom.wall_batch_count; i++) {
        free_buffer(&sub->geom.wall_batches[i].gpu);
    }
}

void Geometry_FreeForSubsector(Subsector* sub)
{
    // Floor
    if (sub->geom.floor) {
        free(sub->geom.floor);
        sub->geom.floor = NULL;
        sub->geom.floor_count = 0;
    }

    // Ceiling
    if (sub->geom.ceil) {
        free(sub->geom.ceil);
        sub->geom.ceil = NULL;
        sub->geom.ceil_count = 0;
    }

    // Walls
    if (sub->geom.wall_batches) {
        for (int i = 0; i < sub->geom.wall_batch_count; i++) {
            WallBatch* b = &sub->geom.wall_batches[i];
            if (b->verts) {
                free(b->verts);
                b->verts = NULL;
                b->count = 0;
                b->capacity = 0;
            }
        }
        free(sub->geom.wall_batches);
        sub->geom.wall_batches = NULL;
        sub->geom.wall_batch_count = 0;
    }
}


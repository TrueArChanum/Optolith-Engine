
// metzler_world.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_world.h"
#include "metzler_geometry.h"
#include "metzler_segs.h"
#include <string.h>

// Global world data
Sector    sectors[MAX_SECTORS];
int       num_sectors = 0;

Sidedef   sidedefs[MAX_SIDEDEFS];
int       num_sidedefs = 0;

Linedef   linedefs[MAX_LINEDEFS];
int       num_linedefs = 0;

Seg       segs[MAX_SEGS];
int       num_segs = 0;

Subsector subsectors[MAX_SUBSECTORS];
int       num_subsectors = 0;

BSPNode*  bsp_root = NULL;

// 🔹 Editable vertex pool (positions + refcounts)
static Vec2 g_vertices[MAX_VERTICES];
static int  g_vertex_refcount[MAX_VERTICES];
static int  g_num_vertices = 0;

void World_Init(void)
{
    num_sectors    = 0;
    num_sidedefs   = 0;
    num_linedefs   = 0;
    num_segs       = 0;
    num_subsectors = 0;
    bsp_root       = NULL;

    g_num_vertices = 0;
    for (int i = 0; i < MAX_VERTICES; ++i) {
        g_vertices[i].x = 0.0f;
        g_vertices[i].y = 0.0f;
        g_vertex_refcount[i] = 0;
    }
}

void World_Shutdown(void)
{
    // Free geometry for all subsectors
    for (int i = 0; i < num_subsectors; i++) {
        Geometry_FreeForSubsector(&subsectors[i]);
    }

    g_num_vertices = 0;
}

// Accessors
int World_GetNumVertices(void)        { return g_num_vertices; }
const Vec2* World_GetVertices(void)   { return g_vertices; }

int World_GetVertexRefcount(int index)
{
    if (index < 0 || index >= g_num_vertices) return 0;
    return g_vertex_refcount[index];
}

int World_GetNumLinedefs(void)        { return num_linedefs; }
const Linedef* World_GetLinedefs(void){ return linedefs; }

int World_GetNumSectors(void)         { return num_sectors; }
const Sector* World_GetSectors(void)  { return sectors; }

// Seg Builder Entry Point
int World_GetSegs(Seg* out_segs, int max_segs)
{
    // Reset all linedefs
    for (int i = 0; i < num_linedefs; i++)
        linedefs[i].blocks_shots = false;

    int count = SegBuilder_BuildFromLinedefs(out_segs, max_segs);

    // Mark linedefs that block shots
    for (int i = 0; i < count; i++)
    {
        Seg* s = &out_segs[i];

        if (s->is_solid && s->linedef)
            s->linedef->blocks_shots = true;
    }

    // Also store globally for collision
    if (count > MAX_SEGS) count = MAX_SEGS;
    memcpy(segs, out_segs, sizeof(Seg) * count);
    num_segs = count;

    return count;
}

// Epsilon for considering two vertices "the same"
static const float VERT_EPS = 0.0001f;

// Find an existing vertex with same position (within epsilon), or -1
static int World_FindVertexIndex(Vec2 v)
{
    for (int i = 0; i < g_num_vertices; ++i) {
        if (fabsf(g_vertices[i].x - v.x) < VERT_EPS &&
            fabsf(g_vertices[i].y - v.y) < VERT_EPS)
        {
            return i;
        }
    }
    return -1;
}

// Add a new vertex, return its index, or -1 on overflow
static int World_AddVertexInternal(Vec2 v)
{
    if (g_num_vertices >= MAX_VERTICES) {
        printf("World_AddVertexInternal: MAX_VERTICES reached!\n");
        return -1;
    }

    int idx = g_num_vertices++;
    g_vertices[idx] = v;
    g_vertex_refcount[idx] = 0;
    return idx;
}

void World_RebuildVertexList(void)
{
    // Reset pool
    g_num_vertices = 0;
    for (int i = 0; i < MAX_VERTICES; ++i) {
        g_vertices[i].x = 0.0f;
        g_vertices[i].y = 0.0f;
        g_vertex_refcount[i] = 0;
    }

    // No linedefs → no vertices
    if (num_linedefs <= 0) {
        printf("World_RebuildVertexList: no linedefs, 0 vertices.\n");
        return;
    }

    // Go through all linedefs and register their endpoints
    for (int i = 0; i < num_linedefs; ++i) {
        Linedef* ld = &linedefs[i];

        // v1
        int idx1 = World_FindVertexIndex(ld->v1);
        if (idx1 < 0) {
            idx1 = World_AddVertexInternal(ld->v1);
        }
        if (idx1 >= 0) {
            g_vertex_refcount[idx1]++;
        }

        // v2
        int idx2 = World_FindVertexIndex(ld->v2);
        if (idx2 < 0) {
            idx2 = World_AddVertexInternal(ld->v2);
        }
        if (idx2 >= 0) {
            g_vertex_refcount[idx2]++;
        }
    }

    printf("World vertices built: %d\n", g_num_vertices);
}

static bool point_on_segment(Vec2 a, Vec2 b, Vec2 p, float eps)
{
    Vec2 ab = (Vec2){ b.x - a.x, b.y - a.y };
    Vec2 ap = (Vec2){ p.x - a.x, p.y - a.y };

    // cross(ab, ap) ≈ 0 → colinear
    float cross = ab.x * ap.y - ab.y * ap.x;
    if (fabsf(cross) > eps)
        return false;

    // dot(ap, ab) in [0, |ab|^2] → between a and b
    float dot = ab.x * ap.x + ab.y * ap.y;
    if (dot < eps)
        return false;

    float len2 = ab.x*ab.x + ab.y*ab.y;
    if (dot > len2 - eps)
        return false;

    return true;
}

// NOTE: After this runs, linedef indices change.
// Any cached linedef_index in editor state must be rebuilt.
void World_SplitLinedefsAtVertices(void)
{
    if (num_linedefs <= 0)
        return;

    const Vec2* verts = World_GetVertices();
    int vcount        = World_GetNumVertices();
    if (!verts || vcount <= 0)
        return;

    const float EPS = 1e-3f;

    // Temporary buffer for new linedefs
    Linedef new_ld[MAX_LINEDEFS];
    int     new_count = 0;

    for (int i = 0; i < num_linedefs; ++i) {
        Linedef* ld = &linedefs[i];

        Vec2 a = ld->v1;
        Vec2 b = ld->v2;

        // Collect split points on this linedef
        struct {
            Vec2 p;
            float t;
        } split_pts[64];
        int split_count = 0;

        Vec2 ab = (Vec2){ b.x - a.x, b.y - a.y };
        float ab_len2 = ab.x*ab.x + ab.y*ab.y;
        if (ab_len2 < EPS)
        {
            // Zero-length linedef: keep as-is
            if (new_count < MAX_LINEDEFS)
                new_ld[new_count++] = *ld;
            continue;
        }

        for (int vi = 0; vi < vcount; ++vi) {
            Vec2 p = verts[vi];

            // Skip endpoints (we don't want to split at v1/v2)
            if (fabsf(p.x - a.x) < EPS && fabsf(p.y - a.y) < EPS)
                continue;
            if (fabsf(p.x - b.x) < EPS && fabsf(p.y - b.y) < EPS)
                continue;

            if (!point_on_segment(a, b, p, EPS))
                continue;

            // Compute param t along the segment
            Vec2 ap = (Vec2){ p.x - a.x, p.y - a.y };
            float dot = ab.x*ap.x + ab.y*ap.y;
            float t = dot / ab_len2;

            if (t <= 0.0f + 1e-4f || t >= 1.0f - 1e-4f)
                continue;

            if (split_count < 64) {
                split_pts[split_count].p = p;
                split_pts[split_count].t = t;
                split_count++;
            }
        }

        if (split_count == 0) {
            // No splits → keep original
            if (new_count < MAX_LINEDEFS)
                new_ld[new_count++] = *ld;
            continue;
        }

        // Sort split points by t
        for (int s = 0; s < split_count - 1; ++s) {
            for (int t = s + 1; t < split_count; ++t) {
                if (split_pts[t].t < split_pts[s].t) {
                    typeof(split_pts[0]) tmp = split_pts[s];
                    split_pts[s] = split_pts[t];
                    split_pts[t] = tmp;
                }
            }
        }

        // Build segments: v1 -> P0, P0 -> P1, ..., Pn-1 -> v2
        Vec2 seg_start = a;

        for (int s = 0; s <= split_count; ++s) {
            Vec2 seg_end;
            if (s < split_count)
                seg_end = split_pts[s].p;
            else
                seg_end = b;

            // Skip degenerate
            float dx = seg_end.x - seg_start.x;
            float dy = seg_end.y - seg_start.y;
            if (fabsf(dx) < EPS && fabsf(dy) < EPS)
                continue;

            if (new_count >= MAX_LINEDEFS) {
                printf("World_SplitLinedefsAtVertices: MAX_LINEDEFS overflow, truncating.\n");
                break;
            }

            Linedef nl = *ld; // copy flags, sidedefs, etc.
            nl.v1 = seg_start;
            nl.v2 = seg_end;

            new_ld[new_count++] = nl;

            seg_start = seg_end;
        }
    }

    // Replace global linedefs with the split set
    num_linedefs = new_count;
    for (int i = 0; i < new_count; ++i)
        linedefs[i] = new_ld[i];

    printf("World_SplitLinedefsAtVertices: now %d linedefs\n", num_linedefs);
}



// metzler_bsp.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_bsp.h"
#include "metzler_world.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_BSP_NODES      4096
#define MAX_VISIBLE         512
#define MAX_COLLISION_SUBS  128
// NOTE: The maximum temporary buffer size used inside one recursion step of the BSP builder.
//       Limits how many segs can be passed to a single recursive BuildNode() call.
#define LOCAL_MAX_SEGS     1024 // was 8192 BUG too high for Windows Stack! 🪟 + 💥

// Internal storage
static BSPNode g_nodes[MAX_BSP_NODES];
static int     g_num_nodes = 0;

static int g_visible[MAX_VISIBLE];
static int g_visible_count = 0;

static int g_coll_subs[MAX_COLLISION_SUBS];
static int g_coll_sub_count = 0;

// Temporary arrays used during building
static Seg g_tempSegs[LOCAL_MAX_SEGS];
static int g_tempSegCount = 0;

// subsectors[] / num_subsectors / bsp_root are defined in metzler_world.c
extern Subsector subsectors[MAX_SUBSECTORS];
extern int       num_subsectors;
extern BSPNode*  bsp_root;

// Math helpers
static inline float Dot2(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

static inline Vec2 Sub2(Vec2 a, Vec2 b)
{
    Vec2 r = { a.x - b.x, a.y - b.y };
    return r;
}

static inline Vec2 Add2(Vec2 a, Vec2 b)
{
    Vec2 r = { a.x + b.x, a.y + b.y };
    return r;
}

static inline Vec2 Scale2(Vec2 v, float s)
{
    Vec2 r = { v.x * s, v.y * s };
    return r;
}

static inline Vec2 Perp(Vec2 v)
{
    Vec2 r = { -v.y, v.x };
    return r;
}

static inline float Length2(Vec2 v)
{
    return sqrtf(v.x * v.x + v.y * v.y);
}

static inline Vec2 Normalize2(Vec2 v)
{
    float len = Length2(v);
    if (len < 1e-6f) {
        Vec2 z = {0,0};
        return z;
    }
    Vec2 r = { v.x / len, v.y / len };
    return r;
}

// Line classification
typedef enum {
    SIDE_FRONT,
    SIDE_BACK,
    SIDE_STRADDLE,
    SIDE_COLINEAR
} SideType;

static SideType ClassifySeg(const Seg* s, Vec2 p, Vec2 normal)
{
    const float EPS = 1e-4f;

    float d1 = Dot2(Sub2(s->v1, p), normal);
    float d2 = Dot2(Sub2(s->v2, p), normal);

    bool f1 = (d1 >  EPS);
    bool b1 = (d1 < -EPS);
    bool f2 = (d2 >  EPS);
    bool b2 = (d2 < -EPS);

    if (!f1 && !b1 && !f2 && !b2)
        return SIDE_COLINEAR;

    if ((f1 && f2) || (f1 && !b2 && !f2) || (!b1 && !f1 && f2))
        return SIDE_FRONT;

    if ((b1 && b2) || (b1 && !f2 && !b2) || (!f1 && !b1 && b2))
        return SIDE_BACK;

    return SIDE_STRADDLE;
}

// Split a seg by a partition plane
static void SplitSeg(const Seg* s, Vec2 p, Vec2 normal, Seg* out_front, Seg* out_back)
{
    Vec2 a = s->v1;
    Vec2 b = s->v2;

    float da = Dot2(Sub2(a, p), normal);
    float db = Dot2(Sub2(b, p), normal);

    float denom = da - db;
    float t;

    if (fabsf(denom) < 1e-6f) {
        t = 0.5f;
    } else {
        t = da / denom; // correct formula
    }

    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    Vec2 mid = {
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t
    };

    *out_front = *s;
    *out_back  = *s;

    if (da >= 0.0f) {
        out_front->v1 = a;
        out_front->v2 = mid;
        out_back->v1  = mid;
        out_back->v2  = b;
    } else {
        out_front->v1 = mid;
        out_front->v2 = b;
        out_back->v1  = a;
        out_back->v2  = mid;
    }
}


// Leaf creation helper
static int MakeLeaf(Seg* local_segs, int count)
{
    if (count <= 0)
        return -1;

    if (num_subsectors >= MAX_SUBSECTORS)
        return -1;

    if (g_num_nodes >= MAX_BSP_NODES)
        return -1;

    int node_id = g_num_nodes;
    BSPNode* n = &g_nodes[g_num_nodes++];

    n->is_leaf = 1;
    n->subsector_id = num_subsectors++;

    Subsector* ss = &subsectors[n->subsector_id];

    // Allocate room for duplicates (worst case: every seg is two-sided)
    ss->segs = (Seg*)malloc(sizeof(Seg) * count * 2);
    int out_count = 0;

    for (int i = 0; i < count; i++)
    {
        Seg* s = &local_segs[i];

        // Always add the seg as-is
        ss->segs[out_count++] = *s;

        // If two-sided, also add a reversed copy so BOTH sides appear in this leaf
        if (s->is_two_sided)
        {
            Seg dup = *s;

            // Reverse geometry
            Vec2 tmp = dup.v1;
            dup.v1 = dup.v2;
            dup.v2 = tmp;

            // Swap front/back sectors
            Sector* tmpSec = dup.front_sector;
            dup.front_sector = dup.back_sector;
            dup.back_sector = tmpSec;

            // Keep sidedef and linedef the same (DOOM did this too)
            // The renderer will use front_sector to decide which wall parts to draw

            ss->segs[out_count++] = dup;
        }
    }

    ss->num_segs = out_count;
    ss->sector = NULL; // inferred later

    return node_id;
}

static bool ChooseSegSplitter(Seg* local_segs, int count, Vec2* out_p, Vec2* out_normal)
{
    int   best_index = -1;
    int   best_score = 999999;

    for (int i = 0; i < count; i++) {
        Seg* s = &local_segs[i];

        // Skip two-sided (portal) segs as splitters
        if (s->is_two_sided)
            continue;

        Vec2 dir = Sub2(s->v2, s->v1);
        float len = Length2(dir);
        if (len < 1e-4f)
            continue;

        Vec2 normal = Perp(dir);
        normal = Normalize2(normal);

        int splits = 0;
        int front_count = 0;
        int back_count  = 0;

        for (int j = 0; j < count; j++) {
            if (i == j) continue;

            SideType side = ClassifySeg(&local_segs[j], s->v1, normal);

            if (side == SIDE_STRADDLE) {
                splits++;
                front_count++;
                back_count++;
            } else if (side == SIDE_FRONT || side == SIDE_COLINEAR) {
                front_count++;
            } else if (side == SIDE_BACK) {
                back_count++;
            }
        }

        // Reject candidates that don't actually split the set
        if (front_count == 0 || back_count == 0)
            continue;

        if (splits < best_score) {
            best_score = splits;
            best_index = i;
        }
    }

    if (best_index < 0)
        return false;

    Seg* best = &local_segs[best_index];
    Vec2 dir  = Sub2(best->v2, best->v1);
    dir       = Normalize2(dir);

    *out_p      = best->v1;
    *out_normal = Perp(dir);
    return true;
}

// Recursive BSP builder
static int BuildNode(Seg* local_segs, int count)
{
    if (count <= 0)
        return -1;

    // Small sets become leaves
    if (count <= 3)
        return MakeLeaf(local_segs, count);

    Vec2 p, normal;

    // 1) Try seg-based splitter
    bool have_seg_splitter = ChooseSegSplitter(local_segs, count, &p, &normal);

    // 2) If no seg-based splitter works, just make a leaf
    //    (avoids bad splits and infinite recursion)
    if (!have_seg_splitter) {
        return MakeLeaf(local_segs, count);
    }

    Seg front_list[LOCAL_MAX_SEGS];
    Seg back_list[LOCAL_MAX_SEGS];
    int nf = 0, nb = 0;

    for (int i = 0; i < count; i++)
    {
        Seg* s = &local_segs[i];

        SideType side = ClassifySeg(s, p, normal);

        if (side == SIDE_FRONT || side == SIDE_COLINEAR)
        {
            if (nf < LOCAL_MAX_SEGS)
                front_list[nf++] = *s;
        }
        else if (side == SIDE_BACK)
        {
            if (nb < LOCAL_MAX_SEGS)
                back_list[nb++] = *s;
        }
        else // STRADDLE
        {
            Seg f, b;
            SplitSeg(s, p, normal, &f, &b);

            if (Length2(Sub2(f.v2, f.v1)) > 1e-4f && nf < LOCAL_MAX_SEGS)
                front_list[nf++] = f;
            if (Length2(Sub2(b.v2, b.v1)) > 1e-4f && nb < LOCAL_MAX_SEGS)
                back_list[nb++] = b;
        }
    }

    // Degenerate split: no reduction → infinite recursion → make leaf
    if (nf >= count || nb >= count) {
        return MakeLeaf(local_segs, count);
    }

    // Degenerate split: everything went to one side → leaf
    if (nf == 0 || nb == 0)
        return MakeLeaf(local_segs, count);

    if (g_num_nodes >= MAX_BSP_NODES)
        return -1;

    int node_id = g_num_nodes;
    BSPNode* n = &g_nodes[g_num_nodes++];

    n->is_leaf = 0;
    n->point   = p;
    n->normal  = normal;

    n->front = BuildNode(front_list, nf);
    n->back  = BuildNode(back_list, nb);

    return node_id;
}

// Public build entry
void BSP_Build(void)
{

    g_num_nodes = 0;
    g_visible_count = 0;
    num_subsectors = 0;
    bsp_root = NULL;

    g_tempSegCount = World_GetSegs(g_tempSegs, LOCAL_MAX_SEGS);
    if (g_tempSegCount <= 0)
        return;

    int root = BuildNode(g_tempSegs, g_tempSegCount);
    if (root >= 0)
        bsp_root = &g_nodes[root];
}

// Point-in-subsector
int BSP_PointInSubsector(float x, float y)
{
    if (!bsp_root)
        return -1;

    int node = (int)(bsp_root - g_nodes); // root index

    while (1) {
        BSPNode* n = &g_nodes[node];

        if (n->is_leaf)
            return n->subsector_id;

        Vec2 p = { x, y };
        float side = Dot2(Sub2(p, n->point), n->normal);

        node = (side >= 0.0f) ? n->front : n->back;
        if (node < 0)
            return -1;
    }
}

// Visibility traversal
static void WalkNode(int node_index, Vec2 cam_pos)
{
    if (node_index < 0)
        return;

    BSPNode* n = &g_nodes[node_index];

    if (n->is_leaf) {
        if (g_visible_count < MAX_VISIBLE)
            g_visible[g_visible_count++] = n->subsector_id;
        return;
    }

    float side = Dot2(Sub2(cam_pos, n->point), n->normal);

    int first  = (side >= 0.0f) ? n->front : n->back;
    int second = (side >= 0.0f) ? n->back  : n->front;

    WalkNode(first, cam_pos);
    WalkNode(second, cam_pos);
}

void BSP_CollectVisibleSubsectors(Vec2 cam_pos)
{
    g_visible_count = 0;
    if (!bsp_root)
        return;

    int root = (int)(bsp_root - g_nodes);
    WalkNode(root, cam_pos);
}

int BSP_GetVisibleCount(void)
{
    return g_visible_count;
}

int BSP_GetVisibleSubsector(int index)
{
    if (index < 0 || index >= g_visible_count)
        return -1;
    return g_visible[index];
}

// Line-of-sight (stub)
bool BSP_LineOfSight(Vec2 a, Vec2 b)
{
    (void)a;
    (void)b;
    return true;
}

// Circle query for collision
static void WalkNodeCircle(int node_index, Vec2 center, float radius)
{
    if (node_index < 0)
        return;

    BSPNode* n = &g_nodes[node_index];

    if (n->is_leaf)
    {
        if (g_coll_sub_count < MAX_COLLISION_SUBS)
            g_coll_subs[g_coll_sub_count++] = n->subsector_id;
        return;
    }

    float dist = Dot2(Sub2(center, n->point), n->normal);

    if (fabsf(dist) <= radius)
    {
        WalkNodeCircle(n->front, center, radius);
        WalkNodeCircle(n->back,  center, radius);
    }
    else if (dist > 0.0f)
    {
        WalkNodeCircle(n->front, center, radius);
    }
    else
    {
        WalkNodeCircle(n->back, center, radius);
    }
}

void BSP_QueryCircle(Vec2 center, float radius,
                     int* out_ids, int* out_count)
{
    *out_count = 0;

    if (!bsp_root)
        return;

    g_coll_sub_count = 0;

    int root = (int)(bsp_root - g_nodes);
    WalkNodeCircle(root, center, radius);

    int n = g_coll_sub_count;
    for (int i = 0; i < n; i++)
        out_ids[i] = g_coll_subs[i];

    *out_count = n;
}

void BSP_Free(void)
{
    for (int i = 0; i < num_subsectors; i++) {
        if (subsectors[i].segs) {
            free(subsectors[i].segs);
            subsectors[i].segs = NULL;
        }
    }

    num_subsectors = 0;
    g_num_nodes = 0;
    bsp_root = NULL;
}

void Debug_DumpSubsectors(void)
{
    printf("=== subsectors: %d ===\n", num_subsectors);
    for (int i = 0; i < num_subsectors; i++) {
        Subsector* ss = &subsectors[i];
        printf("subsector %d: num_segs=%d, sector=%p\n",
               i, ss->num_segs, (void*)ss->sector);

        for (int j = 0; j < ss->num_segs; j++) {
            Seg* s = &ss->segs[j];
            printf("  seg %2d: (%.1f,%.1f) -> (%.1f,%.1f)  sector=%p  linedef=%p\n",
                   j,
                   (double)s->v1.x, (double)s->v1.y,
                   (double)s->v2.x, (double)s->v2.y,
                   (void*)(s->sidedef ? s->sidedef->sector : NULL),
                   (void*)s->linedef);

        }
    }
}

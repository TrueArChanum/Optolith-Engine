
// metzler_collision.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <math.h>
#include <stdbool.h>

#include "metzler_collision.h"
#include "metzler_actors.h"
#include "metzler_bsp.h"
#include "metzler_player.h"
#include "metzler_world.h"

static inline bool circle_overlap(Vec2 a, float ra, Vec2 b, float rb)
{
    float dx = a.x - b.x;
    float dz = a.y - b.y;
    float r  = ra + rb;
    return (dx*dx + dz*dz) < (r*r);
}

static int already_processed(Linedef** list, int count, Linedef* ld)
{
    for (int i = 0; i < count; i++) {
        if (list[i] == ld)
            return 1;
    }
    return 0;
}

Sector* Collision_GetCurrentSector(float x, float z)
{
    int ss = BSP_PointInSubsector(x, z);
    if (ss < 0) return NULL;
    return subsectors[ss].sector;
}

// Distance from point to segment
static float dist_point_to_segment(Vec2 p, Vec2 a, Vec2 b, Vec2* out_closest)
{
    Vec2 ab = { b.x - a.x, b.y - a.y };
    Vec2 ap = { p.x - a.x, p.y - a.y };

    float ab2 = ab.x*ab.x + ab.y*ab.y;
    float t = 0.0f;

    if (ab2 > 0.0f) {
        t = (ap.x*ab.x + ap.y*ab.y) / ab2;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
    }

    Vec2 closest = {
        a.x + ab.x * t,
        a.y + ab.y * t
    };

    if (out_closest)
        *out_closest = closest;

    float dx = p.x - closest.x;
    float dy = p.y - closest.y;
    return sqrtf(dx*dx + dy*dy);
}

// STEP + CEILING AWARE SOLIDITY CHECK
static bool seg_is_solid_for_step(const Seg* s, const Sector* cur,
                                  float max_step, float eye_height)
{
    // One-sided wall → always solid
    if (!s->back_sector)
        return true;

    const Sector* front = s->front_sector;
    const Sector* back  = s->back_sector;

    // Must be touching this seg from either side
    if (cur != front && cur != back)
        return true;

    // Determine direction of travel
    const Sector* from = cur;
    const Sector* to   = (cur == front) ? back : front;

    float from_floor = from->floor_z;
    float from_ceil  = from->ceil_z;
    float to_floor   = to->floor_z;
    float to_ceil    = to->ceil_z;

    // Step height is still based on sector floors
    float step = to_floor - from_floor;

    // PORTAL OPENING
    // The actual vertical opening is the overlap of both sectors.
    float portal_floor = (from_floor > to_floor) ? from_floor : to_floor;
    float portal_ceil  = (from_ceil  < to_ceil)  ? from_ceil  : to_ceil;

    // If there is no vertical overlap at all, treat as solid.
    if (portal_ceil <= portal_floor)
        return true;

    // Head position when standing in the portal
    float head_y_new = portal_floor + eye_height;

    // Too low opening? Block.
    if (head_y_new > portal_ceil)
        return true;

    // STEP-UP CHECK
    if (step > 0.0f)
    {
        if (step > max_step)
            return true;    // too high → block
        else
            return false;   // small step → passable
    }

    // STEP-DOWN CHECK
    // Step down always allowed (drop), as long as portal opening is tall enough
    return false;
}


bool Collision_CheckCircle(float x, float z, float radius)
{
    Vec2 p = { x, z };

    Sector* cur = Collision_GetCurrentSector(x, z);
    if (!cur) return false;

    int subs[64];
    int sub_count = 0;
    BSP_QueryCircle(p, radius, subs, &sub_count);

    for (int si = 0; si < sub_count; si++)
    {
        Subsector* ss = &subsectors[subs[si]];

        for (int i = 0; i < ss->num_segs; i++)
        {
            Seg* s = &ss->segs[i];

            // ⭐ NEW: accept collision from BOTH sides
            if (s->front_sector != cur && s->back_sector != cur)
                continue;

            // ⭐ NEW: step + ceiling aware solidity
            if (!seg_is_solid_for_step(s, cur, player.def.max_step, player.def.eye_height)) // PLAYER_MAX_STEP, PLAYER_EYE_HEIGHT
                continue;

            Vec2 closest;
            float d = dist_point_to_segment(p, s->v1, s->v2, &closest);

            if (d < radius)
                return true;
        }
    }

    return false;
}

void Collision_ResolveCircle(float* x, float* z, float radius)
{
    Vec2 pos = { *x, *z };

    // Iterate a few times to resolve deep penetration
    for (int iter = 0; iter < 3; iter++)
    {
        Sector* cur = Collision_GetCurrentSector(pos.x, pos.y);
        if (!cur)
            break;

        int subs[64];
        int sub_count = 0;
        BSP_QueryCircle(pos, radius, subs, &sub_count);

        Linedef* processed[128];
        int processed_count = 0;

        for (int si = 0; si < sub_count; si++)
        {
            int id = subs[si];
            if (id < 0 || id >= num_subsectors)
                continue;

            Subsector* ss = &subsectors[id];

            for (int i = 0; i < ss->num_segs; i++)
            {
                Seg* s = &ss->segs[i];

                // ⭐ Accept collision from BOTH sides of the seg
                if (s->front_sector != cur && s->back_sector != cur)
                    continue;

                // ⭐ Step + ceiling aware solidity (PLAYER version)
                if (!seg_is_solid_for_step(s, cur, player.def.max_step, player.def.eye_height)) // PLAYER_MAX_STEP, PLAYER_EYE_HEIGHT
                    continue;

                // Avoid processing the same linedef twice
                Linedef* ld = s->linedef;
                if (ld && already_processed(processed, processed_count, ld))
                    continue;

                if (ld && processed_count < 128)
                    processed[processed_count++] = ld;

                // Distance from circle center to wall segment
                Vec2 closest;
                float d = dist_point_to_segment(pos, s->v1, s->v2, &closest);

                if (d < radius)
                {
                    float push = radius - d;

                    if (d > 0.0001f)
                    {
                        Vec2 n = {
                            (pos.x - closest.x) / d,
                            (pos.y - closest.y) / d
                        };

                        pos.x += n.x * push;
                        pos.y += n.y * push;
                    }
                }
            }
        }
    }

    *x = pos.x;
    *z = pos.y;
}

void Collision_MoveActor(Actor* a, float dx, float dz)
{
    Vec2 pos = { a->pos.x + dx, a->pos.z + dz };
    float radius = a->radius;

    // Per-enemy step + eye height (from EnemyDef)
    float max_step   = (a->def ? a->def->max_step   : a->height * ACTOR_MAX_STEP_FACTOR);
    float eye_height = (a->def ? a->def->eye_height : a->height * 0.9f);

    for (int iter = 0; iter < 3; iter++)
    {
        Sector* cur = Collision_GetCurrentSector(pos.x, pos.y);
        if (!cur) break;

        int subs[64];
        int sub_count = 0;
        BSP_QueryCircle(pos, radius, subs, &sub_count);

        Linedef* processed[128];
        int processed_count = 0;

        for (int si = 0; si < sub_count; si++)
        {
            int id = subs[si];
            if (id < 0 || id >= num_subsectors)
                continue;

            Subsector* ss = &subsectors[id];

            for (int i = 0; i < ss->num_segs; i++)
            {
                Seg* s = &ss->segs[i];

                // Accept collision from either side
                if (s->front_sector != cur && s->back_sector != cur)
                    continue;

                // Step + ceiling aware solidity (per-enemy)
                if (!seg_is_solid_for_step(s, cur, max_step, eye_height))
                    continue;

                Linedef* ld = s->linedef;
                if (ld && already_processed(processed, processed_count, ld))
                    continue;

                if (ld && processed_count < 128)
                    processed[processed_count++] = ld;

                Vec2 closest;
                float d = dist_point_to_segment(pos, s->v1, s->v2, &closest);

                if (d < radius)
                {
                    float push = radius - d;

                    if (d > 0.0001f)
                    {
                        Vec2 n = {
                            (pos.x - closest.x) / d,
                            (pos.y - closest.y) / d
                        };

                        pos.x += n.x * push;
                        pos.y += n.y * push;
                    }
                }
            }
        }
    }

    a->pos.x = pos.x;
    a->pos.z = pos.y;
}

static void resolve_actor_pair(Actor* a, Actor* b)
{
    Vec2 pa = { a->pos.x, a->pos.z };
    Vec2 pb = { b->pos.x, b->pos.z };

    float ra = a->radius;
    float rb = b->radius;

    float dx = pa.x - pb.x;
    float dz = pa.y - pb.y;

    float dist2 = dx*dx + dz*dz;
    float minDist = ra + rb;

    if (dist2 >= minDist * minDist)
        return;

    float dist = sqrtf(dist2);
    if (dist < 0.0001f)
        dist = 0.0001f;

    float overlap = (minDist - dist) * 0.5f;

    float nx = dx / dist;
    float nz = dz / dist;

    // Push both actors apart
    a->pos.x += nx * overlap;
    a->pos.z += nz * overlap;

    b->pos.x -= nx * overlap;
    b->pos.z -= nz * overlap;
}

void Collision_Actors(void)
{
    for (int i = 0; i < num_actors; i++)
    {
        Actor* a = &actors[i];
        Vec2 pa = { a->pos.x, a->pos.z };

        int subs[64];
        int sub_count = 0;
        BSP_QueryCircle(pa, a->radius, subs, &sub_count);

        for (int si = 0; si < sub_count; si++)
        {
            int ss_id = subs[si];
            if (ss_id < 0 || ss_id >= num_subsectors)
                continue;

            for (int j = 0; j < num_actors; j++)
            {
                if (i == j)
                    continue;

                Actor* b = &actors[j];

                if (b->subsector_id != ss_id)
                    continue;

                if (!a->blocking || !b->blocking)
                    continue;

                resolve_actor_pair(a, b);
            }
        }
    }
}

void Collision_PlayerVsActors(void)
{
    Vec2 pp = { player.pos.x, player.pos.z };

    for (int i = 0; i < num_actors; i++)
    {
        Actor* a = &actors[i];
        if (!a->blocking)
            continue;

        Vec2 pa = { a->pos.x, a->pos.z };

        float dx = pp.x - pa.x;
        float dz = pp.y - pa.y;

        float dist2 = dx*dx + dz*dz;
        float minDist = player.def.radius + a->radius;  // PLAYER_RADIUS

        if (dist2 >= minDist * minDist)
            continue;

        float dist = sqrtf(dist2);
        if (dist < 0.0001f) dist = 0.0001f;

        float overlap = (minDist - dist) * 0.5f;
        float nx = dx / dist;
        float nz = dz / dist;

        // Push both apart
        player.pos.x += nx * overlap;
        player.pos.z += nz * overlap;

        a->pos.x -= nx * overlap;
        a->pos.z -= nz * overlap;
    }
}


// metzler_weapons.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <math.h>
#include <float.h>

#include "metzler_weapons.h"
#include "metzler_actors.h"
#include "metzler_player.h"
#include "metzler_world.h"
#include "metzler_sound_events.h"

// 💥 muzzle flash state
bool g_muzzle_flash = false;
float g_muzzle_timer = 0.0f;

static const float MUZZLE_FLASH_TIME = 0.03f; // 30 ms

// Weapon constants
static const float PLAYER_FIRE_COOLDOWN   = 0.100f;
static const float PLAYER_HITSCAN_RANGE   = 100.0f;
static const int   PLAYER_HITSCAN_DAMAGE  = 10;

const float        ENEMY_ATTACK_COOLDOWN  = 1.0f; // used in update_enemy() State machine.
const float        ENEMY_MELEE_RANGE      = 2.5f;
static const int   ENEMY_MELEE_DAMAGE     = 10;

// Internal state
float g_fire_cooldown = 0.0f; // used in HUD.c

// Ray vs segment intersection
static bool ray_segment_intersect(
    float ox, float oz,
    float dx, float dz,
    Vec2 a, Vec2 b,
    float* out_t)
{
    float x1 = ox;
    float y1 = oz;
    float x2 = ox + dx;
    float y2 = oz + dz;

    float x3 = a.x;
    float y3 = a.y;
    float x4 = b.x;
    float y4 = b.y;

    float denom = (x1-x2)*(y3-y4) - (y1-y2)*(x3-x4);
    if (fabsf(denom) < 0.00001f)
        return false;

    float t = ((x1-x3)*(y3-y4) - (y1-y3)*(x3-x4)) / denom;
    float u = -((x1-x2)*(y1-y3) - (y1-y2)*(x1-x3)) / denom;

    if (t >= 0 && t <= 1 && u >= 0 && u <= 1)
    {
        if (out_t)
            *out_t = t;
        return true;
    }

    return false;
}

// TODO 2.5D HACK to hit all heights...
// Raycast actors (circle intersection); NOTE: hitscan is purely 2D
static Actor* raycast_actor(
    float ox, float oz,
    float dx, float dz,
    float max_dist,
    float* out_t)
{
    Actor* best = NULL;
    float best_t = max_dist;

    for (int i = 0; i < num_actors; i++)
    {
        Actor* a = &actors[i];
        if (a->type == ACTOR_PLAYER)
            continue;

        float px = a->pos.x - ox;
        float pz = a->pos.z - oz;

        float proj = px*dx + pz*dz;
        if (proj < 0 || proj > best_t)
            continue;

        float cx = ox + dx * proj;
        float cz = oz + dz * proj;

        float dx2 = a->pos.x - cx;
        float dz2 = a->pos.z - cz;

        float dist2 = dx2*dx2 + dz2*dz2;
        float r = a->radius;

        if (dist2 <= r*r)
        {
            best = a;
            best_t = proj;
        }
    }

    if (out_t)
        *out_t = best_t;

    return best;
}

static Linedef* raycast_wall(
    float ox, float oz,
    float dx, float dz,
    float max_dist,
    float* out_t)
{
    Linedef* best = NULL;
    float best_t = max_dist;

    for (int i = 0; i < num_linedefs; i++)
    {
        Linedef* ld = &linedefs[i];

        // Skip non-blocking walls (portals, open passages)
        if (!ld->blocks_shots)
            continue;

        float t;
        if (ray_segment_intersect(ox, oz, dx * max_dist, dz * max_dist,
            ld->v1, ld->v2, &t))
        {
            float dist = t * max_dist;
            if (dist < best_t)
            {
                best_t = dist;
                best = ld;
            }
        }
    }

    if (out_t)
        *out_t = best_t;

    return best;
}

// NOTE: "camera forward vector" and "gameplay forward vector" were using different coordinate conventions, so the camera was looking one way while the hitscan ray was shooting in another.
static void hitscan_fire(void)
{
    float yaw = g_cam.angle;

    // Crucial HACK REAL camera forward (opposite of view-matrix forward)
    float dx = sinf(yaw);
    float dz = cosf(yaw);

    float gun_offset = player.def.radius + 0.05f;
    float ox = player.pos.x + dx * gun_offset;
    float oz = player.pos.z + dz * gun_offset;

    float len = sqrtf(dx*dx + dz*dz);
    dx /= len;
    dz /= len;

    float t_actor, t_wall;

    Actor*  hit_actor = raycast_actor(ox, oz, dx, dz, PLAYER_HITSCAN_RANGE, &t_actor);
    Linedef* hit_wall = raycast_wall(ox, oz, dx, dz, PLAYER_HITSCAN_RANGE, &t_wall);

    if (hit_actor && (!hit_wall || t_actor < t_wall))
    {
        hit_actor->health -= PLAYER_HITSCAN_DAMAGE;
        SoundEvents_Play(SND_ENEMY_HIT);
        return;
    }

    if (hit_wall)
        return;

}

// Player firing
void Weapons_Fire(void)
{
    if (g_fire_cooldown > 0.0f)
        return;

    g_fire_cooldown = PLAYER_FIRE_COOLDOWN;
    // 🔊 play pistol sound
    SoundEvents_Play(SND_PISTOL_FIRE);

    g_muzzle_flash = true;
    g_muzzle_timer = MUZZLE_FLASH_TIME;

    hitscan_fire();
}

// Enemy melee attack
void Weapons_EnemyMeleeAttack(Actor* enemy)
{
    float dx = player.pos.x - enemy->pos.x;
    float dz = player.pos.z - enemy->pos.z;

    float dist2 = dx*dx + dz*dz;

    if (dist2 <= ENEMY_MELEE_RANGE * ENEMY_MELEE_RANGE)
    {
        //printf("Enemy melee hit! dist=%.2f\n", (double)sqrtf(dist2));
        player.health -= ENEMY_MELEE_DAMAGE;
        SoundEvents_Play(SND_ENEMY_HIT);
    }
}

// Update (cooldowns & muzzle flash)
void Weapons_Update(float dt)
{
    if (g_fire_cooldown > 0.0f)
        g_fire_cooldown = fmaxf(0.0f, g_fire_cooldown - dt);

    if (g_muzzle_flash)
    {
        g_muzzle_timer -= dt;
        if (g_muzzle_timer <= 0.0f)
        {
            g_muzzle_flash = false;
            g_muzzle_timer = 0.0f;
        }
    }
}


// metzler_physics.c TODO

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_physics.h"
#include "metzler_collision.h"
#include "metzler_types.h"
#include "metzler_actors.h"
#include "metzler_player.h"


// Physics constants
static const float GRAVITY  = -9.8f;
static const float FRICTION = 8.0f;

// Apply friction to horizontal velocity
static void apply_friction(Vec3* vel, float dt)
{
    vel->x -= vel->x * FRICTION * dt;
    vel->z -= vel->z * FRICTION * dt;
}

// Apply gravity to vertical velocity

// TODO not used yet...
static inline void apply_gravity(Vec3* vel, float dt)
{
    vel->y += GRAVITY * dt;
}

// Integrate actor movement (AI-driven)
static void integrate_actor(Actor* a, float dt)
{
    // Vertical physics (if used)
    // apply_gravity(&a->vel, dt);

    // Horizontal friction
    apply_friction(&a->vel, dt);

    // Move with collision
    float dx = a->vel.x * dt;
    float dz = a->vel.z * dt;

    Collision_MoveActor(a, dx, dz);

    // Vertical movement (if used)
    // a->pos.y += a->vel.y * dt;
}

// Integrate player movement (vertical only)
// Horizontal movement is handled in Player_Update()
static void integrate_player(Player* p, float dt)
{
    // TODO:
    (void)p;
    (void)dt;

    // Vertical physics (optional)
    // apply_gravity(&p->vel, dt);
    // p->pos.y += p->vel.y * dt;

    // Horizontal friction (optional)
    // apply_friction(&p->vel, dt);
}

// Public API
void Physics_Update(float dt)
{
    integrate_player(&player, dt);

    for (int i = 0; i < num_actors; i++)
    {
        Actor* a = &actors[i];
        if (a->type == ACTOR_PLAYER)
            continue;

        integrate_actor(a, dt);
    }

    // actor vs actor collision
    Collision_Actors();
    Collision_PlayerVsActors();
}


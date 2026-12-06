
// metzler_actors.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <string.h>
#include <math.h>

#include "metzler_actors.h"
#include "metzler_bsp.h"
#include "metzler_collision.h"
#include "metzler_player.h"
#include "metzler_weapons.h"
#include "metzler_world.h"

// Global actor storage
#define MAX_ACTORS 128

Actor actors[MAX_ACTORS];
int num_actors = 0;
static EnemyDef g_enemy_defs[ENEMY_MAX_TYPES];

// Init / Shutdown
void Actors_Init(void)
{
    memset(actors, 0, sizeof(actors));
    num_actors = 0;

    g_enemy_defs[ENEMY_IMP] = (EnemyDef){
        .name       = "Imp",
        .radius     = 1.2f,
        .height     = 2.3f,
        .health     = 50,
        .speed      = 4.0f,
        .eye_height = 2.3f * 0.9f,
        .max_step   = 2.1f * ACTOR_MAX_STEP_FACTOR,
        .sprites    = &g_imp_sprites,
    };
}

void Actors_Shutdown(void)
{
    num_actors = 0;
}

// Height logic (same rules as player)
static void Actor_UpdateHeight(Actor* a)
{
    int ss = BSP_PointInSubsector(a->pos.x, a->pos.z);
    if (ss < 0)
        return;

    Sector* sec = subsectors[ss].sector;
    if (!sec)
        return;

    float floor_z = sec->floor_z;
    float ceil_z  = sec->ceil_z;

    float eye_height = a->height;
    float head_y     = floor_z + eye_height;

    // Ceiling block
    if (head_y > ceil_z)
    {
        float max_y = ceil_z - eye_height;
        if (max_y < floor_z)
            a->pos.y = floor_z;   // crushed or blocked
        else
            a->pos.y = max_y;
    }
    else
    {
        a->pos.y = floor_z;
    }

    a->subsector_id = ss;
}

// Step-aware movement (same logic as Player_Update)
void Actor_MoveWithStep(Actor* a, float dx, float dz, float max_step)
{
    float old_x = a->pos.x;
    float old_z = a->pos.z;

    Sector* old_sec = Collision_GetCurrentSector(old_x, old_z);
    if (!old_sec)
        return;

    float new_x = old_x + dx;
    float new_z = old_z + dz;

    // 2D wall collision
    Collision_ResolveCircle(&new_x, &new_z, a->radius);

    Sector* new_sec = Collision_GetCurrentSector(new_x, new_z);
    if (!new_sec)
        return;

    float old_floor = old_sec->floor_z;
    float new_floor = new_sec->floor_z;
    float new_ceil  = new_sec->ceil_z;

    float step = new_floor - old_floor;

    float head_y_new = new_floor + a->height;
    if (head_y_new > new_ceil)
        return; // ceiling too low

        // Step-up
    if (step > 0.0f)
    {
        if (step > max_step)
            return; // too high
        // small step allowed
        a->pos.x = new_x;
        a->pos.z = new_z;
        a->pos.y = new_floor;
    }
    // Step-up
    if (step > 0.0f)
    {
        if (step > max_step)
            return; // too high
        a->pos.x = new_x;
        a->pos.z = new_z;
        a->pos.y = new_floor;
    }
    // Step-down or same height
    else
    {
        a->pos.x = new_x;
        a->pos.z = new_z;
        a->pos.y = new_floor;
    }

        a->subsector_id = BSP_PointInSubsector(a->pos.x, a->pos.z);
}

Actor* Actor_SpawnEnemy(float x, float y, float z, EnemyKind kind)
{
    if (num_actors >= MAX_ACTORS)
        return NULL;

    Actor* a = &actors[num_actors++];
    memset(a, 0, sizeof(Actor));

    a->pos.x = x;
    a->pos.y = y;
    a->pos.z = z;

    a->type = ACTOR_ENEMY;
    a->kind = kind;
    a->def  = &g_enemy_defs[kind];

    a->radius  = a->def->radius;
    a->height  = a->def->height;
    a->health  = a->def->health;
    a->speed   = a->def->speed;
    a->blocking = true;

    a->sprites    = a->def->sprites;
    a->state      = ENEMY_IDLE;
    a->anim       = &a->sprites->walk[DIR_F];
    a->anim_frame = 0;
    a->anim_time  = 0.0f;

    a->mode       = ENEMY_MODE_WANDER;
    a->mode_timer = 4.0f;
    a->wander_dx  = 0.0f;
    a->wander_dz  = 1.0f;

    a->think_timer  = 0.0f;
    a->attack_timer = 0.0f;

    a->subsector_id = BSP_PointInSubsector(a->pos.x, a->pos.z);

    printf("Spawned %s at (%.2f, %.2f, %.2f)\n",
           a->def->name,
           (double)x, (double)y, (double)z);

    return a;
}

// Generic actor spawn (player, projectiles, etc.)
Actor* Actor_Spawn(float x, float y, float z, ActorType type)
{
    Actor* a = &actors[num_actors++];
    memset(a, 0, sizeof(Actor));

    a->pos.x = x;
    a->pos.y = y;
    a->pos.z = z;
    a->type  = type;

    a->subsector_id = BSP_PointInSubsector(x, z);

    return a;
}

static void update_enemy(Actor* a, float dt)
{
    // Vector to player
    float dx = player.pos.x - a->pos.x;
    float dz = player.pos.z - a->pos.z;
    float dist_to_player = sqrtf(dx*dx + dz*dz);
    if (dist_to_player < 0.0001f)
        dist_to_player = 0.0001f;

    // Mode switching (wander <-> chase)
    a->mode_timer -= dt;
    if (a->mode_timer <= 0.0f) {
        if (a->mode == ENEMY_MODE_WANDER) {
            a->mode       = ENEMY_MODE_CHASE;
            a->mode_timer = 4.0f;
        } else {
            a->mode       = ENEMY_MODE_WANDER;
            a->mode_timer = 4.0f;
        }
    }

    // Movement + facing by mode
    if (a->mode == ENEMY_MODE_WANDER) {
        // pick a random direction every second
        a->think_timer -= dt;
        if (a->think_timer <= 0.0f) {
            //float angle = ((float)rand() / (float)RAND_MAX) * 2.0f * M_PI;
            float angle = ((float)rand() / (float)RAND_MAX) * (2.0f * (float)M_PI);
            a->wander_dx = sinf(angle);
            a->wander_dz = cosf(angle);
            a->think_timer = 1.0f;
        }

        // face wander direction
        a->angle = atan2f(a->wander_dx, a->wander_dz);

        Actor_MoveWithStep(a,
                           a->wander_dx * a->speed * dt,
                           a->wander_dz * a->speed * dt,
                           player.def.max_step);
    }
    else if (a->mode == ENEMY_MODE_CHASE) {
        float ndx = dx / dist_to_player;
        float ndz = dz / dist_to_player;

        // face the player
        a->angle = atan2f(dx, dz);

        if (dist_to_player > ENEMY_MELEE_RANGE * 0.99f) {
            Actor_MoveWithStep(a,
                               ndx * a->speed * dt,
                               ndz * a->speed * dt,
                               player.def.max_step);
        }
    }

    // Direction index for sprites (based on enemy angle vs player)
    int dir = metzler_compute_dir(a->angle, dx, dz);

    // State machine: animations + attack
    switch (a->state)
    {
        case ENEMY_IDLE:
            if (dist_to_player < 10.0f) {
                a->state      = ENEMY_WALK;
                a->anim       = &a->sprites->walk[dir];
                a->anim_frame = 0;
                a->anim_time  = 0.0f;
            }
            break;

        case ENEMY_WALK:
            // Mode-specific logic
            if (a->mode == ENEMY_MODE_WANDER) {
                // wander-specific logic TODO
                (void)0; // wander branch placeholder
            }
            else {
                // chase-specific logic TODO
                (void)1; // chase branch placeholder
            }
            // Shared animation assignment
            a->anim = &a->sprites->walk[dir];

            if (dist_to_player < ENEMY_MELEE_RANGE) {
                a->state      = ENEMY_ATTACK;
                a->anim       = &a->sprites->attack[dir];
                a->anim_frame = 0;
                a->anim_time  = 0.0f;
                a->attack_timer = 0.0f;
            }
            break;

        case ENEMY_ATTACK:
            a->anim = &a->sprites->attack[dir];

            // Melee timing + cooldown
            a->attack_timer -= dt;
            if (a->attack_timer <= 0.0f) {
                Weapons_EnemyMeleeAttack(a);
                a->attack_timer = ENEMY_ATTACK_COOLDOWN;
            }

            if (a->anim_frame >= a->anim->frame_count - 1) {
                a->state      = ENEMY_WALK;
                a->anim       = &a->sprites->walk[dir];
                a->anim_frame = 0;
                a->anim_time  = 0.0f;
            }
            break;

        case ENEMY_PAIN:
            a->anim = &a->sprites->pain[DIR_F];
            if (a->anim_time > 0.3f) {
                a->state      = ENEMY_WALK;
                a->anim       = &a->sprites->walk[dir];
                a->anim_frame = 0;
                a->anim_time  = 0.0f;
            }
            break;

        case ENEMY_DEATH:
            a->anim  = &a->sprites->death;
            a->vel.x = 0.0f;
            a->vel.z = 0.0f;
            if (a->anim_frame >= a->anim->frame_count - 1)
                a->anim_frame = a->anim->frame_count - 1;
        break;

        case ENEMY_GIB:
            a->anim = &a->sprites->gib;
            if (a->anim_frame >= a->anim->frame_count - 1)
                a->anim_frame = a->anim->frame_count - 1;
        break;
    }
}

static void update_projectile(Actor* a, float dt)
{
    float dx = cosf(a->angle) * a->speed * dt;
    float dz = sinf(a->angle) * a->speed * dt;

    Collision_MoveActor(a, dx, dz);
    Actor_UpdateHeight(a);
}

void Actors_Update(float dt)
{
    for (int i = 0; i < num_actors; i++)
    {
        Actor* a = &actors[i];

        // Death handling: if health <= 0 and not yet in death state, switch
        if (a->health <= 0 && a->state != ENEMY_DEATH && a->state != ENEMY_GIB)
        {
            a->state      = ENEMY_DEATH;
            a->anim       = &g_imp_sprites.death;
            a->anim_frame = 0;
            a->anim_time  = 0.0f;
        }

        // Advance animation if we have one
        if (a->anim && a->anim->frame_count > 0)
        {
            a->anim_time += dt;

            if (a->anim_time >= a->anim->frame_time)
            {
                a->anim_time -= a->anim->frame_time;
                a->anim_frame++;

                if (a->state == ENEMY_DEATH || a->state == ENEMY_GIB)
                {
                    if (a->anim_frame >= a->anim->frame_count)
                        a->anim_frame = a->anim->frame_count - 1;
                }
                else
                {
                    if (a->anim_frame >= a->anim->frame_count)
                        a->anim_frame = 0;
                }
            }
        }

        // Optional: actually remove dead enemies after death anim finished
        if ((a->state == ENEMY_DEATH || a->state == ENEMY_GIB) &&
            a->anim && a->anim_frame >= a->anim->frame_count - 1)
        {
            // Example: remove immediately
            actors[i] = actors[num_actors - 1];
            num_actors--;
            i--;
            continue;
        }

        switch (a->type)
        {
            case ACTOR_ENEMY:
                update_enemy(a, dt);
                break;

            case ACTOR_PROJECTILE:
                update_projectile(a, dt);
                break;

            default:
                break;
        }

        Actor_UpdateHeight(a);
    }
}

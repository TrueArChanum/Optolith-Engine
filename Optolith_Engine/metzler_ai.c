
// metzler_ai.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/*
void AI_UpdateImp(Actor* a, float dt, float dx, float dz, float dist)
{
    // Mode switching
    a->mode_timer -= dt;
    if (a->mode_timer <= 0.0f) {
        a->mode = (a->mode == ENEMY_MODE_WANDER)
        ? ENEMY_MODE_CHASE
        : ENEMY_MODE_WANDER;
        a->mode_timer = 4.0f;
    }

    if (a->mode == ENEMY_MODE_WANDER)
    {
        a->think_timer -= dt;
        if (a->think_timer <= 0.0f) {
            float angle = ((float)rand() / (float)RAND_MAX) * (2.0f * (float)M_PI);
            a->wander_dx = sinf(angle);
            a->wander_dz = cosf(angle);
            a->think_timer = 1.0f;
        }

        a->move_dx = a->wander_dx;
        a->move_dz = a->wander_dz;
        a->angle = atan2f(a->wander_dx, a->wander_dz);
    }
    else // CHASE
    {
        float ndx = dx / dist;
        float ndz = dz / dist;

        a->move_dx = ndx;
        a->move_dz = ndz;
        a->angle = atan2f(dx, dz);
    }
}

void AI_UpdateEnemy(Actor* a, float dt)
{
    float dx = player.pos.x - a->pos.x;
    float dz = player.pos.z - a->pos.z;
    float dist = sqrtf(dx*dx + dz*dz);

    if (dist < 0.0001f)
        dist = 0.0001f;

    switch (a->kind)
    {
        case ENEMY_IMP:
            AI_UpdateImp(a, dt, dx, dz, dist);
            break;

            // future enemies...
    }
}


Modify Game_Update():
AI_Update(dt);
Actors_Update(dt);


Clean out this:
static void update_enemy(Actor* a, float dt)
{
    // AI already decided movement direction
    Actor_MoveWithStep(a,
                       a->move_dx * a->speed * dt,
                       a->move_dz * a->speed * dt,
                       player.def.max_step);

    float dx = player.pos.x - a->pos.x;
    float dz = player.pos.z - a->pos.z;
    float dist = sqrtf(dx*dx + dz*dz);

    int dir = metzler_compute_dir(a->angle, dx, dz);

    switch (a->state)
    {
        case ENEMY_IDLE:
            if (dist < 10.0f) {
                a->state = ENEMY_WALK;
                a->anim  = &a->sprites->walk[dir];
            }
            break;

        case ENEMY_WALK:
            a->anim = &a->sprites->walk[dir];

            if (dist < ENEMY_MELEE_RANGE) {
                a->state = ENEMY_ATTACK;
                a->anim  = &a->sprites->attack[dir];
                a->attack_timer = 0.0f;
            }
            break;

        case ENEMY_ATTACK:
            a->anim = &a->sprites->attack[dir];
            a->attack_timer -= dt;

            if (a->attack_timer <= 0.0f) {
                Weapons_EnemyMeleeAttack(a);
                a->attack_timer = ENEMY_ATTACK_COOLDOWN;
            }

            if (a->anim_frame >= a->anim->frame_count - 1) {
                a->state = ENEMY_WALK;
                a->anim  = &a->sprites->walk[dir];
            }
            break;

            // ... pain, death, gib unchanged ...
    }
}
*/


/*
// NOTE: CODE NOT USED YET
void AI_UpdateEnemy(Actor* a, float dt)
{
    float dx = player.pos.x - a->pos.x;
    float dz = player.pos.z - a->pos.z;

    float dist_sq = dx*dx + dz*dz;
    float dist = sqrtf(dist_sq);
    if (dist < 0.0001f)
        return;

    float ndx = dx / dist;
    float ndz = dz / dist;

    // Face the player – SAME convention as player movement:
    // angle 0 → +Z, atan2(dx, dz)
    a->angle = atan2f(dx, dz);

    // Attack cooldown only
    if (dist <= 2.5f) // ENEMY_MELEE_RANGE
    {
        a->think_timer -= dt;
        if (a->think_timer <= 0.0f) {
            Weapons_EnemyMeleeAttack(a);
            a->think_timer = ENEMY_ATTACK_COOLDOWN;
        }
    }
}

// NOTE: CODE NOT USED YET
// Update all AI (called once per frame)
void AI_Update(float dt)
{
    for (int i = 0; i < num_actors; i++)
    {
        Actor* a = &actors[i];

        if (a->type == ACTOR_ENEMY)
            AI_UpdateEnemy(a, dt);
    }
}
*/


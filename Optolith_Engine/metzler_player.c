
// metzler_player.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <math.h>
#include "metzler_player.h"
#include "frame_time.h"
#include "metzler_actors.h"
#include "metzler_bsp.h"
#include "metzler_collision.h"
#include "metzler_sound_events.h"
#include "metzler_weapons.h"

Player player;

// Movement constants
static const float MOVE_SPEED       = 8.0f;   // forward/back
static const float STRAFE_SPEED     = 6.0f;   // left/right
static const float TURN_SPEED       = 2.5f;   // radians/sec
static const float SPRINT_MULT      = 2.0f;
static const float ROLL_SPRINT_MULT = 1.8f;
const float        PLAYER_RADIUS    = 1.2f;

// Rolling

/*

TODO
instead of a constant 1 sec movement towards the roll dir; make it in steps;
fast inital (simulating the "jump towards the floor"); then a brief pause in the "middle" of the rol;
the fast exit (going back into standard position)

TODO invulnerable not "hooked in yet"!

TODO Weapon bob should be set to "hide" while doing a FORWARD/BACKWARD roll
*/

// Melee
/* TODO
Directional melee swings (left/right/up)

Combo system (1‑2‑3 chain)

Charged melee attack
*/

// TODO many hardcoded magic numbers -> fix!
RollState g_roll = {0};
// Tunables
static const float ROLL_DURATION     = 1.0f;
static const float ROLL_COOLDOWN     = 1.0f;  // TODO, idk if i like the fumble stuff....?
static const float ROLL_SPEED        = 10.0f;   // faster than walk
static const float ROLL_CAM_ANGLE    = 2.0f * 3.14159265f; // full 360 over duration

//static const float FUMBLE_SHAKE_TIME = 0.3f;  // NOTE: de-activated for now...

TapKeyState keyA, keyD, keyW, keyS;
const float DOUBLE_TAP_MAX           = 0.25f; // seconds        TODO adjust

static const float PLAYER_MELEE_COOLDOWN = 0.25f;
static const float PLAYER_MELEE_RANGE    = 3.0f;
static const float PLAYER_MELEE_DAMAGE   = 5;
static const float PLAYER_MELEE_LUNGE    = 15.0f;   // units per second
static const float PLAYER_MELEE_TIME     = 0.25f;  // animation duration

void Roll_InputBeginFrame(void)
{
    keyA.pressed_this_frame = false;
    keyD.pressed_this_frame = false;
    keyW.pressed_this_frame = false;
    keyS.pressed_this_frame = false;
}

void Roll_Update(float dt)
{
    // Cooldown tick
    if (!g_roll.active && g_roll.cooldown > 0.0f) {
        g_roll.cooldown -= dt;
        if (g_roll.cooldown < 0.0f) g_roll.cooldown = 0.0f;
    }

    if (!g_roll.active) {
        g_cam.roll = 0.0f;
        player.invulnerable = false;
        return;
    }

    g_roll.timer += dt;
    float t = g_roll.timer / g_roll.duration;
    if (t > 1.0f) t = 1.0f;

    // Sprint makes rolls longer
    float roll_speed = ROLL_SPEED * (player.sprinting ? ROLL_SPRINT_MULT : 1.0f);

    // Default: invuln only for real rolls
    player.invulnerable = g_roll.invulnerable;

    switch (g_roll.type) {
        case ROLL_LEFT:
        case ROLL_RIGHT: {
            // 1) Auto-move sideways
            float dir = (g_roll.type == ROLL_LEFT) ? -1.0f : 1.0f;

            float rx =  cosf(player.angle);
            float rz = -sinf(player.angle);

            float move_x = rx * dir * roll_speed * dt;
            float move_z = rz * dir * roll_speed * dt;

            float new_x = player.pos.x + move_x;
            float new_z = player.pos.z + move_z;

            Collision_ResolveCircle(&new_x, &new_z, PLAYER_RADIUS);

            // Keep same sector logic as Player_Update, or reuse it
            Sector* sec = Collision_GetCurrentSector(new_x, new_z);
            if (sec) {
                float floor = sec->floor_z;
                float eye   = player.def.eye_height;
                float head_y = floor + eye;
                float ceil  = sec->ceil_z;

                if (head_y <= ceil) {
                    player.pos.x = new_x;
                    player.pos.z = new_z;
                    player.pos.y = head_y;
                }
            }

            // 2) Camera roll over full 360°
            float angle = ROLL_CAM_ANGLE * t;
            if (g_roll.type == ROLL_RIGHT)
                angle = -angle;

            g_cam.pos   = player.pos;
            g_cam.angle = player.angle; // yaw stays same
            g_cam.roll  = angle;
        } break;

        case ROLL_FORWARD:
        case ROLL_BACKWARD: {

            // 1) Move forward/back using camera-correct forward vector
            float fx = -sinf(player.angle);   // camera forward.x
            float fz = -cosf(player.angle);   // camera forward.z

            float move_x = fx * g_roll.dir_sign * roll_speed * dt;
            float move_z = fz * g_roll.dir_sign * roll_speed * dt;

            float new_x = player.pos.x + move_x;
            float new_z = player.pos.z + move_z;

            Collision_ResolveCircle(&new_x, &new_z, PLAYER_RADIUS);

            Sector* sec = Collision_GetCurrentSector(new_x, new_z);
            if (sec) {
                float floor = sec->floor_z;
                float eye   = player.def.eye_height;
                float head_y = floor + eye;
                float ceil  = sec->ceil_z;

                if (head_y <= ceil) {
                    player.pos.x = new_x;
                    player.pos.z = new_z;
                    player.pos.y = head_y;
                }
            }

            // 2) CAMERA PITCH (front/back flip)
            float pitch_angle = (3.14159265f * 2.0f) * t * g_roll.dir_sign;

            g_cam.pos   = player.pos;
            g_cam.angle = player.angle;
            g_cam.pitch = pitch_angle;
            g_cam.roll  = 0.0f; // no sideways roll here
        } break;

        case ROLL_FUMBLE: {

            float phase = t;
            float base = 0.0f;

            if (phase < 0.5f) {
                float k = phase / 0.5f;
                base = (3.14159265f * 0.5f) * k;          // tilt to 90°
            } else {
                float k = (phase - 0.5f) / 0.5f;
                base = (3.14159265f * 0.5f) * (1.0f - k); // tilt back
            }

            float shake = 0.03f * sinf(g_frame_time.ticks * 80.0f);

            g_cam.pos   = player.pos;
            g_cam.angle = player.angle + shake;

            // LEFT / RIGHT fumble → roll
            if (g_roll.axis == ROLL_LEFT || g_roll.axis == ROLL_RIGHT) {
                g_cam.roll = base * g_roll.dir_sign;
                g_cam.pitch = 0.0f;
            }
            // FORWARD / BACKWARD fumble → pitch
            else if (g_roll.axis == ROLL_FORWARD || g_roll.axis == ROLL_BACKWARD) {
                g_cam.pitch = base * g_roll.dir_sign;
                g_cam.roll = 0.0f;
            }

            player.invulnerable = false;
        } break;

        default:
            break;
    }

    // End of roll
    if (g_roll.timer >= g_roll.duration) {
        g_roll.active       = false;
        g_cam.roll          = 0.0f;
        g_cam.pitch         = 0.0f;
        player.invulnerable = false;
    }
}

void Try_Start_Roll(RollType type, float now)
{
    (void)now;

    // 1)
    switch (type) {
        case ROLL_LEFT:      g_roll.dir_sign = -1.0f; break;
        case ROLL_RIGHT:     g_roll.dir_sign = +1.0f; break;

        case ROLL_FORWARD:   g_roll.dir_sign = -1.0f; break; // tilt DOWN
        case ROLL_BACKWARD:  g_roll.dir_sign = +1.0f; break; // tilt UP

        default:
            g_roll.dir_sign = +1.0f;
            break;
    }

    // 2) If already rolling, ignore new roll attempts
    if (g_roll.active)
        return;

    // 3) Cooldown → ignore roll attempt (no fumble)
    if (g_roll.cooldown > 0.0f) {
        return;
    }

//    // 3) Cooldown → FUMBLE roll NOTE: de-activated for now...
//    if (g_roll.cooldown > 0.0f) {
//        g_roll.active       = true;
//        g_roll.type         = ROLL_FUMBLE;
//        g_roll.timer        = 0.0f;
//        g_roll.duration     = FUMBLE_SHAKE_TIME;
//        g_roll.invulnerable = false;
//        g_roll.axis         = type;
//
//        SoundEvents_Play(SND_FUMBLE);
//
//        return;
//    }

    // 4) Start REAL roll
    g_roll.active       = true;
    g_roll.type         = type;
    g_roll.timer        = 0.0f;
    g_roll.duration     = ROLL_DURATION;
    g_roll.invulnerable = true;
    g_roll.cooldown     = ROLL_COOLDOWN;
    g_roll.axis         = type;   // Store which axis the fumble should use

    // dir_sign already set above ... DO NOT override it here

    SoundEvents_Play(SND_ROLL);
}

void Player_Init(void)
{
    player.def.radius     = 1.2f;
    player.def.height     = 1.6f;
    player.def.eye_height = 1.6f;
    player.def.max_step   = 1.5f;

    player.pos.x = -10.0f;
    player.pos.z = 0.0f;

    player.pos.y = player.def.eye_height;

    player.vel = (Vec3){0,0,0};
    player.angle = 0;
    player.pitch = 0;
    player.health = 100;
    player.armor = 0;

    player.invulnerable = false; // "i-frames" while Rolling
    player.sprinting    = false;
    player.footstep_timer = 0.0f;

    player.melee_cooldown = 0.0f;
    player.melee_active   = false;
    player.melee_timer    = 0.0f;
    player.melee_camera_active = false;

}

static Vec2 g_wish_move = {0,0};

void player_move_forward(float dt)
{
    float fx =  sinf(player.angle);
    float fz =  cosf(player.angle);

    float speed = MOVE_SPEED * (player.sprinting ? SPRINT_MULT : 1.0f);

    g_wish_move.x += fx * speed * dt;
    g_wish_move.y += fz * speed * dt;
}

void player_move_backward(float dt)
{
    float fx =  sinf(player.angle);
    float fz =  cosf(player.angle);

    float speed = MOVE_SPEED * (player.sprinting ? SPRINT_MULT : 1.0f);

    g_wish_move.x -= fx * speed * dt;
    g_wish_move.y -= fz * speed * dt;
}

void player_strafe_right(float dt)
{
    float rx =  cosf(player.angle);
    float rz = -sinf(player.angle);

    float speed = STRAFE_SPEED * (player.sprinting ? SPRINT_MULT : 1.0f);

    g_wish_move.x += rx * speed * dt;
    g_wish_move.y += rz * speed * dt;
}

void player_strafe_left(float dt)
{
    float rx =  cosf(player.angle);
    float rz = -sinf(player.angle);

    float speed = STRAFE_SPEED * (player.sprinting ? SPRINT_MULT : 1.0f);

    g_wish_move.x -= rx * speed * dt;
    g_wish_move.y -= rz * speed * dt;
}

void player_turn_left(float dt)
{
    player.angle -= TURN_SPEED * dt;
}

void player_turn_right(float dt)
{
    player.angle += TURN_SPEED * dt;
}

void player_fire_weapon(void)
{
    Weapons_Fire();
}

//   COLLISION + UPDATE
void Player_ResolveCollision(void)
{
    Collision_ResolveCircle(&player.pos.x, &player.pos.z, PLAYER_RADIUS);
}

// HEAD BOB + WOBBLE
static void Player_UpdateHeadBob(float dt)
{
    bool moving = (fabsf(g_wish_move.x) > 0.001f ||
    fabsf(g_wish_move.y) > 0.001f);

    if (moving) {
        float freq = player.sprinting ? 1.6f : 0.6f;
        float amp  = player.sprinting ? 0.06f : 0.035f;

        g_cam.bob_timer += dt * freq;

        float t = g_cam.bob_timer * 6.28318f; // 2π

        // Smooth sine blend
        float smooth = sinf(t) * 0.5f + sinf(t * 0.5f) * 0.5f;

        // Vertical bob
        g_cam.bob_amount = smooth * amp;

        // Horizontal sway (∞ pattern)
        g_cam.wobble_amount = sinf(t * 2.0f) * (amp * 0.4f);

    } else {
        g_cam.bob_amount = 0.0f;
        g_cam.wobble_amount = 0.0f;
        g_cam.bob_timer = 0.0f;
    }
}

// FOOTSTEPS
static void play_footstep(bool sprinting)
{
    int volume = sprinting ? MIX_MAX_VOLUME : (MIX_MAX_VOLUME * 60) / 100;

    // Sprint = heavier, wider stereo
    Uint8 pan = sprinting ? 180 : 230;

    play_sound_with_volume_and_pan("footsteps", volume, pan, pan);
}

static void Player_UpdateFootsteps(float dt)
{
    float move_len = sqrtf(g_wish_move.x * g_wish_move.x +
    g_wish_move.y * g_wish_move.y);

    if (move_len > 0.01f) {
        float interval = player.sprinting ? 0.25f : 0.45f;
        player.footstep_timer += dt;

        if (player.footstep_timer >= interval) {
            player.footstep_timer = 0.0f;
            play_footstep(player.sprinting);
        }
    } else {
        player.footstep_timer = 0.0f;
    }
}

static void Player_MeleeHit(float ox, float oz)
{
    float yaw = player.angle;

    float dx = sinf(yaw);
    float dz = cosf(yaw);

    Actor* best = NULL;
    float best_dist = PLAYER_MELEE_RANGE;

    for (int i = 0; i < num_actors; i++)
    {
        Actor* a = &actors[i];
        if (a->type == ACTOR_PLAYER)
            continue;

        float px = a->pos.x - ox;
        float pz = a->pos.z - oz;

        float dist = sqrtf(px*px + pz*pz);
        if (dist > best_dist)
            continue;

        float dot = (px*dx + pz*dz) / dist;

        //if (dot < 0.0f) continue;  // 90° cone
        if (dot < -1.0f) continue;   // always false → full 180° cone

        //printf("MELEE candidate %d: dist=%.2f dot=%.2f\n", i, (double)dist, (double)dot);

        best = a;
        best_dist = dist;
    }

    if (!best) {
        //printf("MELEE MISS\n");
        SoundEvents_Play(SND_MELEE_MISS);
        return;
    }

    //printf("MELEE HIT actor at dist=%.2f\n", (double)best_dist);
    best->health -= PLAYER_MELEE_DAMAGE;
    SoundEvents_Play(SND_ENEMY_HIT);
}

void Player_MeleeAttack(void)
{
    if (player.melee_cooldown > 0.0f)
        return;

    player.melee_cooldown = PLAYER_MELEE_COOLDOWN;
    player.melee_active   = true;
    player.melee_timer    = 0.0f;

    player.melee_camera_active = true;

    SoundEvents_Play(SND_MELEE_SWING);
}

void Player_Update(float dt)
{
    // 1) compute desired horizontal position from input
    float new_x = player.pos.x + g_wish_move.x;
    float new_z = player.pos.z + g_wish_move.y;

    // 2) HEAD BOB + WOBBLE
    Player_UpdateHeadBob(dt);

    // 3) FOOTSTEPS
    Player_UpdateFootsteps(dt);

    // reset for next frame
    g_wish_move.x = 0.0f;
    g_wish_move.y = 0.0f;

    // 3.5) MELEE COOLDOWN
    if (player.melee_cooldown > 0.0f)
        player.melee_cooldown = fmaxf(0.0f, player.melee_cooldown - dt);

    // 4) MELEE UPDATE
    if (player.melee_active)
    {
        player.melee_timer += dt;

        // 1) Lunge forward
        float fx = sinf(player.angle);
        float fz = cosf(player.angle);

        float lunge = PLAYER_MELEE_LUNGE * dt;
        new_x += fx * lunge;
        new_z += fz * lunge;

        // 2) Camera smash animation (like fumble)
        float t = player.melee_timer / PLAYER_MELEE_TIME;
        if (t > 1.0f) t = 1.0f;

        float smash = sinf(t * 3.14159f); // smooth in/out
        g_cam.pitch = smash * 0.3f;      // downward smash
        g_cam.roll  = -smash * 0.1f;       // slight tilt
        // SWING SHAKE
        g_cam.melee_shake = -smash * 0.02f;

        g_cam.angle = player.angle + g_cam.melee_shake;

        // 3) Hit detection (only once)
        if (player.melee_timer >= PLAYER_MELEE_TIME * 0.5f &&
            player.melee_timer - dt < PLAYER_MELEE_TIME * 0.5f)
        {
            //Player_MeleeHit();
            Player_MeleeHit(new_x, new_z);

        }

        // 4) End melee
        if (player.melee_timer >= PLAYER_MELEE_TIME)
        {
            player.melee_camera_active = false;
            player.melee_active = false;
            g_cam.pitch = 0.0f;
            g_cam.roll  = 0.0f;
            g_cam.melee_shake = 0.0f;

        }
    }

    // 5) resolve horizontal movement
    Collision_ResolveCircle(&new_x, &new_z, PLAYER_RADIUS);

    // 6) find sector at the resolved position
    Sector* sec = Collision_GetCurrentSector(new_x, new_z);
    if (!sec) return;

    float floor = sec->floor_z;
    float ceil  = sec->ceil_z;
    float eye   = player.def.eye_height;
    float head_y = floor + eye;

    if (head_y > ceil) return;

    // 7) commit final position
    player.pos.x = new_x;
    player.pos.z = new_z;
    player.pos.y = head_y;

    // 8) update subsector id
    player.subsector_id = BSP_PointInSubsector(player.pos.x, player.pos.z);
}

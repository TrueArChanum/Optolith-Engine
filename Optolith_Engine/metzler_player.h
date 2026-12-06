
// metzler_player.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"

// Player lifecycle
void Player_Init(void);
void Player_Update(float dt);
void Player_ResolveCollision(void);

// Movement API (called from Game_Update)
void player_move_forward(float dt);
void player_move_backward(float dt);
void player_strafe_left(float dt);
void player_strafe_right(float dt);

void player_turn_left(float dt);
void player_turn_right(float dt);

void player_fire_weapon(void);
void Player_MeleeAttack(void);

// Global player instance
extern Player player;

// Rolling
typedef enum {
    ROLL_NONE,
    ROLL_LEFT,
    ROLL_RIGHT,
    ROLL_FORWARD,
    ROLL_BACKWARD,
    ROLL_FUMBLE
} RollType;

typedef struct {
    bool     active;
    RollType type;
    float    timer;        // time since roll started
    float    duration;     // usually 1.0f
    float    cooldown;     // remaining cooldown after a successful roll
    bool     invulnerable; // current frame invuln
    float    dir_sign;     // +1 or -1
    RollType axis;
} RollState;

typedef struct {
    float last_press_time;
    bool  pressed_this_frame;
} TapKeyState;

extern RollState g_roll;

extern TapKeyState keyA, keyD, keyW, keyS;
extern const float DOUBLE_TAP_MAX;

void Roll_InputBeginFrame(void);
void Roll_Update(float dt);
void Try_Start_Roll(RollType type, float now);


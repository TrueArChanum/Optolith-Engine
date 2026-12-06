
// metzler_weapons.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"

void Weapons_Update(float dt);
void Weapons_Fire(void);
void Weapons_EnemyMeleeAttack(Actor* enemy);

extern const float ENEMY_ATTACK_COOLDOWN;
extern const float ENEMY_MELEE_RANGE;

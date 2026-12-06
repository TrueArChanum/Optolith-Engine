
//  xp_system.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef XP_SYSTEM_H
#define XP_SYSTEM_H

#include <stdint.h>

typedef struct GameState GameState;
typedef struct Kaempfer Kaempfer;

// 🎚️ Configuration
enum {  BASE_XP             = 50,   // Base XP multiplier
        MAX_LEVEL           = 20,   // Level cap
        MAX_STAT            =  8,   // Stat max cap
        XP_DECAY_THRESHOLD  = 10,   // Number of same kills before decay starts
        XP_DECAY_STEP       = 20    // Percentage XP reduction per threshold
};

// 📈 XP curve
uint32_t xp_for_next_level(uint8_t level);

// 🏆 XP gain & level-up
bool add_xp(GameState* state, Kaempfer* hero, uint32_t xp_gained);

void apply_level_up_bonus(Kaempfer* hero);

void grant_xp_for_kill(GameState* state, Kaempfer* killer, Kaempfer* victim);

// 📉 XP reduction for repeated kills (optional)
uint32_t calc_xp_reward_with_decay(uint32_t base_xp, uint16_t kill_count);

#endif // XP_SYSTEM_H

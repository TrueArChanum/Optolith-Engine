
//  xp_system.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "SDL_colors.h"
#include "gold_system.h"
#include "xp_system.h"
#include "log.h"

uint32_t xp_for_next_level(uint8_t level) {
    if (level >= MAX_LEVEL) return UINT32_MAX;
    return (BASE_XP * level * (level - 1)) + BASE_XP; // starts at 50 XP for level 2
}

bool add_xp(GameState* state, Kaempfer* hero, uint32_t xp_gained) {

    if (!hero || hero->level >= MAX_LEVEL) return false;

    hero->xp += xp_gained;

    char xp_msg[32];
    snprintf(xp_msg, sizeof(xp_msg), "+%u XP", xp_gained);

    spawn_colored_floating_text(hero->position.x, hero->position.y - TILE_SIZE, xp_msg, COLOR_XP_GREEN);

    bool leveled_up = false;

    while (hero->xp >= xp_for_next_level(hero->level) &&
        hero->level < MAX_LEVEL) {
        hero->xp -= xp_for_next_level(hero->level);
    hero->level++;
    apply_level_up_bonus(hero);
    leveled_up = true;

    char msg[64];
    snprintf(msg, sizeof(msg), "%s reached level %d!", hero->name, hero->level);
    log_message(msg);
    play_sound_near_player(state, hero->position.x, hero->position.y, "level_up");

        }

        return leveled_up;
}

void apply_level_up_bonus(Kaempfer* hero) {
    if (!hero) return;

    // 🎁 Simple balanced upgrade — modify as desired
    if (hero->Kraft < MAX_STAT)            hero->Kraft++;
    if (hero->Geschwindigkeit < MAX_STAT)  hero->Geschwindigkeit++;
    if (hero->Waffenfertigkeit < MAX_STAT) hero->Waffenfertigkeit++;
}
// TODO not implemented yet...
uint32_t calc_xp_reward_with_decay(uint32_t base_xp, uint16_t kill_count) {
    uint8_t decay_steps = kill_count / XP_DECAY_THRESHOLD;
    uint32_t xp = base_xp;

    for (uint8_t i = 0; i < decay_steps; ++i) {
        xp -= (xp * XP_DECAY_STEP) / 100;
        if (xp < 1) return 1;
    }

    return (xp < 1) ? 1 : xp;
}

void grant_xp_for_kill(GameState* state, Kaempfer* killer, Kaempfer* victim) {
    if (!killer || killer == victim || killer->istTot || killer->istBewusstlos) {
        log_message("No XP granted — killer is incapacitated.");
        return;
    }

    uint32_t base_xp = victim->xp_reward;
    uint32_t gained_xp = calc_xp_reward_with_decay(base_xp, 0);

    add_xp(state, killer, gained_xp);

    char xp_msg[128];
    snprintf(xp_msg, sizeof(xp_msg), "XP granted to %s for kill.", killer->name ? killer->name : "Unknown");
    log_message(xp_msg);
}


// wurm_achievements.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "wurm_achievements.h"
#include "steam_wrapper.h"
#include <stdbool.h>
#include <string.h>

static bool ach_unlocked_cache[16] = { false };

bool ach_mark_unlocked(const char* id) {
    static const char* ids[16] = {
        ACH_FIRST_BITE,
        ACH_GROWING_APPETITE,
        ACH_MAP_EXPLORER,
        ACH_ICE_COLD_REFLEXES,
        ACH_PANIC_ADDICT,
        ACH_UNTOUCHABLE,
        ACH_LABYRINTH_SPRINTER,
        ACH_PACED_PREDATOR,
        ACH_APEX_PREDATOR,
        ACH_SKILL_ISSUE,
        ACH_LONGEST_LUNCH,
        ACH_ESCAPE_ARTIST,
        ACH_SPEED_DEMON,
        ACH_DUELIST,
        ACH_PERFECT_RUN,
        ACH_PUZZLE_SOLVER
    };

    for (int i = 0; i < 16; i++) {
        if (strcmp(id, ids[i]) == 0) {
            if (ach_unlocked_cache[i])
                return false; // already unlocked
            ach_unlocked_cache[i] = true;
            return true; // first time
        }
    }
    return true; // unknown ID, allow
}


typedef struct {
    int calories_total;
    int panic_triggers;
    int food_eaten_30s;
    int maze_times_under_60;
    int maps_completed;
    int maps_completed_no_panic;
    int fresser_no_life_loss;
    bool used_ai_agent;
    bool boss_defeated;
    bool boss_defeated_big;
    float session_time;
    float food_timer;
    int food_counter;
} AchState;

static AchState ach = {0};

void ach_reset_session(void) {
    ach.calories_total = 0;
    ach.panic_triggers = 0;
    ach.food_eaten_30s = 0;
    ach.maze_times_under_60 = 0;
    ach.maps_completed = 0;
    ach.maps_completed_no_panic = 0;
    ach.fresser_no_life_loss = 1;
    ach.used_ai_agent = false;
    ach.boss_defeated = false;
    ach.boss_defeated_big = false;
    ach.session_time = 0.0f;
    ach.food_timer = 0.0f;
    ach.food_counter = 0;
}

void ach_add_calories(int amount) {
    ach.calories_total += amount;

    if (ach.calories_total >= 100)
        steam_unlock_achievement(ACH_FIRST_BITE);

    if (ach.calories_total >= 40000)
        steam_unlock_achievement(ACH_GROWING_APPETITE);
}

void ach_trigger_panic(void) {
    ach.panic_triggers++;

    if (ach.panic_triggers >= 50)
        steam_unlock_achievement(ACH_PANIC_ADDICT);
}

void ach_recover_from_panic(float remaining_time) {
    if (remaining_time < 0.2f)
        steam_unlock_achievement(ACH_ESCAPE_ARTIST);
}

void ach_map_completed(bool is_maze, float time_sec, bool entered_panic) {
    ach.maps_completed++;

    if (!entered_panic) {
        ach.maps_completed_no_panic++;

        steam_unlock_achievement(ACH_ICE_COLD_REFLEXES);
    }

    if (ach.maps_completed >= 21)
        steam_unlock_achievement(ACH_MAP_EXPLORER);

    if (ach.maps_completed_no_panic >= 21)
        steam_unlock_achievement(ACH_UNTOUCHABLE);

    if (is_maze && time_sec < 60.0f) {
        ach.maze_times_under_60++;

        if (ach.maze_times_under_60 >= 10)
            steam_unlock_achievement(ACH_LABYRINTH_SPRINTER);
    }
}

void ach_fresser_life_lost(void) {
    ach.fresser_no_life_loss = 0;
}

void ach_fresser_map_completed(void) {
    if (ach.fresser_no_life_loss)
        steam_unlock_achievement(ACH_PACED_PREDATOR);
}

void ach_boss_defeated(int segments) {
    steam_unlock_achievement(ACH_DUELIST);

    if (segments >= 12)
        steam_unlock_achievement(ACH_APEX_PREDATOR);
}

void ach_player_died(float time_alive) {
    if (time_alive < 3.0f)
        steam_unlock_achievement(ACH_SKILL_ISSUE);
}

void ach_update(float dt) {
    ach.session_time += dt;

    if (ach.session_time >= 1800.0f)
        steam_unlock_achievement(ACH_LONGEST_LUNCH);

    // ⭐ 30-second food window
    ach.food_timer += dt;

    if (ach.food_timer >= 30.0f) {
        ach.food_timer = 0.0f;
        ach.food_counter = 0;
    }
}

void ach_food_eaten_in_30s(int count) {
    ach.food_counter += count;

    if (ach.food_counter >= 100)
        steam_unlock_achievement(ACH_SPEED_DEMON);
}

void ach_got_extra_life(void) {
    steam_unlock_achievement(ACH_PERFECT_RUN);
}

void ach_used_ai(void) {
    ach.used_ai_agent = true;
}

void ach_maze_completed_no_ai(void) {
    if (!ach.used_ai_agent)
        steam_unlock_achievement(ACH_PUZZLE_SOLVER);
}

bool ach_did_enter_panic(void) {
    return ach.panic_triggers > 0;
}

void ach_reset_map_flags(void) {
    ach.panic_triggers = 0;
    ach.used_ai_agent = false;
}



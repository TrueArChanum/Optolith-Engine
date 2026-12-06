
// wurm_achievements.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef ACHIEVEMENTS_H
#define ACHIEVEMENTS_H

#define ACH_FIRST_BITE          "ACH_FIRST_BITE"
#define ACH_GROWING_APPETITE    "ACH_GROWING_APPETITE"
#define ACH_MAP_EXPLORER        "ACH_MAP_EXPLORER"
#define ACH_ICE_COLD_REFLEXES   "ACH_ICE_COLD_REFLEXES"
#define ACH_PANIC_ADDICT        "ACH_PANIC_ADDICT"
#define ACH_UNTOUCHABLE         "ACH_UNTOUCHABLE"
#define ACH_LABYRINTH_SPRINTER  "ACH_LABYRINTH_SPRINTER"
#define ACH_PACED_PREDATOR      "ACH_PACED_PREDATOR"
#define ACH_APEX_PREDATOR       "ACH_APEX_PREDATOR"
#define ACH_SKILL_ISSUE         "ACH_SKILL_ISSUE"
#define ACH_LONGEST_LUNCH       "ACH_LONGEST_LUNCH"
#define ACH_ESCAPE_ARTIST       "ACH_ESCAPE_ARTIST"
#define ACH_SPEED_DEMON         "ACH_SPEED_DEMON"
#define ACH_DUELIST             "ACH_DUELIST"
#define ACH_PERFECT_RUN         "ACH_PERFECT_RUN"
#define ACH_PUZZLE_SOLVER       "ACH_PUZZLE_SOLVER"

#ifdef __cplusplus
extern "C" {
    #endif

    #include <stdbool.h>

    bool ach_mark_unlocked(const char* id);

    void ach_reset_session(void);
    void ach_add_calories(int amount);
    void ach_trigger_panic(void);
    void ach_recover_from_panic(float remaining_time);
    void ach_map_completed(bool is_maze, float time_sec, bool entered_panic);
    void ach_fresser_life_lost(void);
    void ach_fresser_map_completed(void);
    void ach_boss_defeated(int segments);
    void ach_player_died(float time_alive);
    void ach_update(float dt);
    void ach_food_eaten_in_30s(int count);
    void ach_got_extra_life(void);
    void ach_used_ai(void);
    void ach_maze_completed_no_ai(void);
    bool ach_did_enter_panic(void);
    void ach_reset_map_flags(void);

    #ifdef __cplusplus
}
#endif

#endif



/*
|Hex| ID                     | Display Name         | Description                                            |
|---|---                  ---|---                ---|---                                                  ---|
| 0 | ACH_FIRST_BITE         | First Bite           | Score your first 100 Calories.                         | ✅
| 1 | ACH_GROWING_APPETITE   | Growing Appetite     | Reach 40,000 Calories.                                 | ✅
| 2 | ACH_MAP_EXPLORER       | Map Explorer         | Complete all 21 maps at least once.                    | ✅
| 3 | ACH_ICE_COLD_REFLEXES  | Ice Cold Reflexes    | Complete any map without entering Panic Mode.          | ✅
| 4 | ACH_PANIC_ADDICT       | Panic Addict         | Trigger Panic Mode 50 times in any map.                | ✅
| 5 | ACH_UNTOUCHABLE        | Untouchable          | Complete all 21 maps without ever entering Panic Mode. | ✅
| 6 | ACH_LABYRINTH_SPRINTER | Labyrinth Sprinter   | Complete all 10 maze maps in under 60 seconds each.    | ✅
| 7 | ACH_PACED_PREDATOR     | Paced Predator       | Complete a Fresser map without losing a Life.          | ✅
| 8 | ACH_APEX_PREDATOR      | Apex Predator        | Defeat a boss worm with 12+ body segments.             | ✅
| 9 | ACH_SKILL_ISSUE        | Skill Issue          | Die within the first 3 seconds of a map.               | ✅
| A | ACH_LONGEST_LUNCH      | The Longest Lunch    | Play for 30 minutes in a single session.               | ✅
| B | ACH_ESCAPE_ARTIST      | Escape Artist        | Recover from Panic Mode with <0.2 seconds remaining.   | ✅
| C | ACH_SPEED_DEMON        | Speed Demon          | Eat 100 food items in under 30 seconds.                | ✅
| D | ACH_DUELIST            | Duelist              | Defeat your first boss snake.                          | ✅
| E | ACH_PERFECT_RUN        | Perfect Run          | Get an Extra Life in Fresser maps.                     | ✅
| F | ACH_PUZZLE_SOLVER      | Puzzle Solver        | Complete any maze map without using any AI Agent.      | ✅
*/



/*
 *
⭐ 1. Reset achievements locally

Windows:
Steam\userdata\<your_steam_id>\<app_id>\remote\

Linux (Arch btw 😉):
~/.local/share/Steam/userdata/<your_steam_id>/<app_id>/remote/

✔ Quit your game
✔ Quit Steam completely
✔ Delete the stats files
stats.bin
stats.vdf
✔ Restart Steam
✔ Launch your game again

or ⭐ 2. Reset achievements programmatically via e.g. F7 Key

if (debug_mode && key_pressed(KEY_F12)) {
    SteamUserStats()->ResetAllStats(true);
    SteamUserStats()->StoreStats();
}
⚠️ Remove this before shipping.
*
*/


// kingdom_game.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include <SDL2/SDL_pixels.h>
#include <stdbool.h>

// Resources
typedef enum {
    RES_POPULATION,
    RES_HAPPINESS,
    RES_GOLD,
    RES__COUNT
} KingdomResource;

// NPC identifiers (used by your rendering layer)
typedef enum {
    NPC_NONE = 0,
    NPC_GRANDMA,
    NPC_WITCH,
    NPC_THIEF,
    NPC_LIFE_DELETER,
    NPC__COUNT
} KingdomNPC;

typedef struct {
    bool circus_active;
    int  circus_days_left;

    bool haunting_active;
    int  haunting_days_left;

    bool festival_today;
    int  festival_days_left;

    bool life_deleter_threat;
    int  life_deleter_days_left;
} KingdomModifiers;

// Core kingdom state
typedef struct {
    int population;
    int happiness;
    int gold;
    int day;

    unsigned int flags;   // bit flags for story arcs

    int daily_pop_change;
    int daily_hap_change;
    int daily_gold_change;

    int natural_pop_change;

    int pending_pop_change;
    int pending_hap_change;
    int pending_gold_change;

    // NEW: last choice deltas (for visual feedback)
    int last_delta[RES__COUNT];
    int last_daily_delta[RES__COUNT];   // used for floating text

    float hours; // time within the current day (0–24)
    const char* pending_daily_report; // NULL if no report waiting

    const struct Event* current_event;
    bool awaiting_choice;
    float next_event_delay;

    // Buffs/Debuffs
    KingdomModifiers mods;

    bool day_just_ended;

} KingdomState;

// Effects applied by YES/NO
typedef struct {
    int delta[RES__COUNT];   // [POP, HAP, GOLD]
} KingdomEffect;

// Event conditions
typedef enum {
    COND_FLAG_SET,
    COND_FLAG_NOT_SET,
    COND_RES_AT_LEAST,
    COND_DAY_AT_LEAST,
    COND_MODIFIER_SET,
    COND_MODIFIER_NOT_SET
} ConditionType;

typedef struct {
    ConditionType type;
    KingdomResource res;   // only used for RES_AT_LEAST
    int value;             // flag bit or threshold
} KingdomCondition;

typedef enum {
    MOD_CIRCUS,
    MOD_HAUNTING,
    MOD_FESTIVAL,
    MOD_LIFE_DELETER,
    MOD__COUNT
} ModifierID;

// Logic ops (story progression)
typedef enum {
    LOGIC_SET_FLAG,
    LOGIC_CLEAR_FLAG,
    LOGIC_SET_MODIFIER,
    LOGIC_CLEAR_MODIFIER
} LogicType;

typedef struct {
    LogicType type;
    unsigned int bit;   // for flags
    int mod_id;         // for modifiers
} LogicOp;

// Event definition
typedef struct Event {
    const char* id;
    int npc_id;

    const char* text; // first line
    const char* followup_text; // second line (optional)

    KingdomCondition* conditions;
    int condition_count;

    KingdomEffect yes_effect;
    KingdomEffect no_effect;

    LogicOp* yes_ops;
    int yes_op_count;

    LogicOp* no_ops;
    int no_op_count;
} Event;

// API
void kingdom_init(KingdomState* k);
void kingdom_update(KingdomState* k, float dt);
void kingdom_choose(KingdomState* k, bool yes);

const Event* kingdom_get_current_event(const KingdomState* k);

void kingdom_run_night_phase(KingdomState* k);

SDL_Color kingdom_get_day_night_overlay_from_hours(float hours);

extern Event g_all_events[];
extern const int g_all_event_count;

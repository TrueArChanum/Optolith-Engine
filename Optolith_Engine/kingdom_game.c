
// kingdom_game.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "kingdom_game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//  EVENTS flags
#define FLAG_CIRCUS_SEEN_TODAY          (1 << 0)
#define FLAG_HAUNTING_SEEN_TODAY        (1 << 1)
#define FLAG_LIFE_DELETER_SEEN_TODAY    (1 << 0)

// Grandma flags
#define FLAG_GRANDMA_MET         (1u << 0)
#define FLAG_GRANDMA_HELPED      (1u << 1)
#define FLAG_GRANDMA_BAKERY      (1u << 2)
#define FLAG_GRANDMA_BAKERY_DONE (1u << 3)

// Internal helpers
static void apply_effect(KingdomState* k, const KingdomEffect* e) {
    k->population += e->delta[RES_POPULATION];
    k->happiness  += e->delta[RES_HAPPINESS];
    k->gold       += e->delta[RES_GOLD];

    k->daily_pop_change += e->delta[RES_POPULATION];
    k->daily_hap_change += e->delta[RES_HAPPINESS];
    k->daily_gold_change += e->delta[RES_GOLD];

    // remember last applied effect
    for (int i = 0; i < RES__COUNT; ++i) {
        k->last_delta[i] = e->delta[i];
    }
}

static void run_logic_ops(KingdomState* k, const LogicOp* ops, int count) {
    for (int i = 0; i < count; ++i) {

        switch (ops[i].type) {

            // FLAG LOGIC (existing)
            case LOGIC_SET_FLAG:
                k->flags |= ops[i].bit;
                break;

            case LOGIC_CLEAR_FLAG:
                k->flags &= ~ops[i].bit;
                break;

            // MODIFIER LOGIC
            case LOGIC_SET_MODIFIER:
                switch (ops[i].mod_id) {
                    case MOD_CIRCUS:
                        k->mods.circus_active = true;
                        k->mods.circus_days_left = 7 + (rand() % 8); // 7–14 days
                        break;

                    case MOD_HAUNTING:
                        k->mods.haunting_active = true;
                        k->mods.haunting_days_left = 5 + (rand() % 6); // 5–10 days
                        break;

                    case MOD_FESTIVAL:
                        k->mods.festival_today = true;
                        k->mods.festival_days_left = 1; // Birthday party
                        break;

                    case MOD_LIFE_DELETER:
                        k->mods.life_deleter_threat = true;
                        k->mods.life_deleter_days_left = 64; // or until defeated in the "main_game"
                        break;

                    default:
                        break;
                }
                break;

                    case LOGIC_CLEAR_MODIFIER:
                        switch (ops[i].mod_id) {
                            case MOD_CIRCUS:
                                k->mods.circus_active = false;
                                break;

                            case MOD_HAUNTING:
                                k->mods.haunting_active = false;
                                break;

                            case MOD_FESTIVAL:
                                k->mods.festival_today = false;
                                break;

                            case MOD_LIFE_DELETER:
                                k->mods.life_deleter_threat = false;
                                break;

                            default:
                                break;
                        }
                        break;
        }
    }
}

static bool check_conditions(const KingdomState* k, const Event* e) {
    for (int i = 0; i < e->condition_count; ++i) {
        const KingdomCondition* c = &e->conditions[i];

        switch (c->type) {

            case COND_FLAG_SET:
                if (!(k->flags & c->value)) return false;
                break;

            case COND_FLAG_NOT_SET:
                if (k->flags & c->value) return false;
                break;

            case COND_RES_AT_LEAST: {
                int val = 0;
                switch (c->res) {
                    case RES_POPULATION: val = k->population; break;
                    case RES_HAPPINESS:  val = k->happiness;  break;
                    case RES_GOLD:       val = k->gold;       break;
                    default: break;
                }
                if (val < c->value) return false;
            } break;

                    case COND_DAY_AT_LEAST:
                        if (k->day < c->value) return false;
                        break;

                    case COND_MODIFIER_SET: {
                        bool active = false;
                        switch (c->value) {
                            case MOD_CIRCUS:        active = k->mods.circus_active;         break;
                            case MOD_HAUNTING:      active = k->mods.haunting_active;       break;
                            case MOD_FESTIVAL:      active = k->mods.festival_today;        break;
                            case MOD_LIFE_DELETER:  active = k->mods.life_deleter_threat;   break;
                        }
                        if (!active) return false;
                    } break;

                            case COND_MODIFIER_NOT_SET: {
                                bool active = false;
                                switch (c->value) {
                                    case MOD_CIRCUS:        active = k->mods.circus_active;         break;
                                    case MOD_HAUNTING:      active = k->mods.haunting_active;       break;
                                    case MOD_FESTIVAL:      active = k->mods.festival_today;        break;
                                    case MOD_LIFE_DELETER:  active = k->mods.life_deleter_threat;   break;
                                }
                                if (active) return false;
                            } break;
        }
    }
    return true;
}

// Event selection
static const Event* pick_event(KingdomState* k) {
    const Event* pool[256];
    int count = 0;

    for (int i = 0; i < g_all_event_count; ++i) {
        if (check_conditions(k, &g_all_events[i])) {
            pool[count++] = &g_all_events[i];
        }
    }

    if (count == 0)
        return NULL;

    return pool[rand() % count];
}

// Public AP

// TODO population distribution:
// 1 = Hero (fix, lower limit)
// 1 = Advisor (the "last" NPC to leave town, if things go wrong...)
// every 10 population:
// 1 unique Vendor (Add +1 house per unique Vendor (max 10 houses))
// 4 named Villagers
// 5 named Animals
// TODO LATER: "connect" to main_game; e.g. spawn one NPC if population grows;

void kingdom_init(KingdomState* k) {
    memset(k, 0, sizeof(*k));

    k->population = 10;      // 3xAnimals+4xVillagers+Hero+Advisor+Vendor; (only Hero left = gameover: "ur alone")
    k->happiness  = 100;
    k->gold       = 2000;    // TODO LATER:  connect to main_game "player_gold"
    k->day        = 1;

    memset(&k->mods, 0, sizeof(k->mods));

    k->pending_daily_report = NULL;

    k->current_event = NULL;
    k->awaiting_choice = false;
    k->next_event_delay = 0.0f; // no longer used, but kept for now
    k->day_just_ended = false;

}

void kingdom_update(KingdomState* k, float dt) {

    (void)dt;

    // already have an event or waiting on a choice → do nothing
    if (k->awaiting_choice || k->current_event)
        return;

    k->current_event = pick_event(k);
    if (!k->current_event) {
        return;
    }

    // ⭐ IMPORTANT: do NOT set awaiting_choice here
    // The dialog system will set it AFTER follow-up text is shown.
    k->awaiting_choice = false;
}
// TODO could be removed and replaced with: w->report_active = true;
static const char* kingdom_daily_report(KingdomState* k) {
    static char buf[32];
    snprintf(buf, sizeof(buf), "DAY_%d", k->day - 1);
    return buf;
}

static void kingdom_apply_day_modifiers(KingdomState* k) {

    // Reset pending modifier effects
    k->pending_hap_change = 0;
    k->pending_pop_change = 0;
    k->pending_gold_change = 0;

    // CIRCUS
    if (k->mods.circus_active) {
        k->pending_hap_change += 3;
        k->mods.circus_days_left--;
        if (k->mods.circus_days_left <= 0)
            k->mods.circus_active = false;
    }

    // HAUNTING
    if (k->mods.haunting_active) {
        k->pending_hap_change -= 2;
        k->mods.haunting_days_left--;
        if (k->mods.haunting_days_left <= 0)
            k->mods.haunting_active = false;
    }

    // FESTIVAL
    if (k->mods.festival_today) {
        k->pending_hap_change += 5;
        k->mods.festival_today = false;
    }

    // LIFE DELETER
    if (k->mods.life_deleter_threat) {
        k->pending_pop_change -= 1;
        k->pending_hap_change -= 1;
        k->mods.life_deleter_days_left--;
        if (k->mods.life_deleter_days_left <= 0)
            k->mods.life_deleter_threat = false;
    }
}

// 🌱 Hybrid growth
static void kingdom_apply_population_growth(KingdomState* k) {

    int dh = k->daily_hap_change;
    int base = 0;

    // 1. Mood-based base growth
    if (dh >= 6) {
        base = +2;   // ecstatic
    }
    else if (dh >= 3) {
        base = +1;   // happy
    }
    else if (dh > -3) {
        base = 0;    // uneasy
    }
    else if (dh > -6) {
        base = -1;   // sad
    }
    else {
        base = -2;   // despair
    }

    // 2. Absolute happiness bonus
    int bonus = 0;

    if (k->happiness >= 200) {
        bonus = +3;
    }
    else if (k->happiness >= 150) {
        bonus = +2;
    }
    else if (k->happiness >= 100) {
        bonus = +1;
    }
    else if (k->happiness >= 75) {
        bonus = 0;
    }
    else if (k->happiness >= 50) {
        bonus = -1;
    }
    else {
        bonus = -2;
    }

    // 3. Final natural population change
    k->natural_pop_change = base + bonus;

    // Clamp
    if (k->natural_pop_change > 3)  k->natural_pop_change = 3;
    if (k->natural_pop_change < -3) k->natural_pop_change = -3;
}

void kingdom_choose(KingdomState* k, bool yes) {

    if (!k->awaiting_choice || !k->current_event)
        return;

    const Event* e = k->current_event;
    const KingdomEffect* eff = yes ? &e->yes_effect : &e->no_effect;
    const LogicOp* ops = yes ? e->yes_ops : e->no_ops;
    int op_count = yes ? e->yes_op_count : e->no_op_count;

    // Apply resource changes
    apply_effect(k, eff);

    // Apply story logic
    if (ops && op_count > 0)
        run_logic_ops(k, ops, op_count);

    // Advance time by some hours per NPC interaction
    float r = rand() * (1.0f / (float)RAND_MAX);
    k->hours += 4.0f + r * 5.0f;    // 4–9 hours;

    // Clear current event
    k->awaiting_choice = false;
    k->current_event = NULL;

    // DAY END?
    if (k->hours >= 24.0f) {

        k->hours -= 24.0f;
        k->day++;

        // 1. Story-night logic (Grandma bakery)
        kingdom_run_night_phase(k);

        // 2. Apply buffs/debuffs (circus, haunting, festival, etc.)
        kingdom_apply_day_modifiers(k);

        // 3. Natural population growth/decline
        kingdom_apply_population_growth(k);

        // 3.5 Add pending changes to daily deltas BEFORE report
        k->daily_pop_change  += k->pending_pop_change;
        k->daily_hap_change  += k->pending_hap_change;
        k->daily_gold_change += k->pending_gold_change;

        // 4. Generate daily report text
        const char* report = kingdom_daily_report(k);

        k->pending_daily_report = report;
        k->day_just_ended = true;

        // 4.5. Save daily deltas for UI popups
        k->last_daily_delta[RES_POPULATION] = k->daily_pop_change;
        k->last_daily_delta[RES_HAPPINESS]  = k->daily_hap_change;
        k->last_daily_delta[RES_GOLD]       = k->daily_gold_change;

        // 5. Reset daily deltas AFTER report is generated
        k->daily_pop_change = 0;
        k->daily_hap_change = 0;
        k->daily_gold_change = 0;

        // 6. Clear flags
        k->flags &= ~FLAG_CIRCUS_SEEN_TODAY;
        k->flags &= ~FLAG_HAUNTING_SEEN_TODAY;
        k->flags &= ~FLAG_LIFE_DELETER_SEEN_TODAY;
    }
}

const Event* kingdom_get_current_event(const KingdomState* k) {
    return k->current_event;
}

//  EVENTS
void kingdom_run_night_phase(KingdomState* k) {
    // Example: Grandma bakery resolution
    if (k->flags & FLAG_GRANDMA_BAKERY_DONE) {
        k->flags &= ~FLAG_GRANDMA_BAKERY_DONE;

        if (k->happiness >= 15) {
            apply_effect(k, &(KingdomEffect){ .delta = {0, +2, +15} });
        } else {
            apply_effect(k, &(KingdomEffect){ .delta = {0, -1, -5} });
        }
    }
}

// DAY&NIGHT
// TODO: Sync kingdom time with main_game day/night cycle (and vice versa)
// If kingdom mode is active, sync cycle_start_time or phase to kingdom hours
typedef struct {
    Uint8 r, g, b, a;
} KColor;

typedef enum { KPHASE_DAWN, KPHASE_DAY, KPHASE_DUSK, KPHASE_NIGHT, KPHASE_COUNT } KPhase;

static float smoothstep(float t) {
    return t * t * (3.0f - 2.0f * t);
}

static Uint8 lerp_u8(Uint8 a, Uint8 b, float t) {
    return (Uint8)(a + (b - a) * t);
}

static const KColor k_phase_colors[KPHASE_COUNT] = {
    {255, 180, 100, 100},  // DAWN
    {255, 255, 255,   0},  // DAY
    {100,  80, 160, 120},  // DUSK
    { 20,  20,  60, 150}   // NIGHT
};

SDL_Color kingdom_get_day_night_overlay_from_hours(float hours) {
    float h = fmodf(hours, 24.0f);
    if (h < 0.0f) h += 24.0f;

    float phase_len = 24.0f / (float)KPHASE_COUNT; // 6 hours
    int phase_index = (int)(h / phase_len);
    if (phase_index < 0) phase_index = 0;
    if (phase_index >= KPHASE_COUNT) phase_index = KPHASE_COUNT - 1;

    float phase_start = phase_index * phase_len;
    float phase_t = (h - phase_start) / phase_len;
    phase_t = smoothstep(phase_t);

    KColor start = k_phase_colors[phase_index];
    KColor end   = k_phase_colors[(phase_index + 1) % KPHASE_COUNT];

    KColor cur = {
        lerp_u8(start.r, end.r, phase_t),
        lerp_u8(start.g, end.g, phase_t),
        lerp_u8(start.b, end.b, phase_t),
        lerp_u8(start.a, end.a, phase_t)
    };

    SDL_Color out = { cur.r, cur.g, cur.b, cur.a };
    return out;
}

// CONDITIONS
// static KingdomCondition cond_none[] = { };

// STEP 1: Grandma has not been met yet
static KingdomCondition cond_grandma_step1[] = {
    { COND_FLAG_NOT_SET, RES_POPULATION, FLAG_GRANDMA_MET }
};

// STEP 2: Met but not helped
static KingdomCondition cond_grandma_step2[] = {
    { COND_FLAG_SET,     RES_POPULATION, FLAG_GRANDMA_MET },
    { COND_FLAG_NOT_SET, RES_POPULATION, FLAG_GRANDMA_HELPED }
};

// STEP 3: Helped but bakery not opened
static KingdomCondition cond_grandma_step3[] = {
    { COND_FLAG_SET,     RES_POPULATION, FLAG_GRANDMA_HELPED },
    { COND_FLAG_NOT_SET, RES_POPULATION, FLAG_GRANDMA_BAKERY }
};

// STEP 4: Bakery open, not resolved, day ≥ 3
static KingdomCondition cond_grandma_step4[] = {
    { COND_FLAG_SET,     RES_POPULATION, FLAG_GRANDMA_BAKERY },
    { COND_FLAG_NOT_SET, RES_POPULATION, FLAG_GRANDMA_BAKERY_DONE },
    { COND_DAY_AT_LEAST, RES_POPULATION, 3 }
};

//  LOGIC OPS
// STEP 1: Saying YES means you met Grandma
static LogicOp ops_step1_yes[] = {
    { LOGIC_SET_FLAG, FLAG_GRANDMA_MET, -1 }    // NOTE: -1 means “This op does not use mod_id.”
};

// STEP 2: Saying YES means you helped her
static LogicOp ops_step2_yes[] = {
    { LOGIC_SET_FLAG, FLAG_GRANDMA_HELPED, -1 }
};

// STEP 3: Saying YES opens the bakery
static LogicOp ops_step3_yes[] = {
    { LOGIC_SET_FLAG, FLAG_GRANDMA_BAKERY, -1 }
};

// STEP 4: Either choice resolves the bakery outcome tonight
static LogicOp ops_step4_yes[] = {
    { LOGIC_SET_FLAG, FLAG_GRANDMA_BAKERY_DONE, -1 }
};
static LogicOp ops_step4_no[] = {
    { LOGIC_SET_FLAG, FLAG_GRANDMA_BAKERY_DONE, -1 }
};

Event g_all_events[] = {

    // GRANDMA STEP 1 — First meeting

    {
        .id = "GRANDMA_STEP1",
        .npc_id = NPC_GRANDMA,
        .text = "Huh... Huh... I baked some cookies, dear. Would you like one?",

        .conditions = cond_grandma_step1,
        .condition_count = 1,

        .yes_effect = { .delta = { 0, +2, 0 } },
        .no_effect  = { .delta = { 0, -1, 0 } },

        .yes_ops = ops_step1_yes,
        .yes_op_count = 1,

        .no_ops = NULL,
        .no_op_count = 0
    },

    // GRANDMA STEP 2 — Asks for gold

    {
        .id = "GRANDMA_STEP2",
        .npc_id = NPC_GRANDMA,
        .text = "Could you spare some gold for better ingredients?",

        .conditions = cond_grandma_step2,
        .condition_count = 2,

        .yes_effect = { .delta = { 0, +1, -400 } },
        .no_effect  = { .delta = { 0, -1, 0 } },

        .yes_ops = ops_step2_yes,
        .yes_op_count = 1,

        .no_ops = NULL,
        .no_op_count = 0
    },

    // GRANDMA STEP 3 — Wants to open a bakery
    {
        .id = "GRANDMA_STEP3",
        .npc_id = NPC_GRANDMA,
        .text = "With your help, I could open a bakery in town. Shall I?",

        .conditions = cond_grandma_step3,
        .condition_count = 2,

        .yes_effect = { .delta = { +1, +1, -1200 } },
        .no_effect  = { .delta = { 0, -1, 0 } },

        .yes_ops = ops_step3_yes,
        .yes_op_count = 1,

        .no_ops = NULL,
        .no_op_count = 0
    },

    // GRANDMA STEP 4 — Bakery outcome (resolved at night)
    {
        .id = "GRANDMA_STEP4",
        .npc_id = NPC_GRANDMA,
        .text = "The bakery’s future depends on the town’s mood, dear.",

        .conditions = cond_grandma_step4,
        .condition_count = 3,

        .yes_effect = { .delta = { 0, 0, 0 } },
        .no_effect  = { .delta = { 0, 0, 0 } },

        .yes_ops = ops_step4_yes,
        .yes_op_count = 1,

        .no_ops = ops_step4_no,
        .no_op_count = 1
    },

    // WITCH
    {
        .id = "WITCH_1",
        .npc_id = NPC_WITCH,
        .text = "Hi! May I perform a ... harmless ritual in the courtyard? Please?",
        .conditions = NULL, //cond_none,
        .condition_count = 0,
        .yes_effect = { .delta = {-1, +1, 0} },
        .no_effect  = { .delta = { 0, -1, 0} },
        .yes_ops = NULL,
        .yes_op_count = 0,
        .no_ops = NULL,
        .no_op_count = 0
    },

    // THIEF
    {
        .id = "THIEF_1",
        .npc_id = NPC_THIEF,
        .text = "Hello, i ... found some gold coins, want some?",
        .conditions = NULL, //cond_none,
        .condition_count = 0,
        .yes_effect = { .delta = {0, -5, +350} },
        .no_effect  = { .delta = {0, +1, 0} },
        .yes_ops = NULL,
        .yes_op_count = 0,
        .no_ops = NULL,
        .no_op_count = 0
    },

    // CIRCUS
    {
        .id = "EVENT_CIRCUS",
        .npc_id = NPC_THIEF,
        .text = "The circus has arrived in town! Shall we let them set up?",

        .conditions = (KingdomCondition[]){
            { COND_FLAG_NOT_SET, 0, FLAG_CIRCUS_SEEN_TODAY },
            { COND_MODIFIER_NOT_SET, 0, MOD_CIRCUS }
        },
        .condition_count = 2,

        .yes_effect = { .delta = {0, +1, 0} },
        .no_effect  = { .delta = {0, -1, 0} },

        .yes_ops = (LogicOp[]){
            { LOGIC_SET_MODIFIER, 0, MOD_CIRCUS },
            { LOGIC_SET_FLAG, FLAG_CIRCUS_SEEN_TODAY, -1 }
        },
        .yes_op_count = 2,

        .no_ops = (LogicOp[]){
            { LOGIC_SET_FLAG, FLAG_CIRCUS_SEEN_TODAY, -1 }
        },
        .no_op_count = 1,
    },


    // AUNTING_START
    {
        .id = "EVENT_HAUNTING_START",
        .npc_id = NPC_GRANDMA,
        .text = "Dark spirits are rising… Shall we ignore them?",

        .conditions = (KingdomCondition[]){
            { COND_MODIFIER_NOT_SET, 0, MOD_HAUNTING }  // TODO needs a similar flag:FLAG_HAUNTING_SEEN_TODAY too!
        },
        .condition_count = 1,

        .yes_effect = { .delta = {0, -2, 0} },
        .no_effect  = { .delta = {0, 0, 0} },

        .yes_ops = (LogicOp[]){
            { LOGIC_SET_MODIFIER, 0, MOD_HAUNTING }
        },
        .yes_op_count = 1,

        .no_ops = NULL,
        .no_op_count = 0
    },


    // REMOVE_HAUNTING
    {
        .id = "EVENT_REMOVE_HAUNTING",
        .npc_id = NPC_WITCH,
        .text = "I sense dark spirits. Shall I cleanse the town?",

        .conditions = (KingdomCondition[]){
            { COND_FLAG_NOT_SET, 0, FLAG_HAUNTING_SEEN_TODAY },
            { COND_MODIFIER_SET, 0, MOD_HAUNTING },
            { COND_RES_AT_LEAST, RES_POPULATION, 0 }
        },
        .condition_count = 3,

        .yes_effect = { .delta = {0, 0, -666} },
        .no_effect  = { .delta = {0, -1, 0} },

        .yes_ops = (LogicOp[]){
            { LOGIC_CLEAR_MODIFIER, 0, MOD_HAUNTING },
            { LOGIC_SET_FLAG, FLAG_HAUNTING_SEEN_TODAY, -1 }
        },
        .yes_op_count = 2,

        .no_ops = (LogicOp[]){
            { LOGIC_SET_FLAG, FLAG_HAUNTING_SEEN_TODAY, -1 }
        },
        .no_op_count = 1,
    },

    // LIFE_DELETER
    {
        .id = "EVENT_LIFE_DELETER",
        .npc_id = NPC_LIFE_DELETER,

        .text =          "I have returned to continue my purification of this realm...",
        .followup_text = "You may not surrender. You cannot win. Your only option is death.",

        .conditions = (KingdomCondition[]){
            { COND_FLAG_NOT_SET, 0, FLAG_LIFE_DELETER_SEEN_TODAY },
            { COND_MODIFIER_NOT_SET, 0, MOD_LIFE_DELETER }
        },
        .condition_count = 2,

        .yes_effect = { .delta = { -1,  0, 0} },
        .no_effect  = { .delta = {  0, -1, 0} },

        .yes_ops = (LogicOp[]){
            { LOGIC_SET_MODIFIER, 0, MOD_LIFE_DELETER },
            { LOGIC_SET_FLAG, FLAG_LIFE_DELETER_SEEN_TODAY, -1 }
        },
        .yes_op_count = 2,

        .no_ops = (LogicOp[]){  //BUG does not trigger the Event?
            { LOGIC_SET_FLAG, FLAG_LIFE_DELETER_SEEN_TODAY, -1 }
        },
        .no_op_count = 1,
    },

};

const int g_all_event_count = sizeof(g_all_events) / sizeof(g_all_events[0]);



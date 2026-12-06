
// wurm_game.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "wurm_game.h"
#include "InputManager.h"
#include "NEATTrainingState.h"
#include "SDL_colors.h"
#include "WurmGameState.h"
#include "wurm_game_map.h"
#include "wurm_ready_state.h"
#include <time.h>
#include <limits.h>   // for INT_MAX

#define ENGINE_CHANNEL 8

typedef enum {
    ENGINE_IDLE = 0,
    ENGINE_STARTING,   // 850i playing
    ENGINE_RUNNING     // 850i_2 playing
} EngineSoundState;

// BEGIN 👾 FRESSER
#define VULNERABLE_FLASH_START       2.2f
#define FRESSER_FORCED_RELEASE_TIME 12.0f
#define GLOBAL_FEIND_SPEED_SCALE    1.00f
// Spawn coordinates
#define FRESS_START_X        g->bunker_x + 0
#define FRESS_START_Y        g->bunker_y + 10
#define FRUIT_START_X        g->bunker_x + 0
#define FRUIT_START_Y        g->bunker_y + 4
enum { CLAMP_SEARCH_RADIUS = 6 };
// Death / level transition timings (seconds)
#define DEATH_FREEZE_TIME    1.6f
#define RESPAWN_DELAY_TIME   1.6f
#define LEVEL_FREEZE_TIME    1.6f

static const int dir_dx[5] = { 0, 1, 0, -1, 0 };  // RIGHT = +1, LEFT = -1
static const int dir_dy[5] = { -1, 0, 1, 0, 0 };  // UP = -1, DOWN = +1

static const WurmDirection fress_opposite[5] = {
    WURM_DIR_DOWN, WURM_DIR_RIGHT, WURM_DIR_UP, WURM_DIR_LEFT, WURM_DIR_NONE
};

typedef struct {

    float fress_speed;
    float fress_gas_speed;  // gas or gasoline cause SYM_FUELCAN
    float feind_speed;
    float feind_tunnel_mult;
    float feind_vuln_mult;
    float vulnerable_time;
    int   rage1_sprit;
    int   rage2_sprit;
    float rage1_speed_mult;
    float rage2_speed_mult;
    Food  fruit_type;
    int   fruit_score;

} LevelParams;

typedef enum {

    V10_ENGINE, // 🚂 "red goes fasta""
    V8_ENGINE,  // 🏎️
    R6_ENGINE,  // 🚕
    V6_ENGINE,  // 🚓
    R4_ENGINE,  // 🚙
    R3_ENGINE,  // 🚚
    BOSS_COUNT

} BossID;

typedef enum {

    BOSSMODE_BLITZKRIEG,
    BOSSMODE_JAGDT,
    BOSSMODE_VERWUNDBAR,
    BOSSMODE_BESIEGT,
    BOSSMODE_IM_BUNKER

} BossMode;

typedef enum {
    FRESS_STATE_PLAYING = 0,
    FRESS_STATE_DEATH_FREEZE,
    FRESS_STATE_RESPAWN_WAIT,
    FRESS_STATE_LEVEL_COMPLETE_FREEZE,
    FRESS_STATE_GAME_OVER
} FresserGameState;

// FEIND TARGETING
typedef struct { int x, y; } Vec2i;

typedef struct {
    Vec2i nodes[128];   // tile positions (x,y)
    int length;
    int index;
} FeindPath;

// END 👾 FRESSER

typedef struct BossWurm {
    WurmCell* body;
    int len;
    int capacity;
    WurmDirection dir;
    WurmDirection queued_dir;
    float step_time;
    float step_accum;
    int score;
    bool alive;
    bool panic_mode;
    float panic_timer;
    SDL_Color color;

    // FRESSER extensions
    BossID id;
    BossMode mode;
    float px, py;
    float speed;
    int feind_mode;
    bool rage1, rage2;
    float bunker_bounce_timer;
    FeindPath path;
    BossMode last_mode;
    Vec2i     last_target;
    bool tunnel_travel;
    WurmDirection tunnel_dir;

} BossWurm;

struct WurmGame {
    // Player Wurm
    WurmCell* wurm; // head at index 0
    int wurm_len;
    int wurm_capacity;
    WurmDirection dir;
    WurmDirection queued_dir;
    float step_time;
    float step_accum;

    InputManager input;

    bool boost_active;
    float boost_hold_time;
    float boost_release_grace;

    BossWurm bosses[MAX_WURM_BOSSES];
    int boss_count;

    bool boss_death_anim[MAX_WURM_BOSSES];
    float boss_death_timer[MAX_WURM_BOSSES];
    int boss_death_segment_index[MAX_WURM_BOSSES];
    int boss_explode_index[MAX_WURM_BOSSES];

    int boss_victory_score; // e.g. same as STAGE02_VICTORY_SCORE or separate

    int grid_w;
    int grid_h;

    WurmCell food;
    bool game_over;
    bool victory;
    int score;
    WurmGameConfig config;

    Food food_type;

    bool panic_mode;
    float panic_timer;      // counts down from 2.0f
    bool panic_recoverable; // becomes false if no safe turn exists

    bool death_anim;
    float death_timer;
    int death_segment_index;

    WurmStage stage;
    bool stage_victory;
    int remaining_food; // only used mazes

    WurmTerrain terrain[MAX_GRID_H][MAX_GRID_W]; // copy of a maze map
    int          food_map[MAX_GRID_H][MAX_GRID_W]; // -1 = none, otherwise Food enum

    int initial_length;
    int calories_since_last_growth;

    bool turn_consumed;
    WurmAIType ai_mode;
    bool detour_mode;
    int detour_step;
    int detour_length; // 4 steps for poison, 8 for tail
    int last_poison_x; // -1 means "none"; prevents inf.loops
    int last_poison_y;
    bool last_poison_valid;
    WurmDirection detour_start_dir;   // remembers LEFT or RIGHT for step 0
    WurmDirection detour_forward_dir;
    // Stage00 multi-food
    Stage00Food stage00_food[STAGE00_MAX_FOOD];
    int stage00_food_count;
    // 🔥 AI: Hamiltonian support for restoration mode
    int* ham_cycle;
    int* ham_index;

    int ham_cycle_len; // current valid length of ham_cycle
    int stage01_step_index;
    // NEAT training helpers
    bool training_mode;
    int last_food_distance;      // Manhattan distance to nearest food
    int hunger;                  // steps since last meal
    int visited_cells[MAX_GRID_H][MAX_GRID_W]; // exploration reward
    float neat_dist_ahead;
    float neat_dist_left;
    float neat_dist_right;
    int crumbs_eaten;
    bool food_visible;

    bool boost_prev_active;

    RNG rng;
    PasswordReward last_reward;

    const char* stage_message;
    char stage_message_lines[MAX_READY_LINES][MAX_READY_LINE_LEN];
    int stage_message_line_count;

    EngineSoundState engine_sound_state;

    // MOUSE target click movement
    bool mouse_ai_active;
    WurmCell mouse_target;
    bool mouse_boost;
    bool greedy_enabled_by_player;

    // STAGE00 survival mode
    float stage00_timer;          // current countdown
    float stage00_timer_max;      // initial value (e.g. 60.0f)
    float stage00_drain_rate;     // base drain per second (1.0f)
    float stage00_drain_multiplier; // increases over time (1,2,4,8,...)
    float stage00_time_accum;     // for tracking thresholds

    // HIGHSCORE
    int highscore;          // persists across stages until death
    int pending_calories;   // calories to drip into highscore
    bool drip_active;       // whether we are currently dripping

    bool victory_freeze;    // Global freeze state
    float victory_freeze_timer;
    const char* victory_message;

    // KRIEG
    int krieg_trail_owner[MAX_GRID_H][MAX_GRID_W]; // -1 = none, 0..boss_count-1 = boss index
    KriegEvent krieg_event;
    KriegPowerup krieg_powerup;
    float player_speed_mult;
    float boss_speed_mult[MAX_WURM_BOSSES];
    float player_speed_timer;
    float boss_speed_timer[MAX_WURM_BOSSES];
    bool krieg_powerup_eaten;
    int krieg_powerup_eaten_by;   // -1 = player, 0..boss_count-1 = boss index
    // KRIEG AI AGENT
    float krieg_ai_random_opening_time;

    // FRESSER
    float fress_px, fress_py;
    float fress_speed;

    float fress_move_cooldown;   // seconds until Fresser may move again
    float feind_eat_freeze_timer;

    FresserLevel fress_level;

    int gasoline_remaining;
    int akkumulatoren_remaining;

    float mode_timer;
    int mode_index;

    float forced_release_timer;

    float vulnerable_total;
    float vulnerable_timer;
    bool vulnerable_flashing;

    bool fruit_active;
    float fruit_timer;
    int fruit_x, fruit_y;
    Food fruit_type;
    int fruit_score;

    bool level_complete;

    float state_timer;  // FRESSER only!

    uint32_t rng_state;

    WurmDirection requested_dir;
    float speed;
    int gasoline_eaten;
    int fress_lives;
    bool fress_bonus_life_awarded;
    int feinde_besiegt_this_power;

    FresserGameState fress_state;   // FRESSER state machine

    // FRESSER gate detection
    int gate_left_x;
    int gate_right_x;
    int gate_y;

    Vec2i stürmen_targets[BOSS_COUNT];
    bool stürmen_ready;

    // Computed house entrance (center below gate)
    int bunker_x;
    int bunker_y;

    // Music
    bool fresser_intro_playing;
    Uint32 fresser_intro_start_time;

    // Fresser AI Agent
    float fress_ai_cooldown; // decision cooldown in seconds
    WurmDirection fress_last_ai_dir;
    bool fress_ai_just_respawned;

};

static bool rebuild_field_hamilton_cycle(WurmGame *g) {
    if (!g) return false;

    // Only for FIELD/BOSS stages
    WurmStageType type = wurm_stage_get_type(g->stage);
    if (type == WURM_STAGE_TYPE_MAZE)
        return true; // nothing to do

    int w = g->grid_w;
    int h = g->grid_h;
    int n = w * h;

    // Free old buffers if size changed
    if (g->ham_cycle && g->ham_cycle_len != n) {
        free(g->ham_cycle);
        g->ham_cycle = NULL;
    }
    if (g->ham_index && g->ham_cycle_len != n) {
        free(g->ham_index);
        g->ham_index = NULL;
    }

    if (!g->ham_cycle) {
        g->ham_cycle = (int *)malloc(sizeof(int) * n);
        if (!g->ham_cycle) return false;
    }
    if (!g->ham_index) {
        g->ham_index = (int *)malloc(sizeof(int) * n);
        if (!g->ham_index) return false;
    }

    g->ham_cycle_len = n;

    HCell *temp_cycle = (HCell *)malloc(sizeof(HCell) * n);
    if (!temp_cycle) return false;

    wurm_stage00_build_hamiltonian_cycle(w, h, temp_cycle);

    for (int i = 0; i < n; ++i) {
        int x = temp_cycle[i].x;
        int y = temp_cycle[i].y;
        g->ham_cycle[i] = y * w + x;
    }

    build_index(n, g->ham_cycle, g->ham_index);
    free(temp_cycle);

    return true;
}

static void wurm_advance_stage(WurmGame* g) {
    if (!g) return;

    // Normal next stage
    WurmStage next;
    if (g->stage < WURM_STAGE_20)
        next = (WurmStage)(g->stage + 1);
    else
        next = WURM_STAGE_00;

    // 🚫 If NEAT training → skip forbidden stages
    if (wurm_game_is_training(g)) {
        WurmStageType t = wurm_stage_get_type(next);

        // Skip FRESSER and KRIEG
        while (t == WURM_STAGE_TYPE_FRESSA ||
            t == WURM_STAGE_TYPE_KRIEG)
        {
            // Advance again
            if (next < WURM_STAGE_20)
                next = (WurmStage)(next + 1);
            else
                next = WURM_STAGE_00;

            t = wurm_stage_get_type(next);
        }

        // Load the allowed stage
        wurm_game_set_stage(g, next);

        // Reset game state for the new stage
        wurm_game_reset(g);

        return; // ⬅️ IMPORTANT: do NOT push ready-state or play music
    }

    // Normal gameplay (not training)
    wurm_game_set_stage(g, next);

    const char* msg = get_random_stage_message();
    wurm_wrap_text(msg, g->stage_message_lines, 260, &g->stage_message_line_count);
    g->stage_message = get_random_stage_message();

    // calculate HIGHSCORE before pushing wurm_ready_state
    g->pending_calories = g->score; // carry calories
    g->drip_active = true;          // enable drip animation

    wurm_game_reset(g); // this sets g->score = 0

    if (!g->training_mode) {
        wurm_update_music_for_stage(g);
        push_state(get_wurm_gsm(), create_wurm_ready_state(g));
    }
}

WurmStageType wurm_stage_get_type(WurmStage s) {
    switch (s) {
        case WURM_STAGE_00: // "real" Wurmgame
            return WURM_STAGE_TYPE_FIELD;

        case WURM_STAGE_01:
        case WURM_STAGE_03:
        case WURM_STAGE_05:
        case WURM_STAGE_07:
        case WURM_STAGE_09:
        case WURM_STAGE_11:
        case WURM_STAGE_13:
        case WURM_STAGE_15:
        case WURM_STAGE_17:
        case WURM_STAGE_19:
            return WURM_STAGE_TYPE_MAZE;

        case WURM_STAGE_02:
        case WURM_STAGE_06:
        case WURM_STAGE_20:
            return WURM_STAGE_TYPE_BOSS;

        case WURM_STAGE_08:
        case WURM_STAGE_12:
        case WURM_STAGE_16:
            return WURM_STAGE_TYPE_KRIEG;

        case WURM_STAGE_04:
        case WURM_STAGE_10:
        case WURM_STAGE_14:
        case WURM_STAGE_18:
            return WURM_STAGE_TYPE_FRESSA;

    }
    // Fallback
    return WURM_STAGE_TYPE_FIELD;
}

SDL_Color wurm_get_maze_wall_color(WurmStage stage) {

    switch(stage)
    {
        // Knabberer/MAZE
        case WURM_STAGE_01: return COLOR_CRIMSON;
        case WURM_STAGE_03: return COLOR_ORANGE;
        case WURM_STAGE_05: return COLOR_GOLD;
        case WURM_STAGE_07: return COLOR_YELLOW;
        case WURM_STAGE_09: return COLOR_LIME;
        case WURM_STAGE_11: return COLOR_GREEN;
        case WURM_STAGE_13: return COLOR_TURQUOISE;
        case WURM_STAGE_15: return COLOR_BAR_BLUE;
        case WURM_STAGE_17: return COLOR_PINK;
        case WURM_STAGE_19: return COLOR_MAGENTA;

        // FRESSER stages → pick bright colors
        case WURM_STAGE_04: return COLOR_BAR_BLUE;
        case WURM_STAGE_10: return COLOR_TURQUOISE;
        case WURM_STAGE_14: return COLOR_MAGENTA;
        case WURM_STAGE_18: return COLOR_CRIMSON;

        // KRIEG stages → neon colors
        case WURM_STAGE_08: return COLOR_TURQUOISE;    // 1 boss
        case WURM_STAGE_12: return COLOR_BAR_BLUE;     // 2 bosses
        case WURM_STAGE_16: return COLOR_GOLD;         // 3 bosses

        default:
            return COLOR_WHITE;
    }
}

static bool is_opposite_dir(WurmDirection a, WurmDirection b) {

    return ((a == WURM_DIR_UP && b == WURM_DIR_DOWN) ||
    (a == WURM_DIR_DOWN && b == WURM_DIR_UP) ||
    (a == WURM_DIR_LEFT && b == WURM_DIR_RIGHT) ||
    (a == WURM_DIR_RIGHT && b == WURM_DIR_LEFT));

}

static bool any_wurm_occupies_cell(const WurmGame* g, int x, int y) {
    // Check player wurm
    for (int i = 0; i < g->wurm_len; ++i) {
        if (g->wurm[i].x == x && g->wurm[i].y == y)
            return true;
    }

    // Check all bosses (alive OR in death animation)
    for (int b = 0; b < g->boss_count; ++b) {
        const BossWurm* boss = &g->bosses[b];

        if (!boss->body)
            continue;

        if (boss->alive || g->boss_death_anim[b]) {
            for (int i = 0; i < boss->len; ++i) {
                if (boss->body[i].x == x && boss->body[i].y == y)
                    return true;
            }
        }
    }

    return false;
}

// 🍔 FOOD STUFF 🍟
static const float food_weights[NUM_FOOD] = {
    1.5f, // CHERRY
    1.4f, // CHERRY_2
    1.3f, // CHERRY_3
    1.2f, // LEMON
    1.1f, // ORANGE
    1.0f, // PLUM
    0.2f, // BATTERY (rare, 2.59%)
    0.04f // FUELCAN (~0.5%)
};

static Food random_weighted_food(RNG* rng) {
    float total = 0.0f;
    for (int i = 0; i < NUM_FOOD; i++)
        total += food_weights[i];

    float r = rng_float(rng) * total;

    for (int i = 0; i < NUM_FOOD; i++) {
        if (r < food_weights[i])
            return (Food)i;
        r -= food_weights[i];
    }
    return SYM_CHERRY; // fallback
}

static void randomize_stage00_food(WurmGame* g) {

    int w = g->grid_w;
    int h = g->grid_h;
    int max_cells = w * h;

    // Clamp food count to available space
    int max_food = STAGE00_MAX_FOOD;
    int free_cells = max_cells - g->wurm_len;

    if (free_cells <= 0) {
        // 🏆 Wurm fills the board → instant victory
        g->stage_victory = true;
        g->game_over = false;
        g->stage00_food_count = 0;
        return;
    }

    if (max_food > free_cells)
        max_food = free_cells;

    g->stage00_food_count = max_food;

    for (int i = 0; i < max_food; ++i) {

        Stage00Food* f = &g->stage00_food[i];
        f->active = true;

        // random type
        //f->type = rng_range(&g->rng, NUM_FOOD);
        f->type = random_weighted_food(&g->rng);

        const int MAX_TRIES = 1000;
        int tries = 0;

        for (;;) {
            int x = rng_range(&g->rng, w);
            int y = rng_range(&g->rng, h);

            bool occupied = any_wurm_occupies_cell(g, x, y);

            // avoid overlapping foods
            for (int j = 0; j < i && !occupied; ++j) {
                if (g->stage00_food[j].active &&
                    g->stage00_food[j].cell.x == x &&
                    g->stage00_food[j].cell.y == y) {
                    occupied = true;
                    }
            }

            if (!occupied) {
                f->cell.x = x;
                f->cell.y = y;
                break;
            }

            if (++tries > MAX_TRIES) {
                // 🏆 No valid spawn → wurm occupies nearly everything
                g->stage_victory = true;
                g->game_over = false;

                // Clear all food to avoid leftover items
                g->stage00_food_count = 0;
                return;
            }
        }
    }

    // randomly choose ONE poisoned food
    int poisoned_index = rng_range(&g->rng, max_food);
    for (int i = 0; i < max_food; ++i) {
        g->stage00_food[i].poisoned = (i == poisoned_index);
    }

    // legacy single-food fields
    g->food      = g->stage00_food[0].cell;
    g->food_type = g->stage00_food[0].type;
}

static void stage01_fill_food(WurmGame* g) {

    g->remaining_food = 0;

    // 1) Mark wurm-occupied cells
    bool occupied[MAZE_HEIGHT][MAZE_WIDTH] = { false };

    for (int i = 0; i < g->wurm_len; i++) {
        int sx = g->wurm[i].x;
        int sy = g->wurm[i].y;

        if (sx >= 0 && sx < MAZE_WIDTH &&
            sy >= 0 && sy < MAZE_HEIGHT)
        {
            occupied[sy][sx] = true;
        }
    }

    // 2) Fill food everywhere except wurm body or walls
    for (int y = 0; y < g->grid_h; ++y) {
        for (int x = 0; x < g->grid_w; ++x) {

            if (x < MAZE_WIDTH && y < MAZE_HEIGHT && g->terrain[y][x] == OPEN_SPACE && !occupied[y][x])
            {
                //g->food_map[y][x] = rng_range(&g->rng, NUM_FOOD);
                g->food_map[y][x] = random_weighted_food(&g->rng);

                g->remaining_food++;
            }
            else {
                g->food_map[y][x] = -1;
            }
        }
    }
}

static void init_wurm(WurmGame *g) {

    InputManager_Init(&g->input);

    // 0) MAZE STAGES MUST NOT USE ham_cycle
    WurmStageType type = wurm_stage_get_type(g->stage);
    if (type == WURM_STAGE_TYPE_MAZE) {
        // Maze stages use place_wurm_at() in wurm_game_reset()
        return;
    }

    // 1) Validate Hamilton cycle for FIELD/BOSS stages
    if (!g->ham_cycle || !g->ham_index || g->ham_cycle_len <= 0) {
        // No valid cycle → cannot initialize wurm safely
        return;
    }

    int w = g->grid_w;
    int h = g->grid_h;
    int n = w * h;

    if (g->ham_cycle_len != n) {
        // Mismatch → cycle must be rebuilt before calling init_wurm
        return;
    }

    // 2) Ensure wurm buffer is large enough
    g->wurm_len = g->config.initial_length;
    if (g->wurm_len < 2)
        g->wurm_len = 2;

    int max_cells = n;
    if (g->wurm_capacity < max_cells) {
        free(g->wurm);
        g->wurm_capacity = max_cells;
        g->wurm = (WurmCell *)malloc(sizeof(WurmCell) * g->wurm_capacity);
    }

    if (!g->wurm)
        return;

    // 3) Find the cycle index closest to the center
    int target_x = w / 2;
    int target_y = h / 2;

    int best_idx = 0;
    int best_dist2 = 0x7fffffff;

    for (int i = 0; i < g->ham_cycle_len; ++i) {
        int cell = g->ham_cycle[i];
        int x = cell % w;
        int y = cell / w;

        int dx = x - target_x;
        int dy = y - target_y;
        int d2 = dx*dx + dy*dy;

        if (d2 < best_dist2) {
            best_dist2 = d2;
            best_idx = i;
        }
    }

    // 4) Initialize wurm body along the cycle
    for (int i = 0; i < g->wurm_len; ++i) {
        int src = best_idx - i;
        if (src < 0)
            src += g->ham_cycle_len;

        if (src < 0 || src >= g->ham_cycle_len)
            continue; // safety

        int cell = g->ham_cycle[src];
        int x = cell % w;
        int y = cell / w;

        g->wurm[i].x = x;
        g->wurm[i].y = y;
    }

    // 5) Set direction from first step along the cycle
    int head_idx = best_idx;
    int next_idx = (best_idx + 1) % g->ham_cycle_len;

    int head_cell = g->ham_cycle[head_idx];
    int next_cell = g->ham_cycle[next_idx];

    int h0x = head_cell % w;
    int h0y = head_cell / w;
    int h1x = next_cell % w;
    int h1y = next_cell / w;

    if (h1x > h0x)      g->dir = WURM_DIR_RIGHT;
    else if (h1x < h0x) g->dir = WURM_DIR_LEFT;
    else if (h1y > h0y) g->dir = WURM_DIR_DOWN;
    else                g->dir = WURM_DIR_UP;

    g->queued_dir = g->dir;

    // 6) Reset gameplay state
    randomize_stage00_food(g);

    g->stage00_timer = 60.0f;
    g->stage00_timer_max = 60.0f;
    g->stage00_drain_rate = 1.0f;
    g->stage00_drain_multiplier = 1.0f;
    g->stage00_time_accum = 0.0f;

    g->calories_since_last_growth = 0;
    g->game_over = false;
    g->victory   = false;
    g->score     = 0;
    g->step_accum = 0.0f;

    g->panic_mode        = false;
    g->panic_timer       = 0.0f;
    g->panic_recoverable = true;

    g->death_anim        = false;
    g->death_timer       = 0.0f;
    g->death_segment_index = -1;

    g->last_poison_valid = false;
    g->last_poison_x     = -1;
    g->last_poison_y     = -1;

    g->stage01_step_index = 0;

    g->boost_prev_active = false;

    // Fresser
    g->fress_level = FRESS_LEVEL_1; // BUG with fruit!
}

void init_neat_for_wurm(void) {
    rng_seed(&neat_rng, 9001);

    NEATGenome g;
    if (neat_load_best_into(NEAT_SAVE_PATH, &g)) {
        printf("Loaded NEAT best genome at startup.\n");
    } else {
        printf("No saved NEAT genome, using basic.\n");
        neat_init_genome_basic(&g, WURM_NEAT_INPUTS, WURM_NEAT_OUTPUTS);
        neat_build_network(&g_neat_network, &g);
        neat_best_network = &g_neat_network;
    }
}

static void krieg_init_grid(WurmGame* g);
static void krieg_spawn_powerup(WurmGame* g);
static void krieg_reset_event(KriegEvent* ev);

WurmGame *wurm_game_create(const WurmGameConfig *config) {

    if (!config) {
        return NULL;
    }

    WurmGame *g = (WurmGame *)calloc(1, sizeof(WurmGame));
    if (!g) {
        return NULL;
    }

    g->engine_sound_state = ENGINE_IDLE;

    // 0 Reset Krieg event
    krieg_reset_event(&g->krieg_event);
    // AI Agents
    g->krieg_ai_random_opening_time = 0.2f;   // 0.2 seconds of randomness

    // 1) INITIAL STAGE (always start at 00)
    g->stage = WURM_STAGE_00;

    // Pick an initial stage message
    g->stage_message = get_random_stage_message();

    // Wrap it into lines
    wurm_wrap_text(
        g->stage_message,
        g->stage_message_lines,
        260,
        &g->stage_message_line_count
    );

    // 2) GRID SIZE BY STAGE TYPE
    WurmStageType type = wurm_stage_get_type(g->stage);

    if (type == WURM_STAGE_TYPE_FIELD) {
        // FIELD stages use custom sizes from table
        wurm_stage_get_field_size(g->stage, &g->grid_w, &g->grid_h);
    }
    else if (type == WURM_STAGE_TYPE_MAZE) {
        // MAZE stages are always 20x14
        g->grid_w = MAZE_WIDTH;
        g->grid_h = MAZE_HEIGHT;
    }
    else if (type == WURM_STAGE_TYPE_KRIEG) {
        krieg_init_grid(g);
        krieg_spawn_powerup(g);
    }
    else {
        wurm_stage_get_field_size(g->stage, &g->grid_w, &g->grid_h);
    }

    g->step_time = (config->step_time > 0.0f) ? config->step_time : BASE_PLAYER_STEP_TIME;
    g->config = *config;

    g->initial_length = config->initial_length;
    if (g->initial_length <= 0) {
        g->initial_length = 4;
    }

    // 3) RNG
    if (g->config.rng_seed == 0) {
        g->config.rng_seed = (uint32_t)time(NULL);
    }
    rng_seed(&g->rng, g->config.rng_seed);

    // 4) Wurm buffer
    g->wurm = NULL;
    g->wurm_capacity = 0;

    // 5) Hamiltonian cycle (FIELD/BOSS only)
    g->ham_cycle      = NULL;
    g->ham_index      = NULL;
    g->ham_cycle_len  = 0;

    if (!rebuild_field_hamilton_cycle(g)) {
        free(g->ham_cycle);
        free(g->ham_index);
        free(g);
        return NULL;
    }

    // 6) Build all maze Hamilton paths (for maze AI)
    wurm_build_all_maze_hamilton_paths();

    // 7) NEAT helpers
    g->last_food_distance = 9999;
    g->hunger = 0;
    memset(g->visited_cells, 0, sizeof(g->visited_cells));
    g->neat_dist_ahead = 0.0f;
    g->neat_dist_left = 0.0f;
    g->neat_dist_right = 0.0f;
    g->crumbs_eaten = 0;
    g->food_visible = false;

    g->last_reward = PW_NONE;

    // 8) Boss initialization (multi‑boss)
    g->boss_count = 0;  // will be set per stage in reset/init

    for (int b = 0; b < MAX_WURM_BOSSES; ++b) {
        g->bosses[b].body        = NULL;
        g->bosses[b].capacity    = 0;
        g->bosses[b].len         = 0;
        g->bosses[b].dir         = WURM_DIR_DOWN;
        g->bosses[b].queued_dir  = WURM_DIR_DOWN;
        g->bosses[b].step_time   = 0.0f;
        g->bosses[b].step_accum  = 0.0f;
        g->bosses[b].score       = 0;
        g->bosses[b].alive       = false;
        g->bosses[b].panic_mode  = false;
        g->bosses[b].panic_timer = 0.0f;
        g->bosses[b].color       = COLOR_WHITE;

        g->boss_death_anim[b]        = false;
        g->boss_death_timer[b]       = 0.0f;
        g->boss_death_segment_index[b] = -1;
        g->boss_explode_index[b]     = -1;
    }

    g->boss_victory_score = STAGE02_VICTORY_SCORE;

    g->stage01_step_index = 0;

    // 9) Boost
    g->boost_active = false;
    g->boost_hold_time = 0.0f;
    g->boost_release_grace = 0.0f;

    // 10) Initialize wurm body + food
    // only for FIELD/BOSS stages; maze stages use place_wurm_at in reset
    if (type != WURM_STAGE_TYPE_MAZE) {
        init_wurm(g);
    }

    g->training_mode = false;

    g->mouse_ai_active = false;
    g->mouse_target.x  = 0;
    g->mouse_target.y  = 0;
    g->mouse_boost     = false;
    g->greedy_enabled_by_player     = false;

    g->highscore = 0;
    g->pending_calories = 0;
    g->drip_active = false;

    g->victory_freeze       = false;
    g->victory_freeze_timer    = 0.0f;
    g->victory_message = NULL;

    return g;
}

void wurm_game_destroy(WurmGame *game) {

    if (!game) return;

    free(game->wurm);

    // ✅ free all boss bodies
    for (int b = 0; b < MAX_WURM_BOSSES; ++b) {
        if (game->bosses[b].body) {
            free(game->bosses[b].body);
            game->bosses[b].body     = NULL;
            game->bosses[b].capacity = 0;
            game->bosses[b].len      = 0;
        }
    }

    free(game->ham_cycle);
    free(game->ham_index);

    free(game);
}

static void place_wurm_at(WurmGame* g, int x, int y, WurmDirection dir) {

    g->wurm_len = g->initial_length;

    g->dir = dir;
    g->queued_dir = dir;

    int w = g->grid_w;
    int h = g->grid_h;

    for (int i = 0; i < g->wurm_len; i++) {

        int sx = x;
        int sy = y;

        switch (dir) {
            case WURM_DIR_RIGHT: sx = x - i; sy = y; break;
            case WURM_DIR_LEFT:  sx = x + i; sy = y; break;
            case WURM_DIR_UP:    sx = x;     sy = y + i; break;
            case WURM_DIR_DOWN:  sx = x;     sy = y - i; break;
            case WURM_DIR_NONE:
              break;
            }

        // Clamp to valid board range
        if (sx < 0)     sx = 0;
        if (sy < 0)     sy = 0;
        if (sx >= w)    sx = w - 1;
        if (sy >= h)    sy = h - 1;

        g->wurm[i].x = sx;
        g->wurm[i].y = sy;
    }
}

static void place_boss_wurm_at(WurmGame* g,
                                BossWurm* b,
                                int x,
                                int y,
                                WurmDirection dir) {

    b->len = g->initial_length;

    int w = g->grid_w;
    int h = g->grid_h;
    int max_cells = w * h;

    // Ensure boss body buffer is large enough
    if (b->capacity < max_cells) {
        free(b->body);
        b->capacity = max_cells;
        b->body = (WurmCell*)malloc(sizeof(WurmCell) * b->capacity);
    }

    b->dir        = dir;
    b->queued_dir = dir;

    // Boss color by stage (you can later vary per‑boss if you want)
    if (g->stage == WURM_STAGE_02)
        b->color = COLOR_LIGHTGRAY;
    else if (g->stage == WURM_STAGE_06)
        b->color = COLOR_BAR_BLUE;
    else if (g->stage == WURM_STAGE_20)
        b->color = COLOR_BAR_RED;
    else
        b->color = COLOR_WHITE;

    // Place boss body
    for (int i = 0; i < b->len; ++i) {

        int bx = x;
        int by = y;

        switch (dir) {
            case WURM_DIR_RIGHT: bx = x - i; by = y;     break;
            case WURM_DIR_LEFT:  bx = x + i; by = y;     break;
            case WURM_DIR_UP:    bx = x;     by = y + i; break;
            case WURM_DIR_DOWN:  bx = x;     by = y - i; break;
            case WURM_DIR_NONE:
              break;
            }

        // Clamp to valid board range
        if (bx < 0)     bx = 0;
        if (by < 0)     by = 0;
        if (bx >= w)    bx = w - 1;
        if (by >= h)    by = h - 1;

        b->body[i].x = bx;
        b->body[i].y = by;
    }

    b->score      = 0;
    b->alive      = true;
    b->step_accum = 0.0f;

    // Boss speed scaling
    float boss_multiplier = 1.0f;

    switch (g->stage) {
        case WURM_STAGE_02: boss_multiplier = 1.60f; break;
        case WURM_STAGE_06: boss_multiplier = 1.40f; break;
        case WURM_STAGE_20: boss_multiplier = 1.20f; break;
        default:             boss_multiplier = 1.50f; break;
    }

    b->step_time   = g->step_time * boss_multiplier;
    b->step_accum  = 0.0f;
}

static inline int krieg_spawn_x(int grid_w, int index);
static inline int krieg_spawn_y(int index);
static inline WurmDirection krieg_spawn_dir(int index);

void fresser_init_game(WurmGame* g, uint32_t seed);

void wurm_game_reset(WurmGame *game) {
    if (!game) return;

    game->remaining_food     = 0;
    game->stage01_step_index = 0;

    game->stage00_timer = 60.0f;
    game->stage00_timer_max = 60.0f;
    game->stage00_drain_rate = 1.0f;
    game->stage00_drain_multiplier = 1.0f;
    game->stage00_time_accum = 0.0f;

    game->engine_sound_state = ENGINE_IDLE;

    // 1) Ensure grid size matches current stage
    WurmStageType type = wurm_stage_get_type(game->stage);

    if (type == WURM_STAGE_TYPE_FIELD) {
        wurm_stage_get_field_size(game->stage, &game->grid_w, &game->grid_h);
    }
    else if (type == WURM_STAGE_TYPE_MAZE) {
        game->grid_w = MAZE_WIDTH;
        game->grid_h = MAZE_HEIGHT;
    }
    else { // BOSS or KRIEG
        wurm_stage_get_field_size(game->stage, &game->grid_w, &game->grid_h);
    }

    // 2) Clear terrain + food map
    for (int y = 0; y < game->grid_h; ++y) {
        for (int x = 0; x < game->grid_w; ++x) {
            game->terrain[y][x]  = OPEN_SPACE;
            game->food_map[y][x] = -1;
        }
    }

    // 3) Reset NEAT helpers
    game->last_food_distance = 9999;
    game->hunger             = 0;
    memset(game->visited_cells, 0, sizeof(game->visited_cells));
    game->neat_dist_ahead = 0.0f;
    game->neat_dist_left = 0.0f;
    game->neat_dist_right = 0.0f;
    game->crumbs_eaten = 0;
    game->food_visible = false;

    // 4) HARD RESET BOSS STATE (all bosses)
    game->boss_count = 0;

    for (int b = 0; b < MAX_WURM_BOSSES; ++b) {
        BossWurm* bs = &game->bosses[b];

        bs->len         = 0;
        bs->score       = 0;
        bs->alive       = false;
        bs->panic_mode  = false;
        bs->panic_timer = 0.0f;
        bs->step_accum  = 0.0f;
        // keep body/capacity allocated; we reuse buffers

        game->boss_death_anim[b]          = false;
        game->boss_death_timer[b]         = 0.0f;
        game->boss_death_segment_index[b] = -1;
        game->boss_explode_index[b]       = -1;
    }

    // KRIEG global defaults reset
    krieg_reset_event(&game->krieg_event);

    game->krieg_ai_random_opening_time = 0.2f;   // AI: 0.2 seconds of randomness

    game->player_speed_mult  = 1.0f;
    game->player_speed_timer = 0.0f;

    for (int b = 0; b < MAX_WURM_BOSSES; ++b) {
        game->boss_speed_mult[b]  = 1.0f;
        game->boss_speed_timer[b] = 0.0f;
    }

    game->krieg_powerup_eaten    = false;
    game->krieg_powerup_eaten_by = -999;

    game->krieg_event.active            = false;
    game->krieg_event.eater_boss_index  = -1;
    game->krieg_event.type              = 0;

    game->krieg_event.eater.x           = 0;
    game->krieg_event.eater.y           = 0;
    game->krieg_event.target.x          = 0;
    game->krieg_event.target.y          = 0;

    // Safe default for krieg_powerup; KRIEG stage will overwrite
    game->krieg_powerup.active = false;
    game->krieg_powerup.x      = 0;
    game->krieg_powerup.y      = 0;
    game->krieg_powerup.type   = 0;

    // 5) Stage-type specific reset
    switch (type) {

        // FIELD STAGES
        case WURM_STAGE_TYPE_FIELD: {

            if (!rebuild_field_hamilton_cycle(game)) {
                return;
            }

            init_wurm(game);
            randomize_stage00_food(game);
        } break;

        // MAZE STAGES
        case WURM_STAGE_TYPE_MAZE: {

            const WurmTerrain (*maze)[MAZE_WIDTH] =
            (const WurmTerrain (*)[MAZE_WIDTH])wurm_get_maze_for_stage(game->stage);

            if (maze) {
                for (int y = 0; y < MAZE_HEIGHT; ++y)
                    for (int x = 0; x < MAZE_WIDTH; ++x)
                        game->terrain[y][x] = maze[y][x];
            }

            place_wurm_at(game,
                        game->grid_w / 2,
                        game->grid_h - 2,
                        WURM_DIR_RIGHT);

            stage01_fill_food(game);
        } break;

        // BOSS STAGES
        case WURM_STAGE_TYPE_BOSS: {

            if (!rebuild_field_hamilton_cycle(game)) {
                return;
            }

            // Player wurm at bottom center
            place_wurm_at(game,
                        game->grid_w / 2,
                        game->grid_h - 2,
                        WURM_DIR_UP);

            // For now: exactly 1 boss at top center
            game->boss_count = 1;

            BossWurm* b0 = &game->bosses[0];
            place_boss_wurm_at(game,
                                b0,
                                game->grid_w / 2,
                                1,
                                WURM_DIR_DOWN);

            randomize_stage00_food(game);

            if (game->stage == WURM_STAGE_02)
                game->boss_victory_score = STAGE02_VICTORY_SCORE;
            else if (game->stage == WURM_STAGE_06)
                game->boss_victory_score = STAGE02_VICTORY_SCORE * 2;
            else if (game->stage == WURM_STAGE_20)
                game->boss_victory_score = STAGE02_VICTORY_SCORE * 3;
        } break;

        // KRIEG STAGES
        case WURM_STAGE_TYPE_KRIEG: {

            krieg_init_grid(game);
            krieg_spawn_powerup(game);

            // Player starts bottom center, facing up
            place_wurm_at(game,
                        game->grid_w / 2,
                        game->grid_h - 3,
                        WURM_DIR_UP);

            // Determine number of KRIEG bosses based on stage
            if (game->stage == WURM_STAGE_08)
                game->boss_count = 1;
            else if (game->stage == WURM_STAGE_12)
                game->boss_count = 2;
            else if (game->stage == WURM_STAGE_16)
                game->boss_count = 3;
            else
                game->boss_count = 1; // fallback

            // Spawn each KRIEG boss
            for (int b = 0; b < game->boss_count; ++b)
            {
                BossWurm* bs = &game->bosses[b];

                int sx = krieg_spawn_x(game->grid_w, b);
                int sy = krieg_spawn_y(b);
                WurmDirection sd = krieg_spawn_dir(b);

                place_boss_wurm_at(game, bs, sx, sy, sd);
                bs->panic_mode = false;

                // Reuse FRESSER boss IDs (0..2)
                bs->id = (BossID)b;

                // Assign colors based on reused IDs
                switch (bs->id) {
                    case V10_ENGINE: bs->color = (SDL_Color){255,   0,   0, 255}; break; // red
                    case V8_ENGINE:  bs->color = (SDL_Color){255, 184, 255, 255}; break; // pink
                    case R6_ENGINE:   bs->color = (SDL_Color){  0, 255, 255, 255}; break; // cyan
                    default:          bs->color = (SDL_Color){255, 255, 255, 255}; break; // fallback
                }
            }

            // Player panic disabled in KRIEG
            game->panic_mode = false;

        } break;

        case WURM_STAGE_TYPE_FRESSA:
        {

            // FRESSER uses a single "segment" (head only)
            game->wurm_len = 1;
            if (!game->wurm) {
                game->wurm_capacity = 1;
                game->wurm = (WurmCell*)malloc(sizeof(WurmCell) * game->wurm_capacity);
            }

            // Initialize FRESSER gameplay state
            fresser_init_game(game, game->rng_state);

            // 6 feinde
            game->boss_count = MAX_WURM_BOSSES;
        }
        break;

        }

    // 6) Global state reset
    game->game_over          = false;
    game->victory            = false;
    game->step_accum         = 0.0f;
    game->death_anim         = false;
    game->death_timer        = 0.0f;
    game->death_segment_index= -1;
    game->score              = 0;
    game->step_time          = game->config.step_time;
    game->boost_active       = false;
    game->boost_hold_time    = 0.0f;
    game->boost_release_grace    = 0.0f;
    game->victory_freeze       = false;
    game->victory_freeze_timer    = 0.0f;

    // Reset panic state globally so it never leaks across stages
    game->panic_mode        = false;
    game->panic_timer       = 0.0f;
    game->panic_recoverable = true;
}

static const char* VICTORY_MESSAGES[] = {
    "VICTORY!",
    "DOMINATED!",
    "GET REKT!",
    "ABSOLUTE DESTRUCTION!",
    "TOO EASY!",
    "UNSTOPPABLE!",
    "CRUSHED!",
    "OBLITERATED!",
    "YOU WIN!",
    "FLAWLESS!"
};

static const int VICTORY_MESSAGE_COUNT =
sizeof(VICTORY_MESSAGES) / sizeof(VICTORY_MESSAGES[0]);

static void wurm_trigger_victory_freeze(WurmGame* g)
{
    g->victory_freeze = true;
    g->victory_freeze_timer = LEVEL_FREEZE_TIME;

    // ⭐ Pick a random victory message
    int idx = rng_range(wurm_get_rng(g), VICTORY_MESSAGE_COUNT);
    g->victory_message = VICTORY_MESSAGES[idx];

    if (!g->training_mode)
        play_sound_on_channel("victory_1", -1);
}

static bool wurm_handle_victory_freeze(WurmGame* g, float dt) {

    if (!g->victory_freeze)
        return false;

    g->victory_freeze_timer -= dt;

    if (g->victory_freeze_timer <= 0.0f)
    {
        g->victory_freeze = false;
        wurm_advance_stage(g);
    }

    return true; // freeze active → stop gameplay
}

static void queue_direction(WurmGame* g, WurmDirection dir) {

    WurmStageType st   = wurm_stage_get_type(g->stage);
    bool is_krieg        = (st == WURM_STAGE_TYPE_KRIEG);
    bool is_fresser      = (st == WURM_STAGE_TYPE_FRESSA);

    // 👾 FRESSER: no turn lock, allow reversals, just update queued_dir
    if (is_fresser) {
        g->queued_dir = dir;
        return;
    }

    // 🏍️ / 🐍 existing logic for KRIEG + normal wurm:
    // In normal play: only one turn per step
    if (!is_krieg && !g->panic_mode && g->turn_consumed)
        return;

    // 🔒 Prevent reversal in ALL non-panic modes, including KRIEG
    if (!g->panic_mode && is_opposite_dir(g->dir, dir))
        return;

    g->queued_dir = dir;

    // Only consume turn during normal play (KRIEG ignores this)
    if (!is_krieg && !g->panic_mode)
        g->turn_consumed = true;
}

void wurm_game_turn_up(WurmGame *game) {

    if (!game) return;
    queue_direction(game, WURM_DIR_UP);

    if (game->ai_mode == WURM_AI_OFF)
        play_sound_on_channel("UP", -1);
}

void wurm_game_turn_down(WurmGame *game) {

    if (!game) return;
    queue_direction(game, WURM_DIR_DOWN);

    if (game->ai_mode == WURM_AI_OFF)
        play_sound_on_channel("DOWN", -1);

}

void wurm_game_turn_left(WurmGame *game) {

    if (!game) return;
    queue_direction(game, WURM_DIR_LEFT);

    if (game->ai_mode == WURM_AI_OFF)
        play_sound_on_channel("LEFT", -1);

}

void wurm_game_turn_right(WurmGame *game) {

    if (!game) return;
    queue_direction(game, WURM_DIR_RIGHT);

    if (game->ai_mode == WURM_AI_OFF)
        play_sound_on_channel("RIGHT", -1);

}

static void start_death_animation(WurmGame* g) {
    g->panic_mode = false;
    g->death_anim = true;
    g->death_timer = 1.0f;
    g->death_segment_index = 0;
}

static float wurm_get_growth_multiplier(WurmStage stage) {

    switch(stage)
    {
        case WURM_STAGE_01: return 1.0f;   // normal, lower value = harder game
        case WURM_STAGE_03: return 1.5f;
        case WURM_STAGE_05: return 1.5f;
        case WURM_STAGE_07: return 4.0f;   // 3.5+, unwinnable otherwise;
        case WURM_STAGE_09: return 1.5f;
        case WURM_STAGE_11: return 1.3f;   // 1.2 = DOABLE WITH GOOD RNG
        case WURM_STAGE_13: return 1.5f;   // 1.3 TOO HARD RNG
        case WURM_STAGE_15: return 1.0f;
        case WURM_STAGE_17: return 1.2f;
        case WURM_STAGE_19: return 1.4f;   // 1.3 TOO TIGHT

        default:
            return 1.0f; // field stages, bosses, etc.
    }
}

static void wurm_grow_by_calories(WurmGame* g, int food_type) {

    g->calories_since_last_growth += payout_table[food_type];

    float mult = wurm_get_growth_multiplier(g->stage);
    int threshold = (int)(CALORIES_PER_GROWTH * mult);

    while (g->calories_since_last_growth >= threshold) {

        if (g->wurm_len < g->wurm_capacity) {
            g->wurm[g->wurm_len] = g->wurm[g->wurm_len - 1];
            g->wurm_len++;
        }

        g->calories_since_last_growth -= threshold;
    }
}

static void wurm_shrink_by_calories(WurmGame* g, int calories_to_remove) {

    g->calories_since_last_growth -= calories_to_remove;

    // While we are "over-negative", shrink segments
    while (g->calories_since_last_growth < 0 && g->wurm_len > 1) {
        g->wurm_len--;
        g->calories_since_last_growth += CALORIES_PER_GROWTH;
    }

    // rule: if only head remains -> death
    if (g->wurm_len <= 1) {
        g->wurm_len = 1; // clamp
        // immediate death
        start_death_animation(g);
    }
}

// 💯 SCORE SYSTEM
static inline int food_value(int type) {
    return payout_table[type];
}

static void score_apply_food_player(WurmGame* g, int food_type, bool poisoned)
{
    if (poisoned) {
        g->score -= LOOSE_CALORIES_POISON;
        if (g->score < 0) g->score = 0;

        wurm_shrink_by_calories(g, LOOSE_CALORIES_POISON);
        return;
    }

    g->score += food_value(food_type);
    wurm_grow_by_calories(g, food_type);
}

static void score_apply_food_stage00(WurmGame* g, int food_type, bool poisoned)
{
    int calories = payout_table[food_type];

    // 10% of calories = seconds
    float delta = calories * 0.10f;

    if (poisoned)
        g->stage00_timer -= delta;
    else
        g->stage00_timer += delta;

    // Clamp
    if (g->stage00_timer < 0.0f)
        g->stage00_timer = 0.0f;

    // Normal calorie growth still applies
    score_apply_food_player(g, food_type, poisoned);
}

static void score_apply_food_boss(WurmGame* g, BossWurm* b, int food_type, bool poisoned) {

    (void)g;

    if (poisoned) {
        b->score -= LOOSE_CALORIES_POISON;
        if (b->score < 0) b->score = 0;
        return;
    }

    b->score += food_value(food_type);

    if (b->len < b->capacity) {
        b->body[b->len] = b->body[b->len - 1];
        b->len++;
    }
}

static bool score_player_reached_boss_victory(const WurmGame* g)
{
    return g->score >= g->boss_victory_score;
}

static bool score_boss_reached_victory(const WurmGame* g, const BossWurm* b)
{
    return b->score >= g->boss_victory_score;
}

//BEGIN PLAYER PANIC HELPERS
static bool direction_is_safe(WurmGame* g, WurmDirection dir) {

    WurmCell head = g->wurm[0];

    // Predict next head position
    switch (dir) {
        case WURM_DIR_UP:    head.y -= 1; break;
        case WURM_DIR_DOWN:  head.y += 1; break;
        case WURM_DIR_LEFT:  head.x -= 1; break;
        case WURM_DIR_RIGHT: head.x += 1; break;
        case WURM_DIR_NONE:
            break;
    }

    // Terrain / wall check
    WurmTerrain t = wurm_game_get_terrain(g, head.x, head.y);
    if (t == IMPASSABLE)
        return false;

    // Self collision
    for (int i = 0; i < g->wurm_len; ++i) {
        if (g->wurm[i].x == head.x &&
            g->wurm[i].y == head.y)
            return false;
    }

    // Boss collision (multi‑boss)
    for (int b = 0; b < g->boss_count; ++b)
    {
        BossWurm* boss = &g->bosses[b];
        if (!boss->alive)
            continue;

        // Head‑to‑head
        if (boss->body[0].x == head.x &&
            boss->body[0].y == head.y)
            return false;

        // Boss body
        for (int i = 0; i < boss->len; ++i) {
            if (boss->body[i].x == head.x &&
                boss->body[i].y == head.y)
                return false;
        }
    }

    return true;
}

static bool player_try_escape(WurmGame* g) {

    return direction_is_safe(g, g->queued_dir);
}

static bool player_update_panic(WurmGame* g, float dt) {

    g->panic_timer -= dt;

    // Let AI think during panic
    if (g->ai_mode != WURM_AI_OFF) {
        WurmAIType mode = wurm_game_get_ai_mode(g);
        g->turn_consumed = false;

        switch (mode) {
            case WURM_AI_GREEDY:       wurm_game_ai_update_greedy(g);       break;
            case WURM_AI_PATH:         wurm_game_ai_update_path(g);         break;
            case WURM_AI_RESTORATION:  wurm_game_ai_update_restoration(g);  break;
            case WURM_AI_NEAT:         wurm_game_ai_update_neat(g);         break;
            default: break;
        }
    }

    // Escape successful?
    if (player_try_escape(g)) {
        g->panic_mode = false;
        g->turn_consumed = false;
        g->step_accum = 0.0f;
        return true;
    }

    // Death by panic timeout
    if (g->panic_timer <= 0.0f) {
        start_death_animation(g);
        return true;
    }

    return false; // still panicking
}

static void player_enter_panic(WurmGame* g) {

    g->panic_mode  = true;
    g->panic_timer = 2.0f;
    g->turn_consumed = false;
}

static bool player_collision_is_panic(WurmGame* g, WurmCell head) {

    // Wall / terrain
    if (wurm_game_get_terrain(g, head.x, head.y) == IMPASSABLE)
        return true;

    // Self collision
    for (int i = 0; i < g->wurm_len; ++i)
        if (g->wurm[i].x == head.x && g->wurm[i].y == head.y)
            return true;

    // Boss collision
    for (int b = 0; b < g->boss_count; ++b) {
        BossWurm* boss = &g->bosses[b];
        if (!boss->alive) continue;

        for (int i = 0; i < boss->len; ++i)
            if (boss->body[i].x == head.x && boss->body[i].y == head.y)
                return true;
    }

    return false;
}

static bool player_head_to_head(WurmGame* g, WurmCell head) {

    for (int b = 0; b < g->boss_count; ++b) {
        BossWurm* boss = &g->bosses[b];
        if (!boss->alive) continue;

        if (boss->body[0].x == head.x && boss->body[0].y == head.y)
            return true;
    }
    return false;
}

static void player_pre_panic_escape(WurmGame* g) {

    // 1) Only for AI, never for manual play
    if (g->ai_mode == WURM_AI_OFF)
        return;

    // 2) Don’t run this while already in panic
    if (g->panic_mode)
        return;

    WurmDirection dirs[2] = {
        (g->dir + 3) % 4,
        (g->dir + 1) % 4
    };

    for (int i = 0; i < 2; ++i) {
        if (!direction_is_safe(g, g->dir) &&
            direction_is_safe(g, dirs[i]))
        {
            queue_direction(g, dirs[i]);
            break;
        }
    }
}
//END PLAYER PANIC

// Single logical step for PLAYER
static void step_wurm(WurmGame* g) {

    if (wurm_stage_get_type(g->stage) == WURM_STAGE_TYPE_KRIEG)
        // 🏍️ KRIEG never uses step_wurm()
        return;

    if (g->game_over)
        return;

    // Apply queued direction
    if (g->queued_dir != g->dir)
        g->dir = g->queued_dir;

    // Predict head
    WurmCell head = g->wurm[0];
    switch (g->dir) {
        case WURM_DIR_UP:    head.y -= 1; break;
        case WURM_DIR_DOWN:  head.y += 1; break;
        case WURM_DIR_LEFT:  head.x -= 1; break;
        case WURM_DIR_RIGHT: head.x += 1; break;
        default: break;
    }

    // Bite sound
    if (head.x == g->food.x && head.y == g->food.y)
        if (!g->training_mode)
            play_sound_on_channel("fangs_bite", -1);

    // Training exploration
    if (g->training_mode) {
        g->hunger++;
        g->visited_cells[g->wurm[0].y][g->wurm[0].x] = 1;
    }

    // PANIC HANDLING
    if (player_collision_is_panic(g, head)) {

        if (!g->panic_mode && !g->training_mode)
            play_sound_on_channel("kraken_roar", -1);

        if (!g->panic_mode)
            player_enter_panic(g);

        // Head-to-head → boss also panics
        if (player_head_to_head(g, head)) {
            for (int b = 0; b < g->boss_count; ++b) {
                BossWurm* boss = &g->bosses[b];
                if (!boss->alive) continue;

                if (boss->body[0].x == head.x &&
                    boss->body[0].y == head.y)
                {
                    if (!boss->panic_mode) {
                        boss->panic_mode  = true;
                        boss->panic_timer = 2.0f;
                    }
                }
            }
        }

        g->victory = false;
        return;
    }

    // NORMAL MOVEMENT
    for (int i = g->wurm_len - 1; i > 0; --i)
        g->wurm[i] = g->wurm[i - 1];

    g->wurm[0] = head;

    // Food logic (unchanged)
    if (g->stage == WURM_STAGE_00 ||
        g->stage == WURM_STAGE_02 ||
        g->stage == WURM_STAGE_04 ||
        g->stage == WURM_STAGE_06 ||
        g->stage == WURM_STAGE_08 ||
        g->stage == WURM_STAGE_10 ||
        g->stage == WURM_STAGE_12 ||
        g->stage == WURM_STAGE_14 ||
        g->stage == WURM_STAGE_16 ||
        g->stage == WURM_STAGE_18 ||
        g->stage == WURM_STAGE_20)
    {
        bool ate_any = false;

        for (int i = 0; i < g->stage00_food_count; ++i) {
            Stage00Food* f = &g->stage00_food[i];
            if (!f->active) continue;

            if (head.x == f->cell.x && head.y == f->cell.y) {
                ate_any = true;

                if (!g->training_mode)
                    play_sound_on_channel("fangs_bite", -1);

                if (g->stage == WURM_STAGE_00)
                    score_apply_food_stage00(g, f->type, f->poisoned);
                else
                    score_apply_food_player(g, f->type, f->poisoned);

                if (g->game_over || wurm_game_is_in_death_anim(g))
                    return;

                break;
            }
        }

        if (ate_any) {
            if (g->training_mode)
                g->hunger = 0;

            for (int i = 0; i < g->stage00_food_count; ++i)
                g->stage00_food[i].active = false;

            if (g->wurm_len >= g->grid_w * g->grid_h) {
                g->game_over = true;
                g->victory   = true;
                return;
            }

            randomize_stage00_food(g);
        }
    }
    // Maze stages handled elsewhere

    // Tail rule
    if (g->wurm_len <= 1 &&
        !g->game_over &&
        !wurm_game_is_in_death_anim(g))
    {
        start_death_animation(g);
        return;
    }
}

// Boss safety helper for panic recovery
static bool boss_direction_is_safe(WurmGame* g, int b_index, WurmDirection dir) {

    if (b_index < 0 || b_index >= g->boss_count)
        return false;

    BossWurm* b = &g->bosses[b_index];

    if (!b->alive || b->len <= 0)
        return false;

    WurmCell head = b->body[0];

    // Predict next head position
    switch (dir)
    {
        case WURM_DIR_UP:    head.y -= 1; break;
        case WURM_DIR_DOWN:  head.y += 1; break;
        case WURM_DIR_LEFT:  head.x -= 1; break;
        case WURM_DIR_RIGHT: head.x += 1; break;
        case WURM_DIR_NONE:
            break;
    }

    // Bounds check
    if (head.x < 0 || head.x >= g->grid_w ||
        head.y < 0 || head.y >= g->grid_h)
        return false;

    // Self‑collision
    for (int i = 0; i < b->len; ++i)
    {
        if (b->body[i].x == head.x &&
            b->body[i].y == head.y)
            return false;
    }

    // Collision with player wurm
    for (int i = 0; i < g->wurm_len; ++i)
    {
        if (g->wurm[i].x == head.x &&
            g->wurm[i].y == head.y)
            return false;
    }

    // Collision with OTHER bosses
    for (int ob = 0; ob < g->boss_count; ++ob)
    {
        if (ob == b_index) continue;

        BossWurm* other = &g->bosses[ob];
        if (!other->alive) continue;

        for (int i = 0; i < other->len; ++i)
        {
            if (other->body[i].x == head.x &&
                other->body[i].y == head.y)
                return false;
        }
    }

    return true;
}

//BEGIN BOSS PANIC
typedef struct {

    bool panic;
    bool head_to_head;

} BossCollisionResult;

static void boss_enter_panic(WurmGame* g, int b_index) {

    BossWurm* b = &g->bosses[b_index];
    b->panic_mode  = true;
    b->panic_timer = 2.0f;
}

static bool boss_try_escape_head_to_head(WurmGame* g, int b_index, WurmCell* head) {

    BossWurm* b = &g->bosses[b_index];

    WurmDirection left  = (b->dir + 3) % 4;
    WurmDirection right = (b->dir + 1) % 4;

    bool left_safe  = boss_direction_is_safe(g, b_index, left);
    bool right_safe = boss_direction_is_safe(g, b_index, right);

    if (!left_safe && !right_safe)
        return false;

    WurmDirection esc =
        (left_safe && right_safe)
        ? (rng_range(&neat_rng, 2) == 0 ? left : right)
        : (left_safe ? left : right);

    b->dir = esc;
    b->queued_dir = esc;

    // Recompute head
    *head = b->body[0];
    switch (b->dir) {
        case WURM_DIR_UP:    head->y -= 1; break;
        case WURM_DIR_DOWN:  head->y += 1; break;
        case WURM_DIR_LEFT:  head->x -= 1; break;
        case WURM_DIR_RIGHT: head->x += 1; break;
        default: break;
    }

    // Escape must not hit wall
    if (head->x < 0 || head->x >= g->grid_w ||
        head->y < 0 || head->y >= g->grid_h)
        return false;

    return true;
}

static BossCollisionResult boss_should_panic_from_collision(WurmGame* g, int b_index, WurmCell head) {

    BossCollisionResult r = { false, false };
    BossWurm* b = &g->bosses[b_index];

    // Wall
    if (head.x < 0 || head.x >= g->grid_w ||
        head.y < 0 || head.y >= g->grid_h) {
        r.panic = true;
        return r;
    }

    // Self
    for (int i = 0; i < b->len; ++i)
        if (b->body[i].x == head.x && b->body[i].y == head.y) {
            r.panic = true;
            return r;
        }

    // Player
    for (int i = 0; i < g->wurm_len; ++i)
        if (g->wurm[i].x == head.x && g->wurm[i].y == head.y) {
            r.panic = true;
            r.head_to_head = (i == 0);
            return r;
        }

    // Other bosses
    for (int ob = 0; ob < g->boss_count; ++ob) {
        if (ob == b_index) continue;
        BossWurm* other = &g->bosses[ob];
        if (!other->alive) continue;

        for (int i = 0; i < other->len; ++i)
            if (other->body[i].x == head.x && other->body[i].y == head.y) {
                r.panic = true;
                return r;
            }
    }

    return r;
}

static bool boss_try_escape(WurmGame* g, int b) {

    BossWurm* bs = &g->bosses[b];

    WurmDirection left  = (bs->dir + 3) % 4;
    WurmDirection right = (bs->dir + 1) % 4;

    bool left_safe  = boss_direction_is_safe(g, b, left);
    bool right_safe = boss_direction_is_safe(g, b, right);

    if (left_safe && right_safe)
        bs->queued_dir = (rng_range(&neat_rng, 2) == 0 ? left : right);
    else if (left_safe)
        bs->queued_dir = left;
    else if (right_safe)
        bs->queued_dir = right;
    else
        return false;

    return boss_direction_is_safe(g, b, bs->queued_dir);
}

static void boss_update_panic(WurmGame* g, int b, float dt) {

    BossWurm* bs = &g->bosses[b];

    bs->panic_timer -= dt;

    if (boss_try_escape(g, b)) {
        bs->panic_mode = false;
        bs->step_accum = 0.0f;
        return;
    }

    if (bs->panic_timer <= 0.0f) {
        bs->alive = false;
        g->boss_death_anim[b] = true;
        g->boss_death_timer[b] = 1.0f;
        g->boss_death_segment_index[b] = 0;
    }
}
//END BOSS PANIC

static void step_boss_wurm(WurmGame* g, int b_index) {

    if (b_index < 0 || b_index >= g->boss_count)
        return;

    BossWurm* b = &g->bosses[b_index];
    if (!b->alive)
        return;

    // Apply queued direction
    if (b->queued_dir != b->dir)
        b->dir = b->queued_dir;

    // Predict head
    WurmCell head = b->body[0];
    switch (b->dir) {
        case WURM_DIR_UP:    head.y -= 1; break;
        case WURM_DIR_DOWN:  head.y += 1; break;
        case WURM_DIR_LEFT:  head.x -= 1; break;
        case WURM_DIR_RIGHT: head.x += 1; break;
        default: break;
    }

    // Check collisions
    BossCollisionResult col = boss_should_panic_from_collision(g, b_index, head);

    if (col.panic) {
        if (col.head_to_head) {
            // Try escape
            if (boss_try_escape_head_to_head(g, b_index, &head)) {
                // Escape succeeded → continue to movement
            } else {
                // No escape → panic
                boss_enter_panic(g, b_index);
                return;
            }
        } else {
            // Normal panic
            boss_enter_panic(g, b_index);
            return;
        }
    }

    // Move body
    for (int i = b->len - 1; i > 0; --i)
        b->body[i] = b->body[i - 1];

    b->body[0] = head;

    // Food logic
    bool ate_any = false;
    for (int i = 0; i < g->stage00_food_count; ++i) {
        Stage00Food* f = &g->stage00_food[i];
        if (!f->active) continue;

        if (head.x == f->cell.x && head.y == f->cell.y) {
            ate_any = true;
            score_apply_food_boss(g, b, f->type, f->poisoned);
            break;
        }
    }

    if (ate_any) {
        for (int i = 0; i < g->stage00_food_count; ++i)
            g->stage00_food[i].active = false;

        randomize_stage00_food(g);
    }
}

static void update_stage02(WurmGame* g, float dt) {
    // 1) PLAYER AI
    if (!g->panic_mode) {
        WurmAIType mode = wurm_game_get_ai_mode(g);
        g->turn_consumed = false;

        switch (mode) {
            case WURM_AI_GREEDY:       wurm_game_ai_update_greedy(g);       break;
            case WURM_AI_PATH:         wurm_game_ai_update_path(g);         break;
            case WURM_AI_RESTORATION:  wurm_game_ai_update_restoration(g);  break;
            case WURM_AI_NEAT:         wurm_game_ai_update_neat(g);         break;
            default: break;
        }
    }

    // 2) BOSS AI (skip if panicking)
    for (int b = 0; b < g->boss_count; ++b) {
        BossWurm* bs = &g->bosses[b];
        if (!bs->alive) continue;
        if (bs->panic_mode) continue;

        wurm_boss_ai_update_restoration(g, b);
    }

    // 3) Timers
    g->step_accum += dt;
    for (int b = 0; b < g->boss_count; ++b)
        g->bosses[b].step_accum += dt;

    // 4) PLAYER STEP
    if (!g->panic_mode &&
        g->step_accum >= g->step_time &&
        !g->game_over)
    {
        g->step_accum -= g->step_time;

        int prev_score = g->score;
        step_wurm(g);
        g->turn_consumed = false;

        if (g->game_over)
            return;

        if (g->score > prev_score &&
            score_player_reached_boss_victory(g))
        {
            for (int b = 0; b < g->boss_count; ++b) {
                g->bosses[b].alive = false;
                g->boss_death_anim[b] = true;
                g->boss_death_timer[b] = 1.0f;
                g->boss_death_segment_index[b] = 0;
            }
            return;
        }
    }

    // 5) BOSS STEPS
    for (int b = 0; b < g->boss_count; ++b) {
        BossWurm* bs = &g->bosses[b];
        if (!bs->alive) continue;
        if (bs->panic_mode) continue;

        if (bs->step_accum >= bs->step_time) {
            bs->step_accum -= bs->step_time;

            int prev_score = bs->score;
            step_boss_wurm(g, b);

            if (!bs->alive) {
                g->boss_death_anim[b] = true;
                g->boss_death_timer[b] = 1.0f;
                g->boss_death_segment_index[b] = 0;
                continue;
            }

            if (bs->score > prev_score &&
                score_boss_reached_victory(g, bs))
            {
                start_death_animation(g);
                return;
            }
        }
    }

    // 6) Victory if all bosses dead
    bool all_dead = true;
    for (int b = 0; b < g->boss_count; ++b)
        if (g->bosses[b].alive || g->boss_death_anim[b])
            all_dead = false;

    if (all_dead) {
        g->victory = true;
        wurm_trigger_victory_freeze(g);
    }
}

// ⚡ Player boost helper: works in all stages, but only for human control and non-panic
static void update_engine_sound(WurmGame* g) {

    if (!g || g->training_mode) {
        g->engine_sound_state = ENGINE_IDLE;
        return;
    }

    if (!g->boost_active) {
        g->engine_sound_state = ENGINE_IDLE;
        return;
    }
    // If boost is active:
    if (g->engine_sound_state == ENGINE_STARTING) {
        // Check if 850i finished
        if (!Mix_Playing(ENGINE_CHANNEL)) {
            play_sound_looping("850i_2", ENGINE_CHANNEL);
            g->engine_sound_state = ENGINE_RUNNING;
        }
    }
}

static void update_player_boost(WurmGame* g, float dt_seconds) {

    const float BOOST_DELAY  = 0.25f;   // hold for 0.25s

    // If AI is driving, or we are in panic, disable boost and restore step_time if needed
    //if (g->ai_mode != WURM_AI_OFF || g->panic_mode)
    if (g->panic_mode)
    {
        if (g->boost_active)
        {
            g->step_time /= BOOST_FACTOR;   // restore original BOOST_FACTOR = 0.5f
            g->boost_active = false;
        }
        g->boost_hold_time = 0.0f;
        return;
    }

    // Human-controlled, not in panic → check if holding the key in current direction
    InputManager* im = &g->input;

    bool holding =
    (g->dir == WURM_DIR_UP &&
    (im->w.pressed || im->up.pressed ||
    im->c_up.pressed || im->c_lstick_up.pressed)) ||

    (g->dir == WURM_DIR_DOWN &&
    (im->s.pressed || im->down.pressed ||
    im->c_down.pressed || im->c_lstick_down.pressed)) ||

    (g->dir == WURM_DIR_LEFT &&
    (im->a.pressed || im->left.pressed ||
    im->c_left.pressed || im->c_lstick_left.pressed)) ||

    (g->dir == WURM_DIR_RIGHT &&
    (im->d.pressed || im->right.pressed ||
    im->c_right.pressed || im->c_lstick_right.pressed));

    bool holding_mouse_boost = g->mouse_boost;

    //if (holding)
    if (holding || holding_mouse_boost)
    {
        g->boost_hold_time += dt_seconds;
        g->boost_release_grace = 0.0f;   // reset grace timer

        if (!g->boost_active && g->boost_hold_time >= BOOST_DELAY)
        {
            g->boost_active = true;
            g->step_time *= BOOST_FACTOR;   // speed up

            // BOOST START SOUND (universal)
            if (!g->boost_prev_active && g->boost_active)
            {
                if (!g->training_mode) {
                    if (!g->boost_prev_active && g->boost_active) {
                        Mix_HaltChannel(ENGINE_CHANNEL);
                        play_sound_on_channel("850i", ENGINE_CHANNEL);
                        g->engine_sound_state = ENGINE_STARTING;
                    }
                }
            }
            g->boost_prev_active = g->boost_active;
        }
    }
    else
    {
        if (!holding && !holding_mouse_boost)
        {

            // ⭐ Start grace timer
            g->boost_release_grace += dt_seconds;

            const float BOOST_GRACE = 0.06f; // 60 ms

            // If still within grace window → KEEP BOOST
            if (g->boost_release_grace < BOOST_GRACE)
                return;

            // ⭐ Grace expired → stop boost normally
            // If boost was active last frame → now ended
            if (g->boost_prev_active)
            {
                // Restore speed
                if (g->boost_active)
                    g->step_time /= BOOST_FACTOR;

                if (!g->training_mode) {
                    // Stop engine sound
                    Mix_HaltChannel(ENGINE_CHANNEL);
                     // Play blow-off once
                    play_sound_on_channel("Turbo_Blow_Off", ENGINE_CHANNEL);
                }

                g->engine_sound_state = ENGINE_IDLE;
            }

            // Reset boost state
            g->boost_active = false;
            g->boost_hold_time = 0.0f;
            g->boost_prev_active = false;
        }
    }
}

static void update_krieg_mode(WurmGame* g, float dt);       // 🏍️
void update_fresser_mode(WurmGame* g, float dt);            // 👾

void wurm_game_update(WurmGame* game, float dt_seconds) {   // 🐍
    if (!game)
        return;

    // ⭐ GLOBAL VICTORY FREEZE HANDLER ⭐ (FRESSER has its own version!)
    if (wurm_handle_victory_freeze(game, dt_seconds))
        return;

    // ⌨️ FRAME-BASED INPUT POLLING (snappy movement)
    InputManager_Update(&game->input);
    InputManager* im = &game->input;

    if (im->up.justPressed ||
        im->w.justPressed ||
        im->c_up.justPressed ||
        im->c_lstick_up.justPressed)
    {
        wurm_game_turn_up(game);
    }

    if (im->down.justPressed ||
        im->s.justPressed ||
        im->c_down.justPressed ||
        im->c_lstick_down.justPressed)
    {
        wurm_game_turn_down(game);
    }

    if (im->left.justPressed ||
        im->a.justPressed ||
        im->c_left.justPressed ||
        im->c_lstick_left.justPressed)
    {
        wurm_game_turn_left(game);
    }

    if (im->right.justPressed ||
        im->d.justPressed ||
        im->c_right.justPressed ||
        im->c_lstick_right.justPressed)
    {
        wurm_game_turn_right(game);
    }

    // L2 → TRAIN NEAT (toggle start/cancel)
    if (im->c_l2.justPressed) {
        if (wurm_game_is_training(game)) {
            neat_cancel_requested = true;
        } else {
            neat_cancel_requested = false;
            push_state(get_wurm_gsm(), create_neat_training_state(200));
        }
    }

    // R2 → CHEAT
    if (im->c_r2.justPressed) {
        wurm_game_force_stage02(game);
        wurm_update_music_for_stage(game);

        // ⭐ PENALTY: Reset highscore
        wurm_game_set_highscore(game, 0);

        // Optional: also reset pending calories / drip
        wurm_game_set_pending_calories(game, 0);
        wurm_game_set_drip_active(game, false);
    }

    // 🏍️ KRIEG MODE
    WurmStageType type = wurm_stage_get_type(game->stage);
    if (type == WURM_STAGE_TYPE_KRIEG) {
        update_krieg_mode(game, dt_seconds);
        return;
    }

    // 👾 FRESSER MODE
    if (type == WURM_STAGE_TYPE_FRESSA) {
        update_fresser_mode(game, dt_seconds);
        return;
    }

    // 🐍 NORMAL HYPERWURM MODES
    if (game->game_over)
        return;

    // 0) PLAYER death animation
    if (game->death_anim)
    {
        game->death_timer -= dt_seconds;

        if (game->death_timer <= 0.0f)
        {
            game->game_over = true;
            return;
        }

        float segment_time = 1.0f / game->wurm_len;
        int forward = (int)((1.0f - game->death_timer) / segment_time);
        int reversed = (game->wurm_len - 1) - forward;

        if (reversed > game->death_segment_index)
            game->death_segment_index = reversed;

        return;
    }

    // 1) BOSS death animations (multi‑boss)
    bool any_boss_animating = false;

    for (int b = 0; b < game->boss_count; ++b)
    {
        if (!game->boss_death_anim[b])
            continue;

        any_boss_animating = true;

        game->boss_death_timer[b] -= dt_seconds;

        BossWurm* bs = &game->bosses[b];

        float segment_time = 1.0f / bs->len; // BUG? see KRIEG!
        int forward = (int)((1.0f - game->boss_death_timer[b]) / segment_time);

        if (forward > game->boss_death_segment_index[b])
            game->boss_death_segment_index[b] = forward;

        // Trigger particles
        if (forward < bs->len)
        {
            int idx = (bs->len - 1) - forward;
            game->boss_explode_index[b] = idx;
        }

        // Animation finished?
        if (game->boss_death_timer[b] <= 0.0f)
        {
            game->boss_death_anim[b] = false;
        }
    }

    // If ANY boss is animating, wait until all are done
    if (any_boss_animating)
    {
        bool all_done = true;
        for (int b = 0; b < game->boss_count; ++b)
            if (game->boss_death_anim[b])
                all_done = false;

        if (!all_done)
            return;

        // All bosses finished exploding → victory
        if (game->stage == WURM_STAGE_02)
            game->last_reward = PW_GREEN;
        else if (game->stage == WURM_STAGE_06)
            game->last_reward = PW_BLUE;
        else if (game->stage == WURM_STAGE_20)
            game->last_reward = PW_RED;
        else
            game->last_reward = PW_NONE;

        wurm_trigger_victory_freeze(game);
        return;
    }

    // Stage classification
    WurmStage s = game->stage;

    bool is_boss_stage =
    (s == WURM_STAGE_02 ||
    s == WURM_STAGE_06 ||
    s == WURM_STAGE_20);

    bool is_maze_stage =
    (s == WURM_STAGE_01 ||
    s == WURM_STAGE_03 ||
    s == WURM_STAGE_05 ||
    s == WURM_STAGE_07 ||
    s == WURM_STAGE_09 ||
    s == WURM_STAGE_11 ||
    s == WURM_STAGE_13 ||
    s == WURM_STAGE_15 ||
    s == WURM_STAGE_17 ||
    s == WURM_STAGE_19);

    bool is_stage00 = (s == WURM_STAGE_00);

    // Shared boost logic
    update_player_boost(game, dt_seconds);
    update_engine_sound(game);

    // 🕒 STAGE00 survival timer logic
    if (is_stage00)
    {
        // Drain timer
        float drain = game->stage00_drain_rate * game->stage00_drain_multiplier;
        game->stage00_timer -= drain * dt_seconds;

        if (game->stage00_timer <= 0.0f)
        {
            game->stage00_timer = 0.0f;
            game->victory = true;
            wurm_trigger_victory_freeze(game);
            return;
        }

        // Difficulty scaling (every 2 minutes)
        game->stage00_time_accum += dt_seconds;

        if (game->stage00_time_accum >= 120.0f)
        {
            game->stage00_time_accum = 0.0f;
            game->stage00_drain_multiplier *= 2.0f; // x2, x4, x8...
        }
    }

    // BOSS STAGES (multi‑boss)
    if (is_boss_stage)
    {
        // BOSS PANIC HANDLING
        for (int b = 0; b < game->boss_count; ++b) {
            BossWurm* bs = &game->bosses[b];
            if (!bs->alive) continue;

            if (bs->panic_mode)
                boss_update_panic(game, b, dt_seconds);
        }

        // PLAYER PANIC HANDLING
        if (game->panic_mode) {
            if (player_update_panic(game, dt_seconds))
                return; // panic resolved or death
        }
        else {
            // AI-only pre-panic escape
            player_pre_panic_escape(game);
        }

        // Delegate to Stage 02 logic
        update_stage02(game, dt_seconds);
        return;
    }

    // NON‑BOSS STAGES
    // 1) AI-only pre-panic escape
    if (!game->panic_mode && game->ai_mode != WURM_AI_OFF)
    {
        WurmDirection dirs[2] = {
            (game->dir + 3) % 4,
            (game->dir + 1) % 4
        };

        for (int i = 0; i < 2; ++i)
        {
            if (!direction_is_safe(game, game->dir) &&
                direction_is_safe(game, dirs[i]))
            {
                queue_direction(game, dirs[i]);
                break;
            }
        }
    }

    // 2) Player panic mode
    if (game->panic_mode) {

        if (player_update_panic(game, dt_seconds))
            return;
    }

    // 3) Normal movement accumulation
    game->step_accum += dt_seconds;

    while (game->step_accum >= game->step_time && !game->game_over)
    {
        game->step_accum -= game->step_time;

        // Player AI
        WurmAIType mode = wurm_game_get_ai_mode(game);
        game->turn_consumed = false;

        if (mode == WURM_AI_GREEDY)
            wurm_game_ai_update_greedy(game);
        else if (mode == WURM_AI_PATH)
            wurm_game_ai_update_path(game);
        else if (mode == WURM_AI_RESTORATION)
            wurm_game_ai_update_restoration(game);
        else if (mode == WURM_AI_NEAT)
            wurm_game_ai_update_neat(game);

        // Maze stages
        if (is_maze_stage)
        {
            step_wurm(game);
            game->turn_consumed = false;

            if (game->game_over)
                break;

            int hx = game->wurm[0].x;
            int hy = game->wurm[0].y;
            int f = game->food_map[hy][hx];

            if (f >= 0)
            {
                if (!game->training_mode)
                    play_sound_on_channel("fangs_bite", -1);

                score_apply_food_player(game, f, false);

                game->food_map[hy][hx] = -1;
                game->remaining_food--;

                if (game->remaining_food <= 0)
                {
                    wurm_trigger_victory_freeze(game);
                    return;
                }
            }
            continue;
        }

        // Field stages (including STAGE00)
        step_wurm(game);
        game->turn_consumed = false;

        if (game->game_over)
            break;
        // STAGE00 no longer uses score victory
        // Victory is handled by timer reaching 0
    }
}

// Queries
GameStateManager* wurm_gsm = NULL;

GameStateManager* get_wurm_gsm(void) {
    return wurm_gsm;
}

bool wurm_game_is_game_over(const WurmGame *game) {

    return game ? game->game_over : true;
}

bool wurm_game_is_victory(const WurmGame *game) {

    return game ? game->victory : false;
}

int wurm_game_get_score(const WurmGame *game) {

    return game ? game->score : 0;
}

int wurm_game_get_wurm_length(const WurmGame *game) {

    return game ? game->wurm_len : 0;
}

WurmDirection wurm_game_get_direction(const WurmGame *game) {

    return game ? game->dir : WURM_DIR_RIGHT;
}

const WurmCell *wurm_game_get_wurm_cells(const WurmGame *game, int *out_count) {

    if (!game) {
        if (out_count) *out_count = 0;
        return NULL;
    }

    if (out_count) *out_count = game->wurm_len;
    return game->wurm;
}

WurmCell wurm_game_get_food_cell(const WurmGame *game) {

    WurmCell c = {0, 0};
    if (!game) return c;
    return game->food;

}

void wurm_game_get_head_position(const WurmGame* game, int* out_x, int* out_y) {
    if (!game || !out_x || !out_y) return;

    *out_x = game->wurm[0].x;
    *out_y = game->wurm[0].y;
}

Food wurm_game_get_food_type(const WurmGame* game) {
    return game->food_type;
}

int wurm_game_get_death_segment_index(const WurmGame* game) {
    return game ? game->death_segment_index : -1;
}

void wurm_game_set_death_segment_index(WurmGame* game, int idx) {
    if (!game) return;
    game->death_segment_index = idx;
}

void wurm_game_clear_death_segment_index(WurmGame* game) {
    if (game) game->death_segment_index = -1;
}

bool wurm_game_is_in_panic(const WurmGame* game) {
    return game ? game->panic_mode : false;
}

float wurm_game_get_panic_timer(const WurmGame* game) {
    return game ? game->panic_timer : 0.0f;
}

bool wurm_game_is_in_death_anim(const WurmGame* game) {
    return game ? game->death_anim : false;
}

float wurm_game_get_death_timer(const WurmGame* game) {
    return game ? game->death_timer : 0.0f;
}

WurmTerrain wurm_game_get_terrain(const WurmGame* g, int x, int y) {
    if (!g) return IMPASSABLE;

    // Out of bounds is always wall
    if (x < 0 || x >= g->grid_w || y < 0 || y >= g->grid_h)
        return IMPASSABLE;

    return g->terrain[y][x];
}

int wurm_game_get_food_at(const WurmGame* g, int x, int y) {
    if (x < 0 || x >= STAGE_WIDTH) return -1;
    if (y < 0 || y >= STAGE_HEIGHT) return -1;
    return g->food_map[y][x];
}

int wurm_game_get_remaining_food(const WurmGame* g) {
    return g->remaining_food;
}

int wurm_game_get_stage00_food_count(const WurmGame* g) {
    if (!g) return 0;

    WurmStageType type = wurm_stage_get_type(g->stage);

    // Field + Boss stages use Stage00 multi-food
    if (type == WURM_STAGE_TYPE_FIELD ||
        type == WURM_STAGE_TYPE_BOSS)
    {
        return g->stage00_food_count;
    }

    return 0;
}

bool wurm_game_get_stage00_food(const WurmGame* g,
                                int index,
                                WurmCell* out_cell,
                                Food* out_type,
                                bool* out_poisoned) {

    if (!g) return false;

    WurmStageType type = wurm_stage_get_type(g->stage);

    // Only field + boss stages use Stage00 multi-food
    if (type != WURM_STAGE_TYPE_FIELD &&
        type != WURM_STAGE_TYPE_BOSS)
        return false;

    if (index < 0 || index >= g->stage00_food_count)
        return false;

    const Stage00Food* f = &g->stage00_food[index];
    if (!f->active)
        return false;

    if (out_cell)     *out_cell     = f->cell;
    if (out_type)     *out_type     = f->type;
    if (out_poisoned) *out_poisoned = f->poisoned;

    return true;
}

void wurm_game_set_ai_mode(WurmGame* game, WurmAIType mode) {
    if (!game) return;
    game->ai_mode = mode;
}

WurmAIType wurm_game_get_ai_mode(const WurmGame* game) {
    if (!game) return WURM_AI_OFF;
    return game->ai_mode;
}

RNG* wurm_get_rng(WurmGame* g) {
    return &g->rng;
}

bool wurm_game_is_training(const WurmGame* g) {
    return g->training_mode;
}

PasswordReward wurm_game_get_last_reward(const WurmGame* g) {
    return g ? g->last_reward : PW_NONE;
}

void wurm_game_clear_last_reward(WurmGame* g) {
    if (g) g->last_reward = PW_NONE;
}

WurmStage wurm_game_get_stage(const WurmGame* g) {
    return g ? g->stage : WURM_STAGE_00;
}

void wurm_game_set_stage(WurmGame* g, WurmStage stage) {
    if (!g) return;

    g->stage = stage;
    g->stage_victory = false;
    g->remaining_food = 0;

    // Reset maze path index when entering a maze stage
    if (wurm_stage_get_type(stage) == WURM_STAGE_TYPE_MAZE) {
        g->stage01_step_index = 0;
    }

    // 🎼 update music for this stage
    wurm_update_music_for_stage(g);
}

// Boss getter
int wurm_game_get_boss_score(const WurmGame* g, int b)
{
    if (!g || b < 0 || b >= g->boss_count)
        return 0;

    return g->bosses[b].alive ? g->bosses[b].score : 0;
}

bool wurm_game_is_boss_alive(const WurmGame* g, int b)
{
    if (!g || b < 0 || b >= g->boss_count)
        return false;

    return g->bosses[b].alive;
}

int wurm_game_get_boss_target_score(const WurmGame* g)
{
    return g ? g->boss_victory_score : 0;
}

const WurmCell* wurm_game_get_boss_cells(const WurmGame* g, int b, int* out_count)
{
    if (!g || b < 0 || b >= g->boss_count)
    {
        if (out_count) *out_count = 0;
        return NULL;
    }

    const BossWurm* bs = &g->bosses[b];

    // Allow reading body during death animation
    if (!bs->alive && !g->boss_death_anim[b])
    {
        if (out_count) *out_count = 0;
        return NULL;
    }

    if (out_count)
        *out_count = bs->len;

    return bs->body;
}

float wurm_game_get_boss_step_time(const WurmGame* g, int b)
{
    if (!g || b < 0 || b >= g->boss_count)
        return 0.0f;

    return g->bosses[b].step_time;
}

bool wurm_game_is_boss_in_panic(const WurmGame* g, int b)
{
    if (!g || b < 0 || b >= g->boss_count)
        return false;

    return g->bosses[b].panic_mode;
}

float wurm_game_get_boss_panic_timer(const WurmGame* g, int b)
{
    if (!g || b < 0 || b >= g->boss_count)
        return 0.0f;

    return g->bosses[b].panic_timer;
}

void wurm_game_set_boss_explode_index(WurmGame* g, int b, int idx)
{
    if (!g || b < 0 || b >= g->boss_count)
        return;

    g->boss_explode_index[b] = idx;
}

int wurm_game_get_boss_explode_index(const WurmGame* g, int b)
{
    if (!g || b < 0 || b >= g->boss_count)
        return -1;

    return g->boss_explode_index[b];
}

void wurm_game_clear_boss_explode_index(WurmGame* g, int b)
{
    if (!g || b < 0 || b >= g->boss_count)
        return;

    g->boss_explode_index[b] = -1;
}

bool wurm_game_is_boss_in_death_anim(const WurmGame* g, int b)
{
    if (!g || b < 0 || b >= g->boss_count)
        return false;

    return g->boss_death_anim[b];
}

SDL_Color wurm_game_get_boss_color(const WurmGame* g, int b)
{
    if (!g || b < 0 || b >= g->boss_count)
        return COLOR_WHITE;

    return g->bosses[b].color;
}

int wurm_game_get_boss_count(const WurmGame* g)
{
    return g ? g->boss_count : 0;
}

WurmDirection wurm_game_get_boss_direction(const WurmGame* g, int b)
{
    if (!g || b < 0 || b >= g->boss_count)
        return WURM_DIR_RIGHT; // fallback

    return g->bosses[b].dir;
}

void wurm_game_get_boss_tile(const WurmGame* g, int b, int* out_x, int* out_y)
{
    *out_x = g->bosses[b].body[0].x;
    *out_y = g->bosses[b].body[0].y;
}

float wurm_game_get_boss_px(const WurmGame* g, int b)
{
    return g->bosses[b].px;
}

float wurm_game_get_boss_py(const WurmGame* g, int b)
{
    return g->bosses[b].py;
}

bool wurm_game_is_boss_vulnerable(const WurmGame* g, int boss_index)
{
    if (!g || boss_index < 0 || boss_index >= g->boss_count)
        return false;

    return g->bosses[boss_index].mode == BOSSMODE_VERWUNDBAR;
}

float wurm_game_get_vulnerable_elapsed(const WurmGame* g)
{
    return g->vulnerable_total - g->vulnerable_timer;
}

int wurm_game_get_dir_dx(WurmDirection dir)
{
    return dir_dx[dir];
}

int wurm_game_get_dir_dy(WurmDirection dir)
{
    return dir_dy[dir];
}

bool wurm_game_is_vulnerable_flashing(const WurmGame* g)
{
    if (!g) return false;
    return g->vulnerable_flashing;
}

float wurm_game_get_state_time(const WurmGame* g)
{
    if (!g) return 0.0f;
    return g->state_timer;
}

float wurm_game_get_step_time(const WurmGame* g) {
    return g ? g->step_time : 0.0f;
}

bool wurm_game_is_boosting(const WurmGame* g)
{
    return g && g->boost_active;
}

int wurm_game_get_grid_w(const WurmGame* g) {
    return g->grid_w;
}

int wurm_game_get_grid_h(const WurmGame* g) {
    return g->grid_h;
}

int wurm_game_get_stage_message_line_count(const WurmGame* g) {
    if (!g) return 0;
    return g->stage_message_line_count;
}

const char* wurm_game_get_stage_message_line(const WurmGame* g, int index) {
    if (!g) return "";
    if (index < 0 || index >= g->stage_message_line_count) return "";
    return g->stage_message_lines[index];
}

// Food getter
bool wurm_game_is_fruit_active(const WurmGame* g)
{
    return g && g->fruit_active;
}

int wurm_game_get_fruit_x(const WurmGame* g)
{
    return g ? g->fruit_x : -1;
}

int wurm_game_get_fruit_y(const WurmGame* g)
{
    return g ? g->fruit_y : -1;
}

Food wurm_game_get_fruit_type(const WurmGame* g)
{
    return g ? g->fruit_type : SYM_ORANGE;
}

float wurm_game_get_stage00_timer(const WurmGame* g)
{
    return g->stage00_timer;
}

bool wurm_game_is_victory_freeze(const WurmGame* g)
{
    return g->victory_freeze;
}

const char* wurm_game_get_victory_message(const WurmGame* g)
{
    return g->victory_message;
}

float wurm_game_get_fress_px(const WurmGame* g)
{
    return g ? g->fress_px : 0.0f;
}

float wurm_game_get_fress_py(const WurmGame* g)
{
    return g ? g->fress_py : 0.0f;
}

int wurm_game_get_fress_lives(const WurmGame* g) {
    return g->fress_lives;
}

bool wurm_game_is_boss_besiegt(const WurmGame* g, int index)
{
    if (!g || index < 0 || index >= g->boss_count)
        return false;

    return g->bosses[index].mode == BOSSMODE_BESIEGT;
}

KriegEvent* wurm_game_get_krieg_event(WurmGame* g) {
    return &g->krieg_event;
}

KriegPowerup* wurm_game_get_krieg_powerup(WurmGame* g) {
    return &g->krieg_powerup;
}

bool wurm_game_is_fresser_intro_playing(const WurmGame* g) {
    return g->fresser_intro_playing;
}

Uint32 wurm_game_get_fresser_intro_start(const WurmGame* g) {
    return g->fresser_intro_start_time;
}

void wurm_game_set_fresser_intro_playing(WurmGame* g, bool value) {
    g->fresser_intro_playing = value;
}

void wurm_game_set_fresser_intro_start(WurmGame* g, Uint32 ticks) {
    g->fresser_intro_start_time = ticks;
}

// Mouse controlls via AI
void wurm_game_set_mouse_ai(WurmGame* g, bool active) {
    g->mouse_ai_active = active;
}

void wurm_game_set_mouse_target(WurmGame* g, int tx, int ty) {
    g->mouse_target.x = tx;
    g->mouse_target.y = ty;
}

void wurm_game_set_mouse_boost(WurmGame* g, bool active) {
    g->mouse_boost = active;
}

void wurm_game_set_greedy_player_flag(WurmGame* g, bool v) {
    g->greedy_enabled_by_player = v;
}

bool wurm_game_get_greedy_player_flag(const WurmGame* g) {
    return g->greedy_enabled_by_player;
}

int wurm_game_get_highscore(const WurmGame* g) {
    return g->highscore;
}

void wurm_game_set_highscore(WurmGame* g, int value) {
    if (!g) return;
    g->highscore = value;
    if (g->highscore < 0)
        g->highscore = 0;
}

void wurm_game_add_highscore(WurmGame* g, int amount) {
    g->highscore += amount;
    if (g->highscore < 0) g->highscore = 0;
}

int wurm_game_get_pending_calories(const WurmGame* g) {
    return g->pending_calories;
}

void wurm_game_set_pending_calories(WurmGame* g, int value) {
    g->pending_calories = value;
}

bool wurm_game_is_drip_active(const WurmGame* g) {
    return g->drip_active;
}

void wurm_game_set_drip_active(WurmGame* g, bool active) {
    g->drip_active = active;
}

// End of Queries

// NOTE: Wurm AI's
static WurmDirection opposite(WurmDirection d) {
    switch (d) {
        case WURM_DIR_UP: return WURM_DIR_DOWN;
        case WURM_DIR_DOWN: return WURM_DIR_UP;
        case WURM_DIR_LEFT: return WURM_DIR_RIGHT;
        case WURM_DIR_RIGHT: return WURM_DIR_LEFT;
        case WURM_DIR_NONE:
          break;
        }
    return d;
}

static bool is_safe(const WurmGame* g, WurmDirection d) {
    return direction_is_safe((WurmGame*)g, d);
}

static float dist2(int x1, int y1, int x2, int y2) {
    float dx = (float)(x1 - x2);
    float dy = (float)(y1 - y2);
    return dx*dx + dy*dy;
}

// WURM_AI_GREEDY
void wurm_game_ai_update_greedy(WurmGame* g) {
    if (!g || g->game_over) return;

    //BEGIN 🖱️
    // Mouse override: chase clicked tile
    if (g->mouse_ai_active) {

        int hx = g->wurm[0].x;
        int hy = g->wurm[0].y;

        int tx = g->mouse_target.x;
        int ty = g->mouse_target.y;

        WurmDirection best = g->dir;
        float best_score = 1e9f;

        WurmDirection dirs[4] = {
            WURM_DIR_UP, WURM_DIR_DOWN,
            WURM_DIR_LEFT, WURM_DIR_RIGHT
        };

        for (int i = 0; i < 4; i++) {
            WurmDirection d = dirs[i];

            if (d == opposite(g->dir))
                continue;

            if (!is_safe(g, d))
                continue;

            int nx = hx, ny = hy;
            if (d == WURM_DIR_UP)    ny--;
            if (d == WURM_DIR_DOWN)  ny++;
            if (d == WURM_DIR_LEFT)  nx--;
            if (d == WURM_DIR_RIGHT) nx++;

            //float score = dist2(nx, ny, tx, ty);
            float score = abs(nx - tx) + abs(ny - ty);

            if (score < best_score) {
                best_score = score;
                best = d;
            }
        }

        switch (best) {
            case WURM_DIR_UP:    wurm_game_turn_up(g);    break;
            case WURM_DIR_DOWN:  wurm_game_turn_down(g);  break;
            case WURM_DIR_LEFT:  wurm_game_turn_left(g);  break;
            case WURM_DIR_RIGHT: wurm_game_turn_right(g); break;
            default: break;
        }

        return; // skip normal greedy logic
    }
    //END 🖱️

    // Mazes, e.g. Stage01;
    WurmStageType type = wurm_stage_get_type(g->stage); // MAZE → use maze Hamilton path instead of greedy
    if (type == WURM_STAGE_TYPE_MAZE) {
        wurm_game_ai_update_path(g); // reuse maze logic
        return;
    }

    // Stage00: Multi-food + poison
    int hx = g->wurm[0].x;
    int hy = g->wurm[0].y;

    // 1) Choose best target food
    int best_food_index = -1;
    float best_food_score = 1e9f;

    int food_count = wurm_game_get_stage00_food_count(g);

    for (int i = 0; i < food_count; i++) {

        WurmCell fc;
        Food ftype;
        bool poisoned;

        if (!wurm_game_get_stage00_food(g, i, &fc, &ftype, &poisoned))
            continue;

        // If wurm_len == 1 → poison = instant death → skip entirely
        if (poisoned && g->wurm_len <= 1)
            continue;

        float base_dist = dist2(hx, hy, fc.x, fc.y);

        // Poison penalty
        float poison_penalty = poisoned ? 100.0f : 0.0f;

        float score = base_dist + poison_penalty;

        if (score < best_food_score) {
            best_food_score = score;
            best_food_index = i;
        }
    }

    // If somehow no food was chosen (should not happen), fallback to no-op
    if (best_food_index < 0)
        return;

    // Get chosen target food
    WurmCell target = {0, 0};
    Food target_type = SYM_CHERRY;
    bool target_poisoned = false;

    wurm_game_get_stage00_food(g, best_food_index, &target, &target_type, &target_poisoned);

    // 2) Evaluate directions toward the chosen target
    WurmDirection dirs[4] = {
        WURM_DIR_UP, WURM_DIR_DOWN,
        WURM_DIR_LEFT, WURM_DIR_RIGHT
    };

    WurmDirection best_dir = g->dir;
    float best_score = 1e9f;

    // Precompute poison positions for danger proximity
    WurmCell poison_cells[STAGE00_MAX_FOOD];
    int poison_count = 0;

    for (int i = 0; i < food_count; i++) {
        WurmCell fc;
        Food ft;
        bool poisoned;
        if (wurm_game_get_stage00_food(g, i, &fc, &ft, &poisoned) && poisoned) {
            poison_cells[poison_count++] = fc;
        }
    }

    for (int i = 0; i < 4; i++) {
        WurmDirection d = dirs[i];

        if (d == opposite(g->dir))
            continue;

        if (!is_safe(g, d))
            continue;

        int nx = hx, ny = hy;
        switch (d) {
            case WURM_DIR_UP:    ny--; break;
            case WURM_DIR_DOWN:  ny++; break;
            case WURM_DIR_LEFT:  nx--; break;
            case WURM_DIR_RIGHT: nx++; break;
            case WURM_DIR_NONE:
              break;
            }

        // Base score: distance to target food
        float score = dist2(nx, ny, target.x, target.y);

        // Add danger penalty if moving closer to poison
        for (int p = 0; p < poison_count; p++) {
            float old_dist = dist2(hx, hy, poison_cells[p].x, poison_cells[p].y);
            float new_dist = dist2(nx, ny, poison_cells[p].x, poison_cells[p].y);

            if (new_dist < old_dist) {
                score += 1.0f; // danger penalty
            }
        }

        if (score < best_score) {
            best_score = score;
            best_dir = d;
        }
    }

    // 3) Issue turn command
    switch (best_dir) {
        case WURM_DIR_UP:    wurm_game_turn_up(g); break;
        case WURM_DIR_DOWN:  wurm_game_turn_down(g); break;
        case WURM_DIR_LEFT:  wurm_game_turn_left(g); break;
        case WURM_DIR_RIGHT: wurm_game_turn_right(g); break;
        case WURM_DIR_NONE:
          break;
        }
}


static WurmDirection turn_left_dir(WurmDirection d) {
    switch (d) {
        case WURM_DIR_UP:    return WURM_DIR_LEFT;
        case WURM_DIR_DOWN:  return WURM_DIR_RIGHT;
        case WURM_DIR_LEFT:  return WURM_DIR_DOWN;
        case WURM_DIR_RIGHT: return WURM_DIR_UP;
        case WURM_DIR_NONE:
          break;
        }
    return d;
}

static WurmDirection turn_right_dir(WurmDirection d) {
    switch (d) {
        case WURM_DIR_UP:    return WURM_DIR_RIGHT;
        case WURM_DIR_DOWN:  return WURM_DIR_LEFT;
        case WURM_DIR_LEFT:  return WURM_DIR_UP;
        case WURM_DIR_RIGHT: return WURM_DIR_DOWN;
        case WURM_DIR_NONE:
          break;
        }
    return d;
}

static bool cell_is_poisoned_stage00(const WurmGame* g, int x, int y) {

    if (!g)
        return false;

    WurmStageType type = wurm_stage_get_type(g->stage);

    // MAZE stages do not use Stage00-style food at all
    if (type == WURM_STAGE_TYPE_MAZE)
        return false;

    // FIELD + BOSS stages use Stage00-style multi-food logic
    int count = wurm_game_get_stage00_food_count(g);

    for (int i = 0; i < count; ++i) {
        WurmCell c;
        Food t;
        bool poisoned;

        if (!wurm_game_get_stage00_food(g, i, &c, &t, &poisoned))
            continue;

        if (poisoned && c.x == x && c.y == y)
            return true;
    }

    return false;
}

static bool cell_is_wurm(const WurmGame* g, int x, int y) {

    if (!g) return false;
    for (int i = 0; i < g->wurm_len; ++i) {
        if (g->wurm[i].x == x && g->wurm[i].y == y)
            return true;
    }
    return false;
}

static bool poison_cell_still_exists(const WurmGame* g) {

    if (!g || !g->last_poison_valid)
        return false;

    int count = wurm_game_get_stage00_food_count(g);
    for (int i = 0; i < count; ++i) {
        WurmCell c;
        Food t;
        bool poisoned;
        if (!wurm_game_get_stage00_food(g, i, &c, &t, &poisoned))
            continue;

        if (poisoned &&
            c.x == g->last_poison_x &&
            c.y == g->last_poison_y) {
            return true;
            }
    }
    return false;
}

// WURM_AI_PATH
void wurm_game_ai_update_path(WurmGame* g) {

    if (!g || g->game_over)
        return;

    WurmStage s = g->stage;
    WurmStageType type = wurm_stage_get_type(s);

    // FIELD + BOSS use dynamic Hamilton cycle
    // MAZE uses handcrafted route
    bool is_field_or_boss = (type != WURM_STAGE_TYPE_MAZE);

    // MAZE STAGES: target-cell Hamilton path
    if (!is_field_or_boss) {

        int cycle_len = 0;
        const HCell* cycle = wurm_get_maze_cycle(s, &cycle_len);
        if (!cycle || cycle_len <= 0)
            return;

        int idx = g->stage01_step_index;
        if (idx < 0 || idx >= cycle_len)
            idx = 0;

        int hx = g->wurm[0].x;
        int hy = g->wurm[0].y;

        HCell target = cycle[idx];

        // If we're already at this step's target, advance to next
        if (hx == target.x && hy == target.y) {
            idx++;
            if (idx >= cycle_len)
                idx = 0;

            g->stage01_step_index = idx;
            target = cycle[idx];
        }

        int nx = target.x;
        int ny = target.y;

        if (ny < hy)      wurm_game_turn_up(g);
        else if (ny > hy) wurm_game_turn_down(g);
        else if (nx < hx) wurm_game_turn_left(g);
        else if (nx > hx) wurm_game_turn_right(g);

        return;
    }

    // FIELD / BOSS STAGES: Hamilton cycle + detours
    int w = g->grid_w;
    int cycle_len = g->ham_cycle_len;
    if (cycle_len <= 0)
        return;

    int hx = g->wurm[0].x;
    int hy = g->wurm[0].y;
    int head_cell = hy * w + hx;

    // Find current index of head in the dynamic cycle
    int idx = -1;
    for (int i = 0; i < cycle_len; ++i) {
        if (g->ham_cycle[i] == head_cell) {
            idx = i;
            break;
        }
    }
    if (idx < 0)
        return;

    // Handle detour mode (poison or tail)
    if (g->detour_mode) {

        WurmDirection base = g->detour_forward_dir;
        WurmDirection step_dir;

        // Poison detour (4 steps): L, F, F, R
        // Tail detour   (8 steps): L, F, F, F, F, R, F, F
        if (g->detour_step == 0) {
            step_dir = g->detour_start_dir;
        }
        else if (g->detour_step < g->detour_length - 3) {
            step_dir = base;
        }
        else if (g->detour_step == g->detour_length - 3) {
            step_dir = turn_right_dir(base);
        }
        else {
            step_dir = base;
        }

        if (!is_safe(g, step_dir)) {
            g->detour_mode = false;
        } else {
            switch (step_dir) {
                case WURM_DIR_UP:    wurm_game_turn_up(g);    break;
                case WURM_DIR_DOWN:  wurm_game_turn_down(g);  break;
                case WURM_DIR_LEFT:  wurm_game_turn_left(g);  break;
                case WURM_DIR_RIGHT: wurm_game_turn_right(g); break;
                case WURM_DIR_NONE:
                  break;
                }

            g->detour_step++;
            if (g->detour_step >= g->detour_length)
                g->detour_mode = false;

            return;
        }
    }

    // Normal Hamilton logic
    int next = idx + 1;
    if (next >= cycle_len)
        next = 0;

    int next_cell = g->ham_cycle[next];
    int nx = next_cell % w;
    int ny = next_cell / w;

    WurmDirection forward_dir = g->dir;
    if (ny < hy)      forward_dir = WURM_DIR_UP;
    else if (ny > hy) forward_dir = WURM_DIR_DOWN;
    else if (nx < hx) forward_dir = WURM_DIR_LEFT;
    else if (nx > hx) forward_dir = WURM_DIR_RIGHT;

    bool forward_poison = cell_is_poisoned_stage00(g, nx, ny);
    bool forward_body   = cell_is_wurm(g, nx, ny);

    if (g->last_poison_valid && !poison_cell_still_exists(g))
        g->last_poison_valid = false;

    if (forward_poison || forward_body) {

        // POISON detour
        if (forward_poison) {

            if (g->last_poison_valid &&
                g->last_poison_x == nx &&
                g->last_poison_y == ny) {
                // Already tried → eat it
                } else {
                    g->last_poison_valid = true;
                    g->last_poison_x     = nx;
                    g->last_poison_y     = ny;

                    WurmDirection left0  = turn_left_dir(forward_dir);
                    WurmDirection right0 = turn_right_dir(forward_dir);

                    WurmDirection step0;
                    bool have_step0 = false;

                    if (is_safe(g, left0)) {
                        step0 = left0;
                        have_step0 = true;
                    } else if (is_safe(g, right0)) {
                        step0 = right0;
                        have_step0 = true;
                    }

                    if (have_step0) {
                        g->detour_mode        = true;
                        g->detour_step        = 0;
                        g->detour_forward_dir = forward_dir;
                        g->detour_start_dir   = step0;
                        g->detour_length      = 4;

                        switch (step0) {
                            case WURM_DIR_UP:    wurm_game_turn_up(g);    break;
                            case WURM_DIR_DOWN:  wurm_game_turn_down(g);  break;
                            case WURM_DIR_LEFT:  wurm_game_turn_left(g);  break;
                            case WURM_DIR_RIGHT: wurm_game_turn_right(g); break;
                            case WURM_DIR_NONE:
                              break;
                            }
                        g->detour_step = 1;
                        return;
                    }
                }
        }

        // BODY detour
        else if (forward_body) {

            WurmDirection left0  = turn_left_dir(forward_dir);
            WurmDirection right0 = turn_right_dir(forward_dir);

            WurmDirection step0;
            bool have_step0 = false;

            if (is_safe(g, left0)) {
                step0 = left0;
                have_step0 = true;
            } else if (is_safe(g, right0)) {
                step0 = right0;
                have_step0 = true;
            }

            if (have_step0) {
                g->detour_mode        = true;
                g->detour_step        = 0;
                g->detour_forward_dir = forward_dir;
                g->detour_start_dir   = step0;
                g->detour_length      = 8;

                switch (step0) {
                    case WURM_DIR_UP:    wurm_game_turn_up(g);    break;
                    case WURM_DIR_DOWN:  wurm_game_turn_down(g);  break;
                    case WURM_DIR_LEFT:  wurm_game_turn_left(g);  break;
                    case WURM_DIR_RIGHT: wurm_game_turn_right(g); break;
                    case WURM_DIR_NONE:
                      break;
                    }
                g->detour_step = 1;
                return;
            }
        }
    }

    // Default: follow Hamilton path
    if (ny < hy)      wurm_game_turn_up(g);
    else if (ny > hy) wurm_game_turn_down(g);
    else if (nx < hx) wurm_game_turn_left(g);
    else if (nx > hx) wurm_game_turn_right(g);
}

// WURM_AI_RESTORATION
static void build_ai_grid_from_game(const WurmGame* g, AIGrid* grid) {

    grid->width  = g->grid_w;
    grid->height = g->grid_h;

    int N = grid->width * grid->height;
    for (int i = 0; i < N; ++i)
        grid->occupied[i] = 0;

    // 1) TERRAIN WALLS (all maze stages)
    bool is_maze_stage =
(g->stage == WURM_STAGE_01 ||
    g->stage == WURM_STAGE_03 ||
    g->stage == WURM_STAGE_05 ||
    g->stage == WURM_STAGE_07 ||
    g->stage == WURM_STAGE_09 ||
    g->stage == WURM_STAGE_11 ||
    g->stage == WURM_STAGE_13 ||
    g->stage == WURM_STAGE_15 ||
    g->stage == WURM_STAGE_17 ||
    g->stage == WURM_STAGE_19);

    if (is_maze_stage)
    {
        for (int y = 0; y < g->grid_h; ++y) {
            for (int x = 0; x < g->grid_w; ++x) {

                // Use the terrain array already copied in wurm_game_reset()
                if (g->terrain[y][x] == IMPASSABLE) {
                    grid->occupied[y * grid->width + x] = 1;
                }
            }
        }
    }

    // 2) WURM BODY AS OBSTACLES
    for (int i = 0; i < g->wurm_len; ++i) {
        int x = g->wurm[i].x;
        int y = g->wurm[i].y;

        if ((unsigned)x < (unsigned)grid->width &&
            (unsigned)y < (unsigned)grid->height)
        {
            grid->occupied[y * grid->width + x] = 1;
        }
    }

    // 3) FREE THE HEAD (A* start node must be walkable)
    int hx = g->wurm[0].x;
    int hy = g->wurm[0].y;

    if ((unsigned)hx < (unsigned)grid->width &&
        (unsigned)hy < (unsigned)grid->height)
    {
        grid->occupied[hy * grid->width + hx] = 0;
    }
}

static bool find_best_safe_food_stage00(const WurmGame* g,
                                        int* out_cell_index,
                                        int* out_food_slot) {

    int hx = g->wurm[0].x;
    int hy = g->wurm[0].y;

    int best_dist = 9999;
    int best_cell = -1;
    int best_slot = -1;

    for (int i = 0; i < g->stage00_food_count; ++i) {
        const Stage00Food* f = &g->stage00_food[i];
        if (!f->active) continue;
        if (f->poisoned) continue;  // 🔥 core tweak: avoid poisoned food

        int fx = f->cell.x;
        int fy = f->cell.y;

        int dx = hx - fx; if (dx < 0) dx = -dx;
        int dy = hy - fy; if (dy < 0) dy = -dy;
        int dist = dx + dy;

        if (dist < best_dist) {
            best_dist = dist;
            best_cell = fy * g->grid_w + fx;
            best_slot = i;
        }
    }

    if (best_cell < 0)
        return false;

    if (out_cell_index) *out_cell_index = best_cell;
    if (out_food_slot)  *out_food_slot  = best_slot;
    return true;
}

// CELL HELPERS
#define CELL_X(idx,width) ((idx) % (width))
#define CELL_Y(idx,width) ((idx) / (width))

// Check if tail remains reachable after making a move in 'dir'
// no move is accepted if the tail will become unreachable.
static bool is_tail_reachable_after_move(const WurmGame* g, WurmDirection dir) {

    AIGrid grid;
    grid.width  = g->grid_w;
    grid.height = g->grid_h;
    int w = grid.width;
    int h = grid.height;
    int N = w * h;

    // Initialize all free
    for (int i = 0; i < N; ++i)
        grid.occupied[i] = 0;

    // Block wurm body EXCEPT tail (tail will move away)
    for (int i = 0; i < g->wurm_len; ++i) {
        int x = g->wurm[i].x;
        int y = g->wurm[i].y;
        if ((unsigned)x < (unsigned)w && (unsigned)y < (unsigned)h) {
            grid.occupied[y * w + x] = 1;
        }
    }

    // Free the tail
    if (g->wurm_len > 0) {
        int tx = g->wurm[g->wurm_len - 1].x;
        int ty = g->wurm[g->wurm_len - 1].y;
        if ((unsigned)tx < (unsigned)w && (unsigned)ty < (unsigned)h) {
            grid.occupied[ty * w + tx] = 0;
        }
    }

    // Compute new head position after move
    int hx = g->wurm[0].x;
    int hy = g->wurm[0].y;

    switch (dir) {
        case WURM_DIR_UP:    hy -= 1; break;
        case WURM_DIR_DOWN:  hy += 1; break;
        case WURM_DIR_LEFT:  hx -= 1; break;
        case WURM_DIR_RIGHT: hx += 1; break;
        case WURM_DIR_NONE:
          break;
        }

    if ((unsigned)hx >= (unsigned)w || (unsigned)hy >= (unsigned)h)
        return false; // would hit wall

    int start = hy * w + hx;

    if (grid.occupied[start])
        return false; // would hit body

        // Tail cell
    int tx = g->wurm[g->wurm_len - 1].x;
    int ty = g->wurm[g->wurm_len - 1].y;
    if ((unsigned)tx >= (unsigned)w || (unsigned)ty >= (unsigned)h)
        return false;

    int goal = ty * w + tx;

    // Simple BFS flood fill from new head to tail
    uint8_t visited[AI_MAX_N] = {0};
    int queue[AI_MAX_N];
    int qh = 0, qt = 0;

    visited[start] = 1;
    queue[qt++] = start;

    static const int dx[4] = {1,-1,0,0};
    static const int dy[4] = {0,0,1,-1};

    while (qh < qt) {
        int cur = queue[qh++];
        if (cur == goal)
            return true;

        int cx = CELL_X(cur, w);
        int cy = CELL_Y(cur, w);

        for (int d = 0; d < 4; ++d) {
            int nx = cx + dx[d];
            int ny = cy + dy[d];
            if ((unsigned)nx >= (unsigned)w || (unsigned)ny >= (unsigned)h)
                continue;
            int ni = ny * w + nx;
            if (visited[ni]) continue;
            if (grid.occupied[ni]) continue;
            visited[ni] = 1;
            queue[qt++] = ni;
        }
    }

    return false; // tail not reachable
}

static void ai_follow_cycle_step(WurmGame* g) {
    int w = g->grid_w;

    int hx = g->wurm[0].x;
    int hy = g->wurm[0].y;
    int head_idx = hy * w + hx;

    WurmDirection chosen = g->dir;
    bool have_cycle_dir = false;

    if (g->ham_cycle_len > 0) {
        int cycle_pos = g->ham_index[head_idx];
        if (cycle_pos >= 0 && cycle_pos < g->ham_cycle_len) {
            int next_idx = g->ham_cycle[(cycle_pos + 1) % g->ham_cycle_len];
            int nx = CELL_X(next_idx, w);
            int ny = CELL_Y(next_idx, w);

            if (nx > hx)      chosen = WURM_DIR_RIGHT;
            else if (nx < hx) chosen = WURM_DIR_LEFT;
            else if (ny > hy) chosen = WURM_DIR_DOWN;
            else if (ny < hy) chosen = WURM_DIR_UP;

            have_cycle_dir = true;
        }
    }

    // If cycle direction missing or unsafe, fall back to any safe dir
    if (!have_cycle_dir || !direction_is_safe(g, chosen)) {
        WurmDirection dirs[4] = {
            WURM_DIR_UP, WURM_DIR_RIGHT, WURM_DIR_DOWN, WURM_DIR_LEFT
        };

        bool found = false;
        for (int i = 0; i < 4; ++i) {
            if (direction_is_safe(g, dirs[i]) &&
                is_tail_reachable_after_move(g, dirs[i])) {
                chosen = dirs[i];
            found = true;
            break;
                }
        }

        if (!found) {
            // Last resort: if nothing keeps tail reachable, at least don't crash immediately
            for (int i = 0; i < 4; ++i) {
                if (direction_is_safe(g, dirs[i])) {
                    chosen = dirs[i];
                    break;
                }
            }
        }
    }

    queue_direction(g, chosen);
}

static inline bool cells_adjacent(int a, int b, int width) {
    int dx = CELL_X(a,width) - CELL_X(b,width);
    int dy = CELL_Y(a,width) - CELL_Y(b,width);
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    return (dx + dy) == 1;
}

static bool cycle_is_valid_path(const int* cycle, int len, int w) {
    if (len < 2) return false;
    for (int i = 0; i < len - 1; ++i) {
        if (!cells_adjacent(cycle[i], cycle[i+1], w))
            return false;
    }
    return true;
}

// HAMILTONIAN CYCLE
void build_cycle(int w, int h, int out[AI_MAX_N]) {
    int idx = 0;

    // top row
    for (int x = w - 1; x >= 0; --x)
        out[idx++] = x;

    for (int x = 0; x < w; ++x) {
        if ((x & 1) == 0) {
            for (int y = 1; y < h; ++y)
                out[idx++] = y * w + x;
        } else {
            for (int y = h - 1; y >= 1; --y)
                out[idx++] = y * w + x;
        }
    }
}

void build_index(int cell_count, const int cycle[AI_MAX_N], int out_index[AI_MAX_N]) {
    for (int i = 0; i < cell_count; ++i)
        out_index[cycle[i]] = i;
}

// A* PATHFINDING WITH HEAP AND PRECOMPUTED NEIGHBORS
typedef struct { int node; uint16_t f; } HeapItem;

typedef struct {
    HeapItem data[AI_MAX_N];
    int size;
} Heap;

static void heap_push(Heap *h, int node, uint16_t f) {
    int i = h->size++;
    while (i > 0) {
        int p = (i - 1) >> 1;
        if (h->data[p].f <= f) break;
        h->data[i] = h->data[p];
        i = p;
    }
    h->data[i].node = node;
    h->data[i].f = f;
}

static int heap_pop(Heap *h) {
    int result = h->data[0].node;
    HeapItem last = h->data[--h->size];

    int i = 0;
    while (1) {
        int l = (i << 1) + 1;
        int r = l + 1;
        if (l >= h->size) break;

        int c = (r < h->size && h->data[r].f < h->data[l].f) ? r : l;
        if (h->data[c].f >= last.f) break;

        h->data[i] = h->data[c];
        i = c;
    }
    h->data[i] = last;
    return result;
}

// Precompute neighbors for tiny grid
typedef struct { int n[4]; int count; } CellNeighbors;

static void compute_neighbors(const AIGrid *grid, CellNeighbors neighbors[AI_MAX_N]) {
    static const int dx[4] = {1,-1,0,0};
    static const int dy[4] = {0,0,1,-1};
    for (int i = 0; i < grid->width * grid->height; ++i) {
        int x = CELL_X(i, grid->width);
        int y = CELL_Y(i, grid->width);
        int cnt = 0;
        for (int d = 0; d < 4; ++d) {
            int nx = x + dx[d];
            int ny = y + dy[d];
            if ((unsigned)nx < (unsigned)grid->width && (unsigned)ny < (unsigned)grid->height)
                neighbors[i].n[cnt++] = ny * grid->width + nx;
        }
        neighbors[i].count = cnt;
    }
}

static int astar_find_path(const AIGrid *grid,
                        int start,
                        int goal,
                        const int *ham_index,
                        int out_path[AI_MAX_N]) {

    const int N = grid->width * grid->height;
    uint16_t g_cost[AI_MAX_N];
    uint16_t f_cost[AI_MAX_N];
    int16_t parent[AI_MAX_N];
    uint8_t closed[AI_MAX_N];

    for (int i = 0; i < N; ++i) {
        g_cost[i] = UINT16_MAX;
        f_cost[i] = UINT16_MAX;
        parent[i] = -1;
        closed[i] = 0;
    }

    Heap open = {0};
    g_cost[start] = 0;
    f_cost[start] = 0;
    heap_push(&open, start, 0);

    CellNeighbors neighbors[AI_MAX_N];
    compute_neighbors(grid, neighbors);

    while (open.size > 0) {
        int current = heap_pop(&open);
        if (closed[current]) continue;
        if (current == goal) break;
        closed[current] = 1;

        uint16_t g_cur = g_cost[current];

        for (int ni_idx = 0; ni_idx < neighbors[current].count; ++ni_idx) {
            int ni = neighbors[current].n[ni_idx];
            if (grid->occupied[ni] || closed[ni]) continue;

            uint16_t tentative = g_cur + 1;
            if (tentative < g_cost[ni]) {
                parent[ni] = current;
                g_cost[ni] = tentative;

                uint16_t h_cost = 0;
                if (ham_index) {
                    int d = ham_index[goal] - ham_index[ni];
                    d += (d < 0) * N;
                    h_cost = (uint16_t)d;
                }

                f_cost[ni] = tentative + h_cost;
                heap_push(&open, ni, f_cost[ni]);
            }
        }
    }

    if (parent[goal] == -1) return 0;

    int len = 0;
    for (int v = goal; v != -1; v = parent[v])
        out_path[len++] = v;

    return len;
}

// HAMILTONIAN CYCLE RESTORATION
typedef struct { int *data; int length; } CycleSegment;

static void cycle_split(int *cycle, int n, int head, CycleSegment *main, CycleSegment *rest) {
    int cut = 0;
    while (cycle[cut] != head) ++cut;
    main->data = &cycle[cut];
    main->length = n - cut;
    rest->data = cycle;
    rest->length = cut;
}

static bool cycle_is_closed(const CycleSegment *seg, int w) {
    return seg->length >= 3 && cells_adjacent(seg->data[0], seg->data[seg->length-1], w);
}

static int cycle_direct_splice(const CycleSegment *a,
                            const CycleSegment *b,
                            int *out,
                            int w) {

    for (int i = 0; i < a->length - 1; ++i) {
        for (int j = 0; j < b->length - 1; ++j) {
            if (cells_adjacent(a->data[i], b->data[j], w) &&
                cells_adjacent(a->data[i+1], b->data[j+1], w)) {

                int k = 0;
            for (int x = 0; x <= i; ++x) out[k++] = a->data[x];
            for (int x = j; x < b->length; ++x) out[k++] = b->data[x];
            for (int x = 0; x < j; ++x) out[k++] = b->data[x];
            for (int x = i + 1; x < a->length; ++x) out[k++] = a->data[x];
            return k;
                }
        }
    }
    return 0;
}

static int cycle_pair_splice(const CycleSegment *a,
                            const CycleSegment *b,
                            int *out,
                            int w) {

    for (int i = 0; i < b->length - 1; i += 2) {
        for (int j = 0; j < a->length - 1; ++j) {
            if (cells_adjacent(a->data[j], b->data[i], w) &&
                cells_adjacent(a->data[j+1], b->data[i+1], w)) {

                int k = 0;
            for (int x = 0; x <= j; ++x) out[k++] = a->data[x];
            out[k++] = b->data[i];
                out[k++] = b->data[i+1];
                for (int x = j + 1; x < a->length; ++x) out[k++] = a->data[x];
                return k;
                }
        }
    }
    return 0;
}

int restore_cycle(int *cycle,
                int n,
                int head,
                int out[AI_MAX_N],
                int w) {

    CycleSegment main, rest;
    cycle_split(cycle, n, head, &main, &rest);

    if (rest.length == 0) {
        memcpy(out, cycle, n * sizeof(int));
        return n;
    }

    if (cycle_is_closed(&rest, w)) {
        int len = cycle_direct_splice(&main, &rest, out, w);
        if (len == n) return n;
    }

    int temp[AI_MAX_N];
    int rest_idx = 0;

    while (rest_idx < rest.length) {
        CycleSegment rest_seg = {
            rest.data + rest_idx,
            rest.length - rest_idx
        };

        int len = cycle_pair_splice(&main, &rest_seg, temp, w);
        if (!len) return 0;

        memcpy(main.data, temp, len * sizeof(int));
        main.length = len;
        rest_idx += 2;
    }

    memcpy(out, main.data, n * sizeof(int));
    return n;
}

// RESTORATION AI; Boss wrapper (multi‑boss)
void wurm_boss_ai_update_restoration(WurmGame* g, int b_index) {
    // Only meaningful in boss stages
    if (!g ||
        (g->stage != WURM_STAGE_02 &&
        g->stage != WURM_STAGE_06 &&
        g->stage != WURM_STAGE_20))
        return;

    if (b_index < 0 || b_index >= g->boss_count)
        return;

    BossWurm* b = &g->bosses[b_index];
    if (!b->alive || b->len <= 0)
        return;

    // Save PLAYER state
    WurmCell*      saved_wurm      = g->wurm;
    int             saved_len        = g->wurm_len;
    WurmDirection  saved_dir        = g->dir;
    WurmDirection  saved_qdir       = g->queued_dir;
    bool            saved_panic      = g->panic_mode;
    bool            saved_turn_used  = g->turn_consumed;
    WurmStage      saved_stage      = g->stage;

    // Temporarily treat THIS boss as "the wurm"
    g->wurm        = b->body;
    g->wurm_len    = b->len;
    g->dir          = b->dir;
    g->queued_dir   = b->queued_dir;

    g->panic_mode    = false;   // boss AI must always be allowed to turn
    g->turn_consumed = false;

    // Force AI to think in a restoration-capable stage
    g->stage = WURM_STAGE_02;

    // Run the existing restoration AI
    wurm_game_ai_update_restoration(g);

    // Copy result back to THIS boss
    b->queued_dir = g->queued_dir;

    // Restore PLAYER state
    g->wurm         = saved_wurm;
    g->wurm_len     = saved_len;
    g->dir           = saved_dir;
    g->queued_dir    = saved_qdir;
    g->panic_mode    = saved_panic;
    g->turn_consumed = saved_turn_used;
    g->stage         = saved_stage;
}

void wurm_game_ai_update_restoration(WurmGame* g) {

    // Use full restoration logic on all non-maze stages (field + boss).
    // Maze stages fall back to path-based AI.
    if (g->stage == WURM_STAGE_01 ||
        g->stage == WURM_STAGE_03 ||
        g->stage == WURM_STAGE_05 ||
        g->stage == WURM_STAGE_07 ||
        g->stage == WURM_STAGE_09 ||
        g->stage == WURM_STAGE_11 ||
        g->stage == WURM_STAGE_13 ||
        g->stage == WURM_STAGE_15 ||
        g->stage == WURM_STAGE_17 ||
        g->stage == WURM_STAGE_19)
    {
        wurm_game_ai_update_path(g);
        return;
    }

    int w = g->grid_w;
    int h = g->grid_h;
    int N = w * h;

    AIGrid grid;
    build_ai_grid_from_game(g, &grid);

    int hx = g->wurm[0].x;
    int hy = g->wurm[0].y;
    int head_idx = hy * w + hx;

    // 1) Try to chase SAFE food via Hamiltonian-biased A*, but only if safe
    int goal_cell = -1;
    int food_slot = -1;
    bool have_target = find_best_safe_food_stage00(g, &goal_cell, &food_slot);

    if (have_target) {
        int path[AI_MAX_N];
        int path_len = astar_find_path(&grid, head_idx, goal_cell, g->ham_index, path);

        if (path_len > 1) {
            int next_node = path[path_len - 2];
            int nx = CELL_X(next_node, w);
            int ny = CELL_Y(next_node, w);

            WurmDirection dir = g->dir;
            if (nx > hx)      dir = WURM_DIR_RIGHT;
            else if (nx < hx) dir = WURM_DIR_LEFT;
            else if (ny > hy) dir = WURM_DIR_DOWN;
            else if (ny < hy) dir = WURM_DIR_UP;

            // Tail safety check
            if (is_tail_reachable_after_move(g, dir)) {
                queue_direction(g, dir);
                return;
            }
        }
    }

    // 2) No safe A* target → attempt cycle restoration around current body
    int temp_cycle[AI_MAX_N];
    int temp_len = 0;

    int base_len = g->ham_cycle_len > 0 ? g->ham_cycle_len : N;

    for (int i = 0; i < base_len; ++i) {
        int cell = g->ham_cycle[i];
        if (cell < 0 || cell >= N) continue;

        // Skip wurm body
        if (grid.occupied[cell])
            continue;

        temp_cycle[temp_len++] = cell;
    }

    if (temp_len < 4) {
        ai_follow_cycle_step(g);
        return;
    }

    // 3) Try to restore a valid cycle/path with head as pivot
    int restored[AI_MAX_N];
    int restored_len = restore_cycle(temp_cycle, temp_len, head_idx, restored, w);

    if (restored_len <= 0 || !cycle_is_valid_path(restored, restored_len, w)) {
        ai_follow_cycle_step(g);
        return;
    }

    // 4) Install restored cycle into game state
    g->ham_cycle_len = restored_len;
    for (int i = 0; i < restored_len; ++i) {
        g->ham_cycle[i] = restored[i];
    }
    build_index(g->ham_cycle_len, g->ham_cycle, g->ham_index);

    // 5) Follow the restored cycle safely
    int pos = -1;
    for (int i = 0; i < g->ham_cycle_len; ++i) {
        if (g->ham_cycle[i] == head_idx) {
            pos = i;
            break;
        }
    }

    if (pos < 0) {
        ai_follow_cycle_step(g);
        return;
    }

    int next_idx = g->ham_cycle[(pos + 1) % g->ham_cycle_len];
    int nx = CELL_X(next_idx, w);
    int ny = CELL_Y(next_idx, w);

    WurmDirection dir = g->dir;
    if (nx > hx)      dir = WURM_DIR_RIGHT;
    else if (nx < hx) dir = WURM_DIR_LEFT;
    else if (ny > hy) dir = WURM_DIR_DOWN;
    else if (ny < hy) dir = WURM_DIR_UP;

    if (is_tail_reachable_after_move(g, dir)) {
        queue_direction(g, dir);
    } else {
        ai_follow_cycle_step(g);
    }
}

//BEGIN Neuroevolution of augmenting topologies
static int nearest_food_distance(const WurmGame* g) {
    int best = 9999;

    for (int i = 0; i < g->stage00_food_count; ++i) {
        const Stage00Food* f = &g->stage00_food[i];
        if (!f->active || f->poisoned) continue;

        int dx = abs(f->cell.x - g->wurm[0].x);
        int dy = abs(f->cell.y - g->wurm[0].y);
        int dist = dx + dy;

        if (dist < best)
            best = dist;
    }

    return best;
}

static float neat_compute_fitness(WurmGame* g, int steps) {

    float fitness = 0.0f;

    // 0. Small food / crumbs
    fitness += g->crumbs_eaten * 10.0f;   // small but meaningful

    // 1a. Survival
    fitness += steps * 0.2f;              // survival matters again

    // 1b. Dead-end penalty
    if (g->neat_dist_ahead < 0.1f &&
        g->neat_dist_left  < 0.1f &&
        g->neat_dist_right < 0.1f)
    {
        fitness -= 100.0f;                // strong anti-loop signal
    }

    // 2. Main food reward
    fitness += g->score * 800.0f;         // food is the #1 priority

    // 3. Exploration (very weak)
    int explored = 0;
    for (int y = 0; y < g->grid_h; ++y)
        for (int x = 0; x < g->grid_w; ++x)
            explored += g->visited_cells[y][x];

    fitness += explored * 0.01f;          // tiny bonus only

    // 4. Progress toward food
    int dist = nearest_food_distance(g);
    float max_dist = g->grid_w + g->grid_h;
    float dist_norm = 1.0f - ((float)dist / max_dist);

    fitness += dist_norm * 20.0f;         // smooth gradient toward food

    // 5. Wall proximity penalty
    float wall_penalty =
        (1.0f - g->neat_dist_ahead) +
        (1.0f - g->neat_dist_left) +
        (1.0f - g->neat_dist_right);

    fitness -= wall_penalty * 5.0f;       // important but not overwhelming

    // 6. Panic penalty
    if (g->panic_mode)
        fitness -= 300.0f;                // strong but not fatal

    // 7. Death penalty
    if (wurm_game_is_game_over(g))
        fitness -= 2000.0f;               // dying is very bad

    if (fitness < 0.0f)
        fitness = 0.0f;

    // 8. Food visible reward
    if (g->food_visible)
        fitness += 1.0f;                  // tiny hint

    return fitness;
}

// 🎯 Pick a random NON-FRESSA, NON-KRIEG stage
static const WurmStage neat_allowed_stages[] = {
    WURM_STAGE_00,
    WURM_STAGE_01,
    WURM_STAGE_02,
    WURM_STAGE_03,
    WURM_STAGE_05,
    WURM_STAGE_06,
    WURM_STAGE_07,
    WURM_STAGE_09,
    WURM_STAGE_11,
    WURM_STAGE_13,
    WURM_STAGE_15,
    WURM_STAGE_17,
    WURM_STAGE_19,
    WURM_STAGE_20
};

static const int neat_allowed_stage_count =
sizeof(neat_allowed_stages) / sizeof(neat_allowed_stages[0]);

float neat_evaluate_genome(NEATGenome* genome) {

    static NEATNetwork net;
    neat_build_network(&net, genome);

    NEATNetwork* prev_best = neat_best_network;
    neat_best_network = &net;

    int pick = rng_range(&world_rng, neat_allowed_stage_count);
    WurmStage stage = neat_allowed_stages[pick];

    // 🎯 Get correct grid size for this stage
    int gw, gh;
    wurm_stage_get_field_size(stage, &gw, &gh);

    // 🎯 Create game with correct dimensions
    WurmGameConfig cfg = {
        .grid_width     = gw,
        .grid_height    = gh,
        .step_time      = 0.01f,
        .initial_length = 4,
        .rng_seed       = rng_next(&world_rng)
    };

    WurmGame* g = wurm_game_create(&cfg);
    g->training_mode = true;
    wurm_game_set_ai_mode(g, WURM_AI_NEAT);

    // 🎯 Load the stage AFTER creation
    wurm_game_set_stage(g, stage);

    int steps = 0;
    int max_steps = GENOME_EVALUATION_STEPS;

    while (!wurm_game_is_game_over(g) && steps < max_steps) {
        if (neat_cancel_requested)
            break;

        wurm_game_update(g, cfg.step_time);
        steps++;

        int hunger_limit = (g->grid_w + g->grid_h) * 20;  // dynamic
        if (g->hunger > hunger_limit) {
            g->game_over = true;
            break;
        }
    }

    float fitness = neat_compute_fitness(g, steps);

    wurm_game_destroy(g);
    neat_best_network = prev_best;

    return fitness;
}

// NOTE: Helper: encode local cell around the head into a single float
// 0.0 = empty / walkable
// 0.5 = food / pellet / powerup
// 1.0 = wall / body / enemy / gate / anything dangerous
// You should implement wurm_game_get_terrain(...) to return a WurmTerrain.
static float wurm_encode_cell(const WurmGame* g, int x, int y) {
    // Out of bounds = hard wall
    if (x < 0 || x >= g->grid_w || y < 0 || y >= g->grid_h)
        return 1.0f;

    // Worm body = obstacle
    for (int i = 0; i < g->wurm_len; ++i) {
        if (g->wurm[i].x == x && g->wurm[i].y == y)
            return 1.0f;
    }

    WurmTerrain t = wurm_game_get_terrain(g, x, y);

    switch (t) {
        case OPEN_SPACE:
        case KRIEG_OPEN_SPACE:
            return 0.0f;

        case FRESS_SPRIT:
        case FRESS_AKKUMULATOR:
            return 0.5f;

        case IMPASSABLE:
        case KRIEG_WALL:
        case KRIEG_TRAIL_PLAYER:
        case KRIEG_TRAIL_ENEMY:
        case KRIEG_CORNER_PLAYER:
        case KRIEG_CORNER_ENEMY:
        case KRIEG_CORNER_WALL:
        case FRESS_WALL:
        case FRESS_TUNNEL:
        case FRESS_FEIND_GATE:
            return 1.0f;

        case KRIEG_POWERUP_LIGHTNING:
        case KRIEG_POWERUP_SUNORB:
            return 0.5f;

        default:
            return 0.0f;
    }
}

void wurm_game_ai_update_neat(WurmGame* g) {
    int hx = g->wurm[0].x;
    int hy = g->wurm[0].y;

    WurmDirection d = g->dir;
    WurmDirection left  = turn_left_dir(d);
    WurmDirection right = turn_right_dir(d);

    float danger_straight = direction_is_safe(g, d)     ? 0.0f : 1.0f;
    float danger_left     = direction_is_safe(g, left)  ? 0.0f : 1.0f;
    float danger_right    = direction_is_safe(g, right) ? 0.0f : 1.0f;

    WurmCell food = wurm_game_get_food_cell(g);
    float fx = (float)(food.x - hx) / (float)g->grid_w;
    float fy = (float)(food.y - hy) / (float)g->grid_h;

    float dir_up    = (g->dir == WURM_DIR_UP);
    float dir_right = (g->dir == WURM_DIR_RIGHT);
    float dir_down  = (g->dir == WURM_DIR_DOWN);
    float dir_left  = (g->dir == WURM_DIR_LEFT);

    float dist_ahead = 0.0f;
    float dist_left  = 0.0f;
    float dist_right = 0.0f;

    // ahead
    {
        int x = hx, y = hy, steps = 0;
        while (direction_is_safe(g, d)) {
            if (d == WURM_DIR_UP) y--;
            else if (d == WURM_DIR_DOWN) y++;
            else if (d == WURM_DIR_LEFT) x--;
            else if (d == WURM_DIR_RIGHT) x++;

            steps++;
            if (x < 0 || x >= g->grid_w || y < 0 || y >= g->grid_h) break;
        }
        dist_ahead = (float)steps / (float)g->grid_w;
        g->neat_dist_ahead = dist_ahead;
    }

    // left
    {
        int x = hx, y = hy, steps = 0;
        while (direction_is_safe(g, left)) {
            if (left == WURM_DIR_UP) y--;
            else if (left == WURM_DIR_DOWN) y++;
            else if (left == WURM_DIR_LEFT) x--;
            else if (left == WURM_DIR_RIGHT) x++;

            steps++;
            if (x < 0 || x >= g->grid_w || y < 0 || y >= g->grid_h) break;
        }
        dist_left = (float)steps / (float)g->grid_w;
        g->neat_dist_left  = dist_left;
    }

    // right
    {
        int x = hx, y = hy, steps = 0;
        while (direction_is_safe(g, right)) {
            if (right == WURM_DIR_UP) y--;
            else if (right == WURM_DIR_DOWN) y++;
            else if (right == WURM_DIR_LEFT) x--;
            else if (right == WURM_DIR_RIGHT) x++;

            steps++;
            if (x < 0 || x >= g->grid_w || y < 0 || y >= g->grid_h) break;
        }
        dist_right = (float)steps / (float)g->grid_w;
        g->neat_dist_right = dist_right;
    }

    float inputs[WURM_NEAT_INPUTS];
    int idx = 0;

    inputs[idx++] = danger_straight;
    inputs[idx++] = danger_left;
    inputs[idx++] = danger_right;
    inputs[idx++] = fx;
    inputs[idx++] = fy;
    inputs[idx++] = dir_up;
    inputs[idx++] = dir_right;
    inputs[idx++] = dir_down;
    inputs[idx++] = dir_left;
    inputs[idx++] = dist_ahead;
    inputs[idx++] = dist_left;
    inputs[idx++] = dist_right;

    // Food in sight?
    bool food_visible = false;

    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            if (float_equal(wurm_encode_cell(g, hx + dx, hy + dy), 0.5f))
                food_visible = true;

    g->food_visible = food_visible;
    // 3×3 vision grid
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            inputs[idx++] = wurm_encode_cell(g, hx + dx, hy + dy);

    float outputs[3];
    neat_evaluate(neat_best_network, inputs, outputs);

    int best = 0;
    if (outputs[1] > outputs[best]) best = 1;
    if (outputs[2] > outputs[best]) best = 2;

    WurmDirection new_dir = g->dir;
    if (best == 0) new_dir = left;
    else if (best == 2) new_dir = right;

    queue_direction(g, new_dir);
}
//END NEAT

// NOTE: CHEAT: Skip current level and advance to the next one
void wurm_game_force_stage02(WurmGame* g) {

    if (!g) return;

    // Advance to next stage // no victory freeze!
    wurm_advance_stage(g);

    // Optional: skip READY screen
    g->step_accum = 0.0f;
}

// TODO add: Walls explode (particle effect);

//  KRIEG MODE 🏍️
//  Player = g->wurm[]
//  Enemy  = g->boss
//  Trails = g->terrain[y][x]

// Compute KRIEG spawn positions dynamically
static inline int krieg_spawn_x(int grid_w, int index) {

    int center = grid_w / 2;

    switch (index) {
        case 0: return center;
        case 1: return center - 3;
        case 2: return center + 3;
        case 3: return center;
        default: return center;
    }
}

static inline int krieg_spawn_y(int index) {

    switch (index) {
        case 0: return 2;
        case 1: return 2;
        case 2: return 2;
        case 3: return 5;
        default: return 2;
    }
}

static inline WurmDirection krieg_spawn_dir(int index) {

    (void)index; // silence unused parameter warning
    return WURM_DIR_DOWN; // all bosses face down initially
}

// Helper: convert WurmDirection → dx,dy
static inline void krieg_dir_to_vec(WurmDirection d, int* dx, int* dy) {

    switch (d) {
        case WURM_DIR_UP:    *dx = 0;  *dy = -1; break;
        case WURM_DIR_DOWN:  *dx = 0;  *dy = 1;  break;
        case WURM_DIR_LEFT:  *dx = -1; *dy = 0;  break;
        case WURM_DIR_RIGHT: *dx = 1;  *dy = 0;  break;
        case WURM_DIR_NONE:
          break;
        }
}

static void krieg_init_grid(WurmGame* g) {
    for (int y = 0; y < g->grid_h; ++y) {
        for (int x = 0; x < g->grid_w; ++x) {

            if (x == 0 || x == g->grid_w - 1 ||
                y == 0 || y == g->grid_h - 1)
                g->terrain[y][x] = KRIEG_WALL;
            else
                g->terrain[y][x] = KRIEG_OPEN_SPACE;

            g->krieg_trail_owner[y][x] = -1; // no owner by default
        }
    }

    // corners
    g->terrain[0][0]                         = KRIEG_CORNER_WALL;
    g->terrain[0][g->grid_w - 1]             = KRIEG_CORNER_WALL;
    g->terrain[g->grid_h - 1][0]             = KRIEG_CORNER_WALL;
    g->terrain[g->grid_h - 1][g->grid_w - 1] = KRIEG_CORNER_WALL;
}

/*
static void krieg_init_grid(WurmGame* g) {

    for (int y = 0; y < g->grid_h; ++y)
    for (int x = 0; x < g->grid_w; ++x) {

            if (x == 0 || x == g->grid_w - 1 ||
                y == 0 || y == g->grid_h - 1)
                g->terrain[y][x] = KRIEG_WALL;
            else
                g->terrain[y][x] = KRIEG_OPEN_SPACE;
        }

        // Mark the 4 deadly wall corners
        g->terrain[0][0]                     = KRIEG_CORNER_WALL;
        g->terrain[0][g->grid_w - 1]         = KRIEG_CORNER_WALL;
        g->terrain[g->grid_h - 1][0]         = KRIEG_CORNER_WALL;
        g->terrain[g->grid_h - 1][g->grid_w - 1] = KRIEG_CORNER_WALL;
}
*/

static bool krieg_is_corner(const WurmGame* g, int x, int y) {

    if (!g) return false;

    if (x < 0 || x >= g->grid_w || y < 0 || y >= g->grid_h)
        return false;

    WurmTerrain c = g->terrain[y][x];

    return (c == KRIEG_CORNER_PLAYER ||
    c == KRIEG_CORNER_ENEMY ||
    c == KRIEG_CORNER_WALL);
}

static inline void krieg_boss_dir_to_vec(WurmDirection d, int* dx, int* dy) {

    switch (d) {
        case WURM_DIR_UP:    *dx = 0;  *dy = -1; break;
        case WURM_DIR_DOWN:  *dx = 0;  *dy = 1;  break;
        case WURM_DIR_LEFT:  *dx = -1; *dy = 0;  break;
        case WURM_DIR_RIGHT: *dx = 1;  *dy = 0;  break;
        case WURM_DIR_NONE:
          break;
        }
}

static bool krieg_boss_direction_is_safe(const WurmGame* g, int b_index, WurmDirection dir) {

    if (!g || b_index < 0 || b_index >= g->boss_count)
        return false;

    const BossWurm* b = &g->bosses[b_index];
    if (!b->alive || b->len <= 0)
        return false;

    int dx = 0, dy = 0;
    krieg_boss_dir_to_vec(dir, &dx, &dy);

    int nx = b->body[0].x + dx;
    int ny = b->body[0].y + dy;

    // Out of bounds → lethal
    if (nx < 0 || nx >= g->grid_w || ny < 0 || ny >= g->grid_h)
        return false;

    WurmTerrain cell = g->terrain[ny][nx];

    // SAFE CELLS for bosses
    bool is_open =
    (cell == KRIEG_OPEN_SPACE) ||
    (cell == KRIEG_POWERUP_LIGHTNING) ||
    (cell == KRIEG_POWERUP_SUNORB);

    if (!is_open)
        return false;

    // Avoid stepping onto player head
    if (g->wurm_len > 0 &&
        g->wurm[0].x == nx &&
        g->wurm[0].y == ny)
        return false;

    // Avoid stepping onto own head (paranoia)
    if (b->body[0].x == nx && b->body[0].y == ny)
        return false;

    // Avoid stepping onto OTHER bosses
    for (int ob = 0; ob < g->boss_count; ++ob)
    {
        if (ob == b_index) continue;

        const BossWurm* other = &g->bosses[ob];
        if (!other->alive) continue;

        if (other->body[0].x == nx && other->body[0].y == ny)
            return false;
    }

    return true;
}

static void krieg_boss_ai_update(WurmGame* g, int b_index) {

    if (!g || b_index < 0 || b_index >= g->boss_count)
        return;

    BossWurm* b = &g->bosses[b_index];
    if (!b->alive || b->len <= 0)
        return;

    WurmDirection cur = b->dir;

    WurmDirection dirs[3] = {
        cur,
        turn_left_dir(cur),
        turn_right_dir(cur)
    };

    bool any_safe = false;

    // First pass: check if ANY move is safe
    for (int i = 0; i < 3; ++i)
    {
        WurmDirection d = dirs[i];
        if (d == opposite(cur))
            continue;

        if (krieg_boss_direction_is_safe(g, b_index, d))
        {
            any_safe = true;
            break;
        }
    }

    // 🔥 If no safe moves → boss dies immediately
    if (!any_safe)
    {
        b->alive = false;
        g->boss_death_anim[b_index] = true;
        g->boss_death_timer[b_index] = 1.0f;
        g->boss_death_segment_index[b_index] = 0;
        return;
    }

    // Otherwise: pick best safe move (chase player)
    int px = g->wurm[0].x;
    int py = g->wurm[0].y;

    float best_score = 1e9f;
    WurmDirection best_dir = cur;

    for (int i = 0; i < 3; ++i)
    {
        WurmDirection d = dirs[i];

        if (d == opposite(cur))
            continue;

        if (!krieg_boss_direction_is_safe(g, b_index, d))
            continue;

        int dx = 0, dy = 0;
        krieg_boss_dir_to_vec(d, &dx, &dy);

        int nx = b->body[0].x + dx;
        int ny = b->body[0].y + dy;

        float d2 = dist2(nx, ny, px, py);

        if (d2 < best_score)
        {
            best_score = d2;
            best_dir = d;
        }
    }

    b->queued_dir = best_dir;
}

static void krieg_spawn_powerup(WurmGame* g) {
    KriegPowerup* p = &g->krieg_powerup;

    p->active = false;

    int tries = 0;
    while (tries++ < 200) {
        int x = rng_range(&g->rng, g->grid_w);
        int y = rng_range(&g->rng, g->grid_h);

        if (g->terrain[y][x] != KRIEG_OPEN_SPACE)
            continue;

        // Avoid spawning on player or boss heads
        if (g->wurm[0].x == x && g->wurm[0].y == y)
            continue;

        bool bad = false;
        for (int b = 0; b < g->boss_count; ++b) {
            if (g->bosses[b].alive &&
                g->bosses[b].body[0].x == x &&
                g->bosses[b].body[0].y == y) {
                bad = true;
            break;
                }
        }
        if (bad) continue;

        p->x = x;
        p->y = y;
        p->type = rng_range(&g->rng, 2); // 0=lightning, 1=sun orb
        p->active = true;

        g->terrain[y][x] = (p->type == 0)
        ? KRIEG_POWERUP_LIGHTNING
        : KRIEG_POWERUP_SUNORB;

        return;
    }
}

void krieg_apply_speed_modifier(WurmGame* g, WurmCell target, float mult, float duration) {

    // Player?
    if (target.x == g->wurm[0].x && target.y == g->wurm[0].y) {
        g->player_speed_mult = mult;
        g->player_speed_timer = duration;
        return;
    }

    // Boss?
    for (int b = 0; b < g->boss_count; ++b) {
        BossWurm* bs = &g->bosses[b];
        if (!bs->alive) continue;

        if (bs->body[0].x == target.x && bs->body[0].y == target.y) {
            g->boss_speed_mult[b] = mult;
            g->boss_speed_timer[b] = duration;
            return;
        }
    }
}

static void krieg_reset_event(KriegEvent* ev) {
    ev->active = false;
    ev->timer = 0.0f;
    ev->eater_boss_index = -1;
    ev->type = 0;
    ev->eater = (WurmCell){0,0};
    ev->target = (WurmCell){0,0};
}

static void krieg_clear_cell(WurmGame* g, int x, int y) {
    if (x < 0 || x >= g->grid_w || y < 0 || y >= g->grid_h)
        return;

    WurmTerrain t = g->terrain[y][x];

    if (t == KRIEG_TRAIL_PLAYER || t == KRIEG_CORNER_PLAYER) {
        g->terrain[y][x] = KRIEG_OPEN_SPACE;
    }
}

static void krieg_clear_cell_boss(WurmGame* g, int x, int y, int boss_index) {
    if (x < 0 || x >= g->grid_w || y < 0 || y >= g->grid_h)
        return;

    WurmTerrain t = g->terrain[y][x];

    // enemy trail/corner: only clear if owned by this boss
    if ((t == KRIEG_TRAIL_ENEMY || t == KRIEG_CORNER_ENEMY) &&
        g->krieg_trail_owner[y][x] == boss_index)
    {
        g->terrain[y][x] = KRIEG_OPEN_SPACE;
        g->krieg_trail_owner[y][x] = -1;
    }

    // player trail/corner: still clear unconditionally if you want
    if (t == KRIEG_TRAIL_PLAYER || t == KRIEG_CORNER_PLAYER) {
        g->terrain[y][x] = KRIEG_OPEN_SPACE;
        // no owner grid for player
    }
}

static bool krieg_update_player_death_anim(WurmGame* g, float dt) {

    if (!g->death_anim)
        return false;

    g->death_timer -= dt;

    if (g->wurm_len > 0) {

        float segment_time = 1.0f / g->wurm_len;
        int forward = (int)((1.0f - g->death_timer) / segment_time);

        if (forward > g->death_segment_index)
            g->death_segment_index = forward;

        if (forward < g->wurm_len) {
            int idx = (g->wurm_len - 1) - forward;

            // clear terrain for this disappearing segment
            krieg_clear_cell(g, g->wurm[idx].x, g->wurm[idx].y);

            wurm_game_set_death_segment_index(g, idx);
        }
    }

    if (g->death_timer <= 0.0f) {
        g->death_anim = false;
        g->game_over = true;
    }

    return true;    // handled → caller should return
}

// BUG?
static bool krieg_update_boss_death_anims(WurmGame* g, float dt) {

    bool any_anim = false;

    for (int b = 0; b < g->boss_count; ++b)
    {
        if (!g->boss_death_anim[b])
            continue;

        any_anim = true;

        g->boss_death_timer[b] -= dt;

        BossWurm* bs = &g->bosses[b];

        if (bs->len > 0) {

            float segment_time = 1.0f / bs->len;
            int forward = (int)((1.0f - g->boss_death_timer[b]) / segment_time);

            if (forward > g->boss_death_segment_index[b])
                g->boss_death_segment_index[b] = forward;

            if (forward < bs->len) {
                int idx = (bs->len - 1) - forward;

                krieg_clear_cell_boss(g, bs->body[idx].x, bs->body[idx].y, b);

                wurm_game_set_boss_explode_index(g, b, idx);

                // ⭐ Per‑segment ticking (body-based, like before)
                g->score += 10;
            }
        }

        if (g->boss_death_timer[b] <= 0.0f)
        {
            g->boss_death_anim[b] = false;

            // ⭐ Extra scoring + cleanup based on TRAIL tiles
            int trail_tiles = 0;
            for (int y = 0; y < g->grid_h; ++y) {
                for (int x = 0; x < g->grid_w; ++x) {
                    WurmTerrain t = g->terrain[y][x];

                    if ((t == KRIEG_TRAIL_ENEMY || t == KRIEG_CORNER_ENEMY) &&
                        g->krieg_trail_owner[y][x] == b)
                    {
                        g->terrain[y][x] = KRIEG_OPEN_SPACE;
                        g->krieg_trail_owner[y][x] = -1;
                        trail_tiles++;
                    }
                }
            }

            printf("[KRIEG] Boss %d trail tiles cleared = %d\n", b, trail_tiles);

            // ⭐ Bonus: 10 points per cleared trail tile
            g->score += trail_tiles * 10;

            // Now check if ANY boss is still alive or animating
            bool any_alive_or_anim = false;
            for (int k = 0; k < g->boss_count; ++k) {
                if (g->bosses[k].alive || g->boss_death_anim[k]) {
                    any_alive_or_anim = true;
                    break;
                }
            }

            if (!any_alive_or_anim) {
                g->victory = true;

                // ⭐ NEW: trigger global freeze instead of instantly advancing
                wurm_trigger_victory_freeze(g);

                // Tell caller: "yes, something is still animating (the freeze)"
                return true;
            }
        }
    }

    return any_anim;  // true if at least one death anim was active
}

static void krieg_update_speed_modifiers(WurmGame* g, float dt) {

    g->panic_mode = false;

    // Player boost timer
    g->player_speed_timer -= dt;
    if (g->player_speed_timer <= 0.0f)
        g->player_speed_mult = 1.0f;

    // Boss boost timers
    for (int b = 0; b < g->boss_count; ++b) {
        g->boss_speed_timer[b] -= dt;
        if (g->boss_speed_timer[b] <= 0.0f)
            g->boss_speed_mult[b] = 1.0f;
    }

    // Player boost logic
    update_player_boost(g, dt);
    update_engine_sound(g);

}

static void krieg_compute_step_times(WurmGame* g) {

    float base = BASE_PLAYER_STEP_TIME;

    // Apply player speed multiplier
    base /= g->player_speed_mult;

    // Apply boost (half step time)
    if (g->boost_active)
        base *= BOOST_FACTOR;   // 0.5f

    g->step_time = base;

    // Boss step times
    for (int b = 0; b < g->boss_count; ++b) {
        g->bosses[b].step_time =
        BASE_PLAYER_STEP_TIME / g->boss_speed_mult[b];
    }
}

static bool krieg_schedule_steps(WurmGame* g,
                                float dt,
                                bool* out_player_step,
                                bool enemy_step[MAX_WURM_BOSSES]) {

    // Clear outputs
    *out_player_step = false;
    for (int b = 0; b < g->boss_count; ++b)
        enemy_step[b] = false;

    // PLAYER STEP
    g->step_accum += dt;

    if (g->step_accum >= g->step_time) {
        g->step_accum -= g->step_time;
        *out_player_step = true;
    }

    // BOSS STEPS
    for (int b = 0; b < g->boss_count; ++b) {
        BossWurm* bs = &g->bosses[b];
        if (!bs->alive)
            continue;

        bs->step_accum += dt;

        if (bs->step_accum >= bs->step_time) {
            bs->step_accum -= bs->step_time;
            enemy_step[b] = true;
        }
    }

    // ANY MOVEMENT?
    if (*out_player_step)
        return true;

    for (int b = 0; b < g->boss_count; ++b)
        if (enemy_step[b])
            return true;

    // Nobody moves this frame
    return false;
}

static void krieg_do_player_step(WurmGame* g,
                                bool player_step,
                                WurmDirection prev_player_dir,
                                bool* out_player_dies) {

    *out_player_dies = false;
    if (!player_step || g->wurm_len <= 0)
        return;

    //  Compute next head position
    int pdx = 0, pdy = 0;
    krieg_dir_to_vec(g->dir, &pdx, &pdy);

    int px = g->wurm[0].x + pdx;
    int py = g->wurm[0].y + pdy;

    //  Collision: out of bounds
    if (px < 0 || px >= g->grid_w || py < 0 || py >= g->grid_h) {
        *out_player_dies = true;
        start_death_animation(g);
        return;
    }

    //  Collision: terrain
    WurmTerrain cell = g->terrain[py][px];
    if (cell != KRIEG_OPEN_SPACE) {
        if (krieg_is_corner(g, px, py)) {
            *out_player_dies = true;
            start_death_animation(g);
            return;
        }
    }

    //  Leave trail at old head
    int hx = g->wurm[0].x;
    int hy = g->wurm[0].y;

    WurmTerrain trail_type = KRIEG_TRAIL_PLAYER;
    if (prev_player_dir != g->dir)
        trail_type = KRIEG_CORNER_PLAYER;

    g->terrain[hy][hx] = trail_type;

    //  Grow wurm
    if (g->wurm_len + 1 >= g->wurm_capacity) {
        int new_cap = g->wurm_capacity * 2;
        if (new_cap < g->wurm_len + 2)
            new_cap = g->wurm_len + 2;

        g->wurm = realloc(g->wurm, sizeof(WurmCell) * new_cap);
        g->wurm_capacity = new_cap;
    }

    for (int i = g->wurm_len; i > 0; --i)
        g->wurm[i] = g->wurm[i - 1];

    g->wurm_len++;
    g->wurm[0].x = px;
    g->wurm[0].y = py;

    //  KRIEG powerup pickup
    if (g->krieg_powerup.active &&
        px == g->krieg_powerup.x &&
        py == g->krieg_powerup.y &&
        !g->krieg_event.active)
    {
        g->krieg_powerup.active = false;
        g->terrain[py][px] = KRIEG_OPEN_SPACE;

        krieg_reset_event(&g->krieg_event);

        g->krieg_event.active = true;
        g->krieg_event.eater_boss_index = -1;
        g->krieg_event.eater = g->wurm[0];
        g->krieg_event.type = g->krieg_powerup.type;
        g->krieg_event.timer = 0.75f;   // beam lasts 0.75 seconds

        // ⭐ KRIEG score: event triggered
        g->score += 100;

        // Find nearest boss head
        WurmCell eater = g->wurm[0];
        float bestDist = 99999.0f;

        for (int b = 0; b < g->boss_count; ++b) {
            if (!g->bosses[b].alive) continue;

            WurmCell h = g->bosses[b].body[0];
            float dx = eater.x - h.x;
            float dy = eater.y - h.y;
            float d = dx*dx + dy*dy;

            if (d < bestDist) {
                bestDist = d;
                g->krieg_event.target = h;
            }
        }
    }
}

static void krieg_do_boss_steps(WurmGame* g,
                               const bool enemy_step[MAX_WURM_BOSSES]) {

    for (int b = 0; b < g->boss_count; ++b) {

        BossWurm* bs = &g->bosses[b];
        if (!enemy_step[b] || !bs->alive)
            continue;

        int ex = bs->body[0].x;
        int ey = bs->body[0].y;

        // Apply queued direction
        WurmDirection prev_dir = bs->dir;
        if (bs->queued_dir != bs->dir)
            bs->dir = bs->queued_dir;

        int edx = 0, edy = 0;
        krieg_dir_to_vec(bs->dir, &edx, &edy);

        ex += edx;
        ey += edy;

        // Leave trail at old head
        int bhx = bs->body[0].x;
        int bhy = bs->body[0].y;

        WurmTerrain trail_type = KRIEG_TRAIL_ENEMY;
        if (prev_dir != bs->dir)
            trail_type = KRIEG_CORNER_ENEMY;

        g->terrain[bhy][bhx] = trail_type;
        g->krieg_trail_owner[bhy][bhx] = b; // this trail belongs to boss b

        // Grow boss wurm
        if (bs->len + 1 >= bs->capacity) {
            int new_cap = bs->capacity * 2;
            if (new_cap < bs->len + 2)
                new_cap = bs->len + 2;

            bs->body = realloc(bs->body, sizeof(WurmCell) * new_cap);
            bs->capacity = new_cap;
        }

        for (int i = bs->len; i > 0; --i)
            bs->body[i] = bs->body[i - 1];

        bs->len++;
        bs->body[0].x = ex;
        bs->body[0].y = ey;

        // KRIEG powerup pickup by boss
        if (g->krieg_powerup.active &&
            ex == g->krieg_powerup.x &&
            ey == g->krieg_powerup.y &&
            !g->krieg_event.active)
        {
            g->krieg_powerup.active = false;
            g->terrain[ey][ex] = KRIEG_OPEN_SPACE;

            krieg_reset_event(&g->krieg_event);

            g->krieg_event.active = true;
            g->krieg_event.eater_boss_index = b;
            g->krieg_event.eater = bs->body[0];
            g->krieg_event.type = g->krieg_powerup.type;
            g->krieg_event.timer = 0.75f;

            WurmCell eater = bs->body[0];
            float bestDist = 99999.0f;

            // Player as initial target
            {
                float dx = eater.x - g->wurm[0].x;
                float dy = eater.y - g->wurm[0].y;
                float d = dx*dx + dy*dy;
                bestDist = d;
                g->krieg_event.target = g->wurm[0];
            }

            // Other bosses
            for (int k = 0; k < g->boss_count; ++k) {
                if (!g->bosses[k].alive) continue;
                if (k == b) continue;

                WurmCell h = g->bosses[k].body[0];
                float dx = eater.x - h.x;
                float dy = eater.y - h.y;
                float d = dx*dx + dy*dy;

                if (d < bestDist) {
                    bestDist = d;
                    g->krieg_event.target = h;
                }
            }
        }
    }
}

static void krieg_update_event(WurmGame* g, float dt) {

    if (!g->krieg_event.active)
        return;

    g->krieg_event.timer -= dt;

    // Beam finished?
    if (g->krieg_event.timer <= 0.0f) {

        krieg_reset_event(&g->krieg_event);
    }
}

// 🕶️ Simple 🏍️ KRIEG AI AGENT 🕴️
static bool krieg_player_cell_is_safe(const WurmGame* g, int x, int y) {

    if (x < 0 || x >= g->grid_w || y < 0 || y >= g->grid_h)
        return false;

    WurmTerrain t = g->terrain[y][x];

    // DEADLY:
    if (t == KRIEG_WALL ||
        t == KRIEG_CORNER_PLAYER ||
        t == KRIEG_CORNER_ENEMY ||
        t == KRIEG_CORNER_WALL)
        return false;

    // SAFE:
    // - KRIEG_OPEN_SPACE
    // - KRIEG_TRAIL_PLAYER
    // - KRIEG_TRAIL_ENEMY
    // - KRIEG_POWERUP_LIGHTNING
    // - KRIEG_POWERUP_SUNORB
    return true;
}

static bool krieg_player_direction_is_safe(const WurmGame* g, WurmDirection dir) {

    int dx = 0, dy = 0;
    krieg_dir_to_vec(dir, &dx, &dy);

    int nx = g->wurm[0].x + dx;
    int ny = g->wurm[0].y + dy;

    return krieg_player_cell_is_safe(g, nx, ny);
}

static int krieg_flood_fill_area(const WurmGame* g, int sx, int sy) {

    static uint8_t visited[KRIEG_STAGE_HEIGHT][KRIEG_STAGE_WIDTH];
    memset(visited, 0, sizeof(visited));

    int count = 0;

    int qx[1024], qy[1024];
    int qh = 0, qt = 0;

    qx[qt] = sx;
    qy[qt] = sy;
    qt++;

    visited[sy][sx] = 1;

    while (qh < qt)
    {
        int x = qx[qh];
        int y = qy[qh];
        qh++;

        count++;

        static const int dx[4] = {1,-1,0,0};
        static const int dy[4] = {0,0,1,-1};

        for (int i = 0; i < 4; i++)
        {
            int nx = x + dx[i];
            int ny = y + dy[i];

            if (nx < 0 || nx >= g->grid_w || ny < 0 || ny >= g->grid_h)
                continue;

            if (visited[ny][nx])
                continue;

            if (!krieg_player_cell_is_safe(g, nx, ny))
                continue;

            visited[ny][nx] = 1;
            qx[qt] = nx;
            qy[qt] = ny;
            qt++;

            if (qt >= 1024) return count;
        }
    }

    return count;
}

static WurmDirection krieg_random_safe_dir(WurmGame* g) {

    WurmDirection dirs[3] = {
        g->dir,
        turn_left_dir(g->dir),
        turn_right_dir(g->dir)
    };

    WurmDirection safe[3];
    int count = 0;

    for (int i = 0; i < 3; i++)
    {
        WurmDirection d = dirs[i];
        if (d == fress_opposite[g->dir])
            continue;

        if (krieg_player_direction_is_safe(g, d))
            safe[count++] = d;
    }

    if (count == 0)
        return g->dir;

    int r = rand() % count;
    return safe[r];
}

static WurmDirection krieg_player_ai_choose_dir(WurmGame* g, float dt) {

    // ⭐ Opening randomness for variety
    if (g->krieg_ai_random_opening_time > 0.0f)
    {
        g->krieg_ai_random_opening_time -= dt;
        return krieg_random_safe_dir(g);
    }

    WurmDirection cur = g->dir;
    WurmDirection opp = fress_opposite[cur]; // same mapping works

    WurmDirection candidates[3] = {
        cur,
        turn_left_dir(cur),
        turn_right_dir(cur)
    };

    float best_score = -1e9f;
    WurmDirection best_dir = cur;

    const float TRAIL_SELF_PENALTY  = 50.0f;
    const float TRAIL_ENEMY_PENALTY = 25.0f;

    for (int i = 0; i < 3; i++)
    {
        WurmDirection d = candidates[i];

        if (d == opp)
            continue;

        if (!krieg_player_direction_is_safe(g, d))
            continue;

        int dx = 0, dy = 0;
        krieg_dir_to_vec(d, &dx, &dy);

        int nx = g->wurm[0].x + dx;
        int ny = g->wurm[0].y + dy;

        int area = krieg_flood_fill_area(g, nx, ny);
        float score = (float)area;

        // Local bias: avoid stepping onto trails if possible
        WurmTerrain t = g->terrain[ny][nx];
        if (t == KRIEG_TRAIL_PLAYER)
            score -= TRAIL_SELF_PENALTY;
        else if (t == KRIEG_TRAIL_ENEMY)
            score -= TRAIL_ENEMY_PENALTY;

        if (score > best_score)
        {
            best_score = score;
            best_dir = d;
        }
    }

    return best_dir;
}

static void krieg_player_ai_update(WurmGame* g, float dt) {

    if (g->ai_mode == WURM_AI_OFF)
        return;

    if (wurm_stage_get_type(g->stage) != WURM_STAGE_TYPE_KRIEG)
        return;

    WurmDirection ai_dir = krieg_player_ai_choose_dir(g, dt);

    if (ai_dir != WURM_DIR_NONE)
        g->queued_dir = ai_dir;
}

static void update_krieg_mode(WurmGame* g, float dt) {
    if (!g) return;

    // 1) Death animations
    if (krieg_update_player_death_anim(g, dt))
        return;

    if (krieg_update_boss_death_anims(g, dt))
        return;

    if (g->game_over)
        return;

    // 2) Speed modifiers + step times
    krieg_update_speed_modifiers(g, dt);
    krieg_compute_step_times(g);

    // 3) Decide who moves this frame
    bool player_step = false;
    bool enemy_step[MAX_WURM_BOSSES] = { false };

    if (!krieg_schedule_steps(g, dt, &player_step, enemy_step))
        return;

    // 4) Boss AI
    if (player_step || memchr(enemy_step, 1, sizeof(enemy_step))) {
        for (int b = 0; b < g->boss_count; ++b) {
            if (enemy_step[b] && g->bosses[b].alive)
                krieg_boss_ai_update(g, b);
        }
    }

    // 4.4) KRIEG AI takeover
    krieg_player_ai_update(g, dt);

    // 4.5) Apply queued player direction
    WurmDirection prev_player_dir = g->dir;
    if (g->queued_dir != g->dir)
        g->dir = g->queued_dir;
    g->turn_consumed = false;

    // 5) Player step
    bool player_dies = false;
    krieg_do_player_step(g, player_step, prev_player_dir, &player_dies);
    if (player_dies)
        return;

    // 6) Boss steps
    krieg_do_boss_steps(g, enemy_step);

    // 7) Powerup respawn logic (after events/beam update)
    krieg_update_event(g, dt);

    // 8) Respawn powerup if event finished
    if (!g->krieg_powerup.active && !g->krieg_event.active) {
        krieg_spawn_powerup(g);
    }
}

// END 🏍️



// BEGIN 👾
// FRESSER
// NOTE: FRESSER’s entire movement system is center‑based.
// BUG but rendering uses tile‑top‑left coordinates.

static void fresser_load_terrain(WurmGame* g,
                                const WurmTerrain* src,
                                int w, int h) {
    g->grid_w = w;
    g->grid_h = h;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            g->terrain[y][x] = src[y * w + x];
        }
    }
}

static void fresser_find_gate(WurmGame* g) {

    g->gate_left_x  = -1;
    g->gate_right_x = -1;
    g->gate_y       = -1;

    for (int y = 0; y < g->grid_h; y++)
    {
        for (int x = 0; x < g->grid_w; x++)
        {
            if (g->terrain[y][x] == FRESS_FEIND_GATE)
            {
                if (g->gate_left_x == -1)
                {
                    g->gate_left_x = x;
                    g->gate_y = y;
                }
                else
                {
                    g->gate_right_x = x;
                }
            }
        }
    }

    // Instead of averaging the two gate tiles:
    g->bunker_x = g->gate_right_x;   // ← pick a gate tile
    g->bunker_y = g->gate_y + 1;

}

static inline bool is_passable(WurmTerrain t)
{
    return (t == OPEN_SPACE ||
    t == FRESS_SPRIT ||
    t == FRESS_AKKUMULATOR);
}

static Vec2i clamp_to_open(const WurmGame* g, int x, int y)
{
    if (x >= 0 && x < g->grid_w &&
        y >= 0 && y < g->grid_h &&
        is_passable(g->terrain[y][x]))
    {
        return (Vec2i){x, y};
    }

    // Spiral search up to radius 6
    for (int r = 1; r <= CLAMP_SEARCH_RADIUS; r++)
    {
        for (int dy = -r; dy <= r; dy++)
            for (int dx = -r; dx <= r; dx++)
            {
                int nx = x + dx;
                int ny = y + dy;

                if (nx >= 0 && nx < g->grid_w &&
                    ny >= 0 && ny < g->grid_h &&
                    is_passable(g->terrain[ny][nx]))
                {
                    return (Vec2i){nx, ny};
                }
            }
    }

    // fallback: return original
    return (Vec2i){x, y};
}

static void compute_stürmen_targets(WurmGame* g) {

    int bx = g->bunker_x;
    int by = g->bunker_y;

    // Relative offsets
    const Vec2i rel[BOSS_COUNT] = {
        { +12, +14 },   // V10_Boss β Beta Quadrant    =   ~bottom‑right area
        { -12, -14 },   // V8_Boss  γ Gamma Quadrant   =   ~top‑left area
        { +12, -14 },   // R6_Boss  δ Delta Quadrant   =   ~top‑right area
        { -12, +14 },   // V6_Boss  α Alpha Quadrant   =   ~bottom‑left area
        { +8,   0  },   // R4_Boss  ρ Right Gate       =   ~centre-right
        { -8,   0  }    // R3_Boss  λ Left Gate        =   ~centre-left
    };

    for (int i = 0; i < BOSS_COUNT; i++)
    {
        int tx = bx + rel[i].x;
        int ty = by + rel[i].y;

        g->stürmen_targets[i] = clamp_to_open(g, tx, ty);
    }

    g->stürmen_ready = true;
}

static Vec2i get_stürmen_target(const WurmGame* g, BossID id) {

    return g->stürmen_targets[id];
}

static inline bool fress_in_bounds(const WurmGame* g, int tx, int ty) {

    return tx >= 0 && tx < g->grid_w &&
    ty >= 0 && ty < g->grid_h;
}

static bool is_tunnel_tile(const WurmGame* g, int tx, int ty) {

    if (!fress_in_bounds(g, tx, ty))
        return false;

    return g->terrain[ty][tx] == FRESS_TUNNEL;
}

static const LevelParams level_table[] = {
   //Speed        //Feind-Speed
    {160.0f, 72.0f,  70.0f, 0.45f, 0.60f, 6.0f, 20, 10, 1.25f, 1.50f, SYM_CHERRY,  800}, // L1
    {160.0f, 72.0f,  80.0f, 0.45f, 0.60f, 5.0f, 30, 15, 1.25f, 1.50f, SYM_LEMON,  1600}, // L2
    {160.0f, 72.0f,  90.0f, 0.45f, 0.60f, 4.0f, 40, 20, 1.25f, 1.50f, SYM_ORANGE, 2400}, // L3
    {160.0f, 72.0f, 100.0f, 0.45f, 0.60f, 3.0f, 50, 25, 1.25f, 1.50f, SYM_PLUM,   3200}, // L4

};

static const LevelParams* get_level_params(int level) {

    if (level < 1) level = 1;
    if (level > 4) level = 4;
    return &level_table[level - 1];
}

static bool is_wall_for_fresser(const WurmGame* g, int tx, int ty) {

    if (tx < 0 || tx >= g->grid_w ||
        ty < 0 || ty >= g->grid_h)
        return true;

    WurmTerrain t = g->terrain[ty][tx];

    if (t == FRESS_WALL) return true;
    if (t == FRESS_FEIND_GATE) return true;

    return false;
}

static bool is_wall_for_feind(const BossWurm* gh, const WurmGame* g, int tx, int ty) {

    if (tx < 0 || tx >= g->grid_w ||
        ty < 0 || ty >= g->grid_h)
        return true;

    WurmTerrain t = g->terrain[ty][tx];

    if (t == FRESS_WALL)
        return true;

    if (t == FRESS_FEIND_GATE)
    {
        // BESIEGTE feinde always pass
        if (gh->mode == BOSSMODE_BESIEGT)
            return false;

        // Feinds inside house can leave
        if (gh->body[0].y >= g->bunker_y)
            return false;

        // Feinds outside cannot enter
        return true;
    }

    return false;
}

static bool can_move_fresser(const WurmGame* g, int tx, int ty, WurmDirection dir) {
    int nx = tx + dir_dx[dir];
    int ny = ty + dir_dy[dir];

    // Wrap tunnels
    if (nx < 0) nx = g->grid_w - 1;
    else if (nx >= g->grid_w) nx = 0;

    if (ny < 0 || ny >= g->grid_h)
        return false;

    WurmTerrain t = g->terrain[ny][nx];

    if (t == FRESS_TUNNEL)
        return true;

    return !is_wall_for_fresser(g, nx, ny);
}

static bool can_move_feind(const BossWurm* gh, const WurmGame* g,
                           int tx, int ty, WurmDirection dir) {

    int nx = tx + dir_dx[dir];
    int ny = ty + dir_dy[dir];

    // Vertical bounds are always strict
    if (ny < 0 || ny >= g->grid_h)
        return false;

    WurmTerrain cur_t = g->terrain[ty][tx];

    // ⭐ SPECIAL CASE: stepping horizontally off a FRESS_TUNNEL tile
    if (cur_t == FRESS_TUNNEL && (dir == WURM_DIR_LEFT || dir == WURM_DIR_RIGHT))
    {
        // Allow BFS / movement to handle wrap of nx
        // We only need to ensure the row is valid (ny already checked)
        return true;
    }

    // For all other tiles: no horizontal wrap here
    if (nx < 0 || nx >= g->grid_w)
        return false;

    WurmTerrain t = g->terrain[ny][nx];

    if (t == FRESS_TUNNEL)
        return true;

    return !is_wall_for_feind(gh, g, nx, ny);
}

// 🚂 V10_Boss — direct jagen
static Vec2i get_v10_boss_target(const WurmGame* g) {

    return (Vec2i){ g->wurm[0].x, g->wurm[0].y };
}

// 🏎️ V8_Boss — ambush
static Vec2i get_v8_boss_target(const WurmGame* g) {

    int px = g->wurm[0].x;
    int py = g->wurm[0].y;

    int dx = dir_dx[g->dir];
    int dy = dir_dy[g->dir];

    int tx = px + dx * 4;
    int ty = py + dy * 4;

    return (Vec2i){ tx, ty };
}

// 🚕 R6_Boss — vector from V10_Boss to V8_Boss’s 2‑ahead tile
static Vec2i get_r6_boss_target(const WurmGame* g) {

    const BossWurm* v10_boss = &g->bosses[V10_ENGINE];

    int px = g->wurm[0].x + dir_dx[g->dir] * 2;
    int py = g->wurm[0].y + dir_dy[g->dir] * 2;

    if (g->dir == WURM_DIR_UP)
        px -= 2;

    int vx = px - v10_boss->body[0].x;
    int vy = py - v10_boss->body[0].y;

    return (Vec2i){
        v10_boss->body[0].x + vx * 2,
        v10_boss->body[0].y + vy * 2
    };
}

// 🚓 V6_Boss — jagen unless close
static Vec2i get_v6_boss_target(const WurmGame* g) {

    const BossWurm* v6_boss = &g->bosses[V6_ENGINE];

    int dx = g->wurm[0].x - v6_boss->body[0].x;
    int dy = g->wurm[0].y - v6_boss->body[0].y;

    if (dx*dx + dy*dy <= 64)
        return get_stürmen_target(g, V6_ENGINE);

    return (Vec2i){ g->wurm[0].x, g->wurm[0].y };
}

// 🚙 R4_Boss — jagen unless close, then random move
static Vec2i get_r4_boss_target(const WurmGame* g) {

    const BossWurm* r4 = &g->bosses[R4_ENGINE];

    int dx = g->wurm[0].x - r4->body[0].x;
    int dy = g->wurm[0].y - r4->body[0].y;

    // If close → wander corridors
    if (dx*dx + dy*dy <= 36) {
        // Pick a random corridor tile
        int tx = 9 + (rand() % 10);
        int ty = 9 + (rand() % 10);
        return (Vec2i){ tx, ty };
    }

    // Otherwise → jagen
    return (Vec2i){ g->wurm[0].x, g->wurm[0].y };
}

// 🚚 R3_Boss — orbit centre + jagen when close + “check engine light”
static Vec2i get_r3_boss_target(const WurmGame* g) {

    const BossWurm* r3 = &g->bosses[R3_ENGINE];

    int px = g->wurm[0].x;
    int py = g->wurm[0].y;

    int dx = px - r3->body[0].x;
    int dy = py - r3->body[0].y;

    // If close → chase
    if (dx*dx + dy*dy <= 49)
        return (Vec2i){ px, py };

    // Otherwise → orbit around centre
    static float angle = 0.0f;
    angle += 0.05f;

    int cx = g->grid_w / 2;
    int cy = g->grid_h / 2;

    int tx = cx + (int)(cosf(angle) * 6.0f);
    int ty = cy + (int)(sinf(angle) * 6.0f);

    return (Vec2i){ tx, ty };
}

static Vec2i get_feind_target(BossID id, BossMode mode, const WurmGame* g) {
    // Jagdt mode
    if (mode == BOSSMODE_BLITZKRIEG)
        return get_stürmen_target(g, id);

    // Besiegt? → return to house
    if (mode == BOSSMODE_BESIEGT || mode == BOSSMODE_IM_BUNKER)
        return (Vec2i){ g->bunker_x, g->bunker_y };

    // Jagdt mode
    switch (id)
    {
        case V10_ENGINE: return get_v10_boss_target(g);
        case V8_ENGINE:  return get_v8_boss_target(g);
        case R6_ENGINE:  return get_r6_boss_target(g);
        case V6_ENGINE:  return get_v6_boss_target(g);
        case R4_ENGINE:  return get_r4_boss_target(g);
        case R3_ENGINE:  return get_r3_boss_target(g);
        case BOSS_COUNT:
          break;
        }

    return (Vec2i){ g->wurm[0].x, g->wurm[0].y };
}

static void switch_feind_mode(BossWurm* gh, BossMode new_mode) {

    if (gh->mode == new_mode)
        return;

    BossMode old = gh->mode;
    gh->mode = new_mode;

    bool old_normal = (old == BOSSMODE_BLITZKRIEG || old == BOSSMODE_JAGDT);
    bool new_normal = (new_mode == BOSSMODE_BLITZKRIEG || new_mode == BOSSMODE_JAGDT);

    if ((old_normal && new_normal) ||
        (old_normal && new_mode == BOSSMODE_VERWUNDBAR) ||
        (old == BOSSMODE_VERWUNDBAR && new_normal))
    {
        gh->dir = fress_opposite[gh->dir];
    }

    // ⭐ clear stale JAGD path when entering vulnerable mode
    if (new_mode == BOSSMODE_VERWUNDBAR)
    {
        gh->path.length = 0;
        gh->path.index  = 0;
    }
}

// 💗 1. Bonus life helper
static void fresser_check_bonus_life(WurmGame* g) {

    if (!g->fress_bonus_life_awarded && g->score >= 9001) // "Its over 9000!"
    {
        g->fress_bonus_life_awarded = true;
        g->fress_lives++;

        if (!g->training_mode)
            play_sound_on_channel("heal", -1);
    }
}

// 🛞 2. Turning logic
static void fresser_handle_turn(WurmGame* g) {

    int tx = g->wurm[0].x;
    int ty = g->wurm[0].y;

    float center_x = tx * TILE_SIZE + TILE_SIZE * 0.5f;
    float center_y = ty * TILE_SIZE + TILE_SIZE * 0.5f;

    const float ALIGN_EPS = 1.0f; // a bit more forgiving

    if (g->queued_dir == WURM_DIR_NONE ||
        g->queued_dir == g->dir)
        return;

    // Only care about alignment on the perpendicular axis
    bool aligned_perp = false;

    if (g->queued_dir == WURM_DIR_LEFT || g->queued_dir == WURM_DIR_RIGHT)
    {
        // turning into horizontal → need to be aligned vertically
        aligned_perp = fabsf(g->fress_py - center_y) < ALIGN_EPS;
    }
    else
    {
        // turning into vertical → need to be aligned horizontally
        aligned_perp = fabsf(g->fress_px - center_x) < ALIGN_EPS;
    }

    if (!aligned_perp)
        return;

    // Check if the tile in queued_dir is walkable
    if (!can_move_fresser(g, tx, ty, g->queued_dir))
        return;

    // Snap perpendicular axis to center when turning
    if (g->queued_dir == WURM_DIR_LEFT || g->queued_dir == WURM_DIR_RIGHT)
        g->fress_py = center_y;
    else
        g->fress_px = center_x;

    g->dir = g->queued_dir;
}

// 🥾 3. Movement logic
static void fresser_move(WurmGame* g, float dt) {

    if (g->fress_move_cooldown > 0.0f)
    {
        g->fress_move_cooldown -= dt;
        if (g->fress_move_cooldown < 0.0f)
            g->fress_move_cooldown = 0.0f;
        return;
    }

    const LevelParams* lp = get_level_params(g->fress_level);
    float speed = lp->fress_speed;

    if (wurm_game_is_boosting(g))
        speed *= 2.0f;

    int tx = g->wurm[0].x;
    int ty = g->wurm[0].y;

    float step = speed * dt;

    float center_x = tx * TILE_SIZE + TILE_SIZE * 0.5f;
    float center_y = ty * TILE_SIZE + TILE_SIZE * 0.5f;

    // axis locking
    if (g->dir == WURM_DIR_LEFT || g->dir == WURM_DIR_RIGHT)
        g->fress_py = center_y;
    else
        g->fress_px = center_x;

    // movement with "stop at center if next tile is blocked"
    if (g->dir == WURM_DIR_RIGHT)
    {
        // if we're left of center → always allowed to move up to center
        if (g->fress_px < center_x)
        {
            float max_step = center_x - g->fress_px;
            float move = (step < max_step) ? step : max_step;
            g->fress_px += move;
        }
        else if (can_move_fresser(g, tx, ty, g->dir))
        {
            g->fress_px += step;
        }
    }
    else if (g->dir == WURM_DIR_LEFT)
    {
        if (g->fress_px > center_x)
        {
            float max_step = g->fress_px - center_x;
            float move = (step < max_step) ? step : max_step;
            g->fress_px -= move;
        }
        else if (can_move_fresser(g, tx, ty, g->dir))
        {
            g->fress_px -= step;
        }
    }
    else if (g->dir == WURM_DIR_DOWN)
    {
        if (g->fress_py < center_y)
        {
            float max_step = center_y - g->fress_py;
            float move = (step < max_step) ? step : max_step;
            g->fress_py += move;
        }
        else if (can_move_fresser(g, tx, ty, g->dir))
        {
            g->fress_py += step;
        }
    }
    else if (g->dir == WURM_DIR_UP)
    {
        if (g->fress_py > center_y)
        {
            float max_step = g->fress_py - center_y;
            float move = (step < max_step) ? step : max_step;
            g->fress_py -= move;
        }
        else if (can_move_fresser(g, tx, ty, g->dir))
        {
            g->fress_py -= step;
        }
    }
}

// 📲 4. Tunnel wrapping
static void fresser_wrap_tunnels(WurmGame* g) {

    int map_px_width = g->grid_w * TILE_SIZE;

    if (g->fress_px < 0)
        g->fress_px += map_px_width;
    else if (g->fress_px >= map_px_width)
        g->fress_px -= map_px_width;
}

// 🪟 5. Update tile position (and re-center fress_px/py)
static void fresser_update_tile_position(WurmGame* g) {

    int old_tx = g->wurm[0].x;
    int old_ty = g->wurm[0].y;

    // Compute tile center of current tile
    float center_x = old_tx * TILE_SIZE + TILE_SIZE * 0.5f;
    float center_y = old_ty * TILE_SIZE + TILE_SIZE * 0.5f;

    // Only update tile index when crossing the center
    int tx = old_tx;
    int ty = old_ty;

    if (g->dir == WURM_DIR_RIGHT && g->fress_px > center_x)
        tx = old_tx + 1;
    else if (g->dir == WURM_DIR_LEFT && g->fress_px < center_x)
        tx = old_tx - 1;
    else if (g->dir == WURM_DIR_DOWN && g->fress_py > center_y)
        ty = old_ty + 1;
    else if (g->dir == WURM_DIR_UP && g->fress_py < center_y)
        ty = old_ty - 1;

    // Wrap tunnels
    if (tx < 0) tx = g->grid_w - 1;
    else if (tx >= g->grid_w) tx = 0;

    g->wurm[0].x = tx;
    g->wurm[0].y = ty;

    // Tile transition logic (slowdown)
    if (tx != old_tx || ty != old_ty)
    {
        WurmTerrain t = g->terrain[ty][tx];

        const float SPRIT_PAUSE       = 1.0f / 60.0f;
        const float AKKUMULATOR_PAUSE = 2.0f / 60.0f;

        if (t == FRESS_SPRIT)
            g->fress_move_cooldown = SPRIT_PAUSE;
        else if (t == FRESS_AKKUMULATOR)
            g->fress_move_cooldown = AKKUMULATOR_PAUSE;
    }
}

// 🫥 6. Dot collision
static void fresser_handle_gas_collision(WurmGame* g) {

    int tx = g->wurm[0].x;
    int ty = g->wurm[0].y;

    if (g->terrain[ty][tx] != FRESS_SPRIT)
        return;

    g->terrain[ty][tx] = OPEN_SPACE;

    g->gasoline_remaining--;
    g->score += 8;
    g->gasoline_eaten++;

    if (!g->training_mode)
        play_sound_on_channel("fangs_bite", -1);

    if (g->gasoline_remaining <= 0)
        g->level_complete = true;
}

// 🪫 7. Akkumulator collision
static void fresser_handle_akkumulator_collision(WurmGame* g) {

    int tx = g->wurm[0].x;
    int ty = g->wurm[0].y;

    if (g->terrain[ty][tx] != FRESS_AKKUMULATOR)
        return;

    const LevelParams* lp = get_level_params(g->fress_level);

    g->terrain[ty][tx] = OPEN_SPACE;

    g->akkumulatoren_remaining--;
    g->score += 100;
    g->gasoline_eaten++;
    g->feinde_besiegt_this_power = 0;

    g->vulnerable_total = lp->vulnerable_time;

    g->vulnerable_timer = lp->vulnerable_time;
    g->vulnerable_flashing = false;

    if (!g->training_mode)
        play_sound_on_channel("level_up", -1);

    for (int i = 0; i < g->boss_count; i++)
    {
        BossWurm* gh = &g->bosses[i];

        if (gh->mode != BOSSMODE_BESIEGT &&
            gh->mode != BOSSMODE_IM_BUNKER)
        {
            switch_feind_mode(gh, BOSSMODE_VERWUNDBAR);
        }
    }
}

// 🪜 FRESSER state machine
static void update_fresser(WurmGame* g, float dt) {

    fresser_check_bonus_life(g);
    fresser_handle_turn(g);
    fresser_move(g, dt);
    fresser_wrap_tunnels(g);
    fresser_update_tile_position(g);
    fresser_handle_gas_collision(g);
    fresser_handle_akkumulator_collision(g);
}

static const float engine_speed_mult[BOSS_COUNT] = {
    1.40f, // V10
    1.20f, // V8
    1.00f, // R6
    0.90f, // V6
    0.70f, // R4
    0.60f  // R3 🐌 Down-sizing issues...
};

static float feind_get_effective_speed(const WurmGame* g,
                                       const BossWurm* gh) {

    const LevelParams* lp = get_level_params(g->fress_level);

    float base_speed = lp->feind_speed;

    // 1. Engine power curve
    base_speed *= engine_speed_mult[gh->id];

    // 2. Rage boosts (V10 only)
    if (gh->id == V10_ENGINE)
    {
        if (gh->rage2)
            base_speed *= lp->rage2_speed_mult;
        else if (gh->rage1)
            base_speed *= lp->rage1_speed_mult;
    }

    // 3. 🟨 R3 "Check Engine Light" slowdown
    if (gh->id == R3_ENGINE)
    {
        const BossWurm* v10 = &g->bosses[V10_ENGINE];

        if (v10->rage2)
            base_speed *= 0.60f;   // 40% slower
        else if (v10->rage1)
            base_speed *= 0.75f;   // 25% slower
    }

    // 4. BESIEGT mode speed-up
    if (gh->mode == BOSSMODE_BESIEGT)
        base_speed *= 2.5f;

    // 5. Tile-based modifiers
    float mult = 1.0f;

    int gx = gh->body[0].x;
    int gy = gh->body[0].y;

    if (is_tunnel_tile(g, gx, gy))
        mult *= lp->feind_tunnel_mult;

    if (gh->mode == BOSSMODE_VERWUNDBAR)
        mult *= lp->feind_vuln_mult;

    // 6. Global scale
    return base_speed * mult * GLOBAL_FEIND_SPEED_SCALE;
}

static int count_valid_exits(const BossWurm* gh,
                             const WurmGame* g,
                             int tx, int ty,
                             WurmDirection ignore) {

    int count = 0;

    for (int d = 0; d < 4; d++) {
        WurmDirection nd = (WurmDirection)d;

        if (nd == ignore)
            continue;

        if (can_move_feind(gh, g, tx, ty, nd))
            count++;
    }

    return count;
}

static void feind_move_vulnerable(WurmGame* g, BossWurm* gh, float dt) {

    // Derive tile from px/py
    int gx = (int)(gh->px / TILE_SIZE);
    int gy = (int)(gh->py / TILE_SIZE);

    gh->body[0].x = gx;
    gh->body[0].y = gy;

    float speed = feind_get_effective_speed(g, gh);

    WurmDirection back = fress_opposite[gh->dir];

    float center_x = gx * TILE_SIZE + TILE_SIZE * 0.5f;
    float center_y = gy * TILE_SIZE + TILE_SIZE * 0.5f;

    const float CENTER_EPS = 0.25f;

    bool at_center =
    fabsf(gh->px - center_x) < CENTER_EPS &&
    fabsf(gh->py - center_y) < CENTER_EPS;

    if (at_center)
    {
        if (!can_move_feind(gh, g, gx, gy, gh->dir))
        {
            WurmDirection candidates[4];
            int count = 0;

            for (int d = 0; d < 4; d++)
            {
                WurmDirection nd = (WurmDirection)d;
                if (nd == back) continue;
                if (can_move_feind(gh, g, gx, gy, nd))
                    candidates[count++] = nd;
            }

            if (count > 0)
            {
                int idx = rng_range(&g->rng, count);
                gh->dir = candidates[idx];
            }
            else if (can_move_feind(gh, g, gx, gy, back))
            {
                gh->dir = back;
            }
        }
        else
        {
            // optional: randomize at intersections too
            if (count_valid_exits(gh, g, gx, gy, back) >= 2)
            {
                WurmDirection candidates[4];
                int count = 0;

                for (int d = 0; d < 4; d++)
                {
                    WurmDirection nd = (WurmDirection)d;
                    if (nd == back) continue;
                    if (can_move_feind(gh, g, gx, gy, nd))
                        candidates[count++] = nd;
                }

                if (count > 0)
                {
                    int idx = rng_range(&g->rng, count);
                    gh->dir = candidates[idx];
                }
            }
        }
    }

    if (can_move_feind(gh, g, gx, gy, gh->dir))
    {
        gh->px += dir_dx[gh->dir] * speed * dt;
        gh->py += dir_dy[gh->dir] * speed * dt;
    }
    //HACK
    // If not centered AND forward is blocked → slide to center
    if (!at_center && !can_move_feind(gh, g, gx, gy, gh->dir))
    {
        float step = speed * dt;

        // move toward center along the axis of movement
        if (gh->dir == WURM_DIR_LEFT || gh->dir == WURM_DIR_RIGHT)
        {
            float dx = center_x - gh->px;
            if (fabsf(dx) <= step)
                gh->px = center_x;
            else
                gh->px += (dx > 0 ? step : -step);
        }
        else
        {
            float dy = center_y - gh->py;
            if (fabsf(dy) <= step)
                gh->py = center_y;
            else
                gh->py += (dy > 0 ? step : -step);
        }

        // update tile AFTER movement
        gh->body[0].x = (int)(gh->px / TILE_SIZE);
        gh->body[0].y = (int)(gh->py / TILE_SIZE);
        return;
    }

    int map_px_width = g->grid_w * TILE_SIZE;

    if (gh->px < 0) gh->px += map_px_width;
    else if (gh->px >= map_px_width) gh->px -= map_px_width;

    int new_gx = (int)(gh->px / TILE_SIZE);
    int new_gy = (int)(gh->py / TILE_SIZE);

    gh->body[0].x = new_gx;
    gh->body[0].y = new_gy;
}

// 🚂 PATHFINDING
static bool find_tunnel_on_row(const WurmGame* g, int row,
                               Vec2i* out_left, Vec2i* out_right) {

    bool found_left  = false;
    bool found_right = false;

    out_left->x  = -1;
    out_left->y  = -1;
    out_right->x = -1;
    out_right->y = -1;

    for (int x = 0; x < g->grid_w; ++x)
    {
        if (g->terrain[row][x] == FRESS_TUNNEL)
        {
            if (!found_left)
            {
                out_left->x = x;
                out_left->y = row;
                found_left = true;
            }
            else
            {
                out_right->x = x;
                out_right->y = row;
                found_right = true;
            }
        }
    }

    // Return true if at least one tunnel tile exists on this row
    return found_left || found_right;
}

#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))
static void feind_compute_path(const WurmGame* g,
                               const BossWurm* gh,
                               int sx, int sy,
                               int tx, int ty,
                               FeindPath* out) {

    const int W = g->grid_w;
    const int H = g->grid_h;

    bool visited[64][64] = {0};
    Vec2i came_from[64][64];
    Vec2i queue[4096];

    int head = 0, tail = 0;

    tx = CLAMP(tx, 0, W - 1);
    ty = CLAMP(ty, 0, H - 1);

    out->length = 0;
    out->index  = 0;

    // Already at target → no path needed
    if (sx == tx && sy == ty)
        return;

    queue[tail++] = (Vec2i){sx, sy};
    visited[sy][sx] = true;
    came_from[sy][sx] = (Vec2i){sx, sy};

    bool found = false;

    while (head < tail)
    {
        Vec2i cur = queue[head++];

        if (cur.x == tx && cur.y == ty)
        {
            found = true;
            break;
        }

        for (int d = 0; d < 4; d++)
        {
            WurmDirection nd = (WurmDirection)d;

            if (!can_move_feind(gh, g, cur.x, cur.y, nd))
                continue;

            int nx = cur.x + dir_dx[nd];
            int ny = cur.y + dir_dy[nd];

            // ⭐ TUNNEL WRAP ONLY FROM FRESS_TUNNEL TILES
            if (g->terrain[cur.y][cur.x] == FRESS_TUNNEL)
            {
                if (nx < 0)      nx = W - 1;
                else if (nx >= W) nx = 0;
            }
            else
            {
                // No wrap allowed from non-tunnel tiles
                if (nx < 0 || nx >= W)
                    continue;
            }

            if (ny < 0 || ny >= H)
                continue;

            if (visited[ny][nx])
                continue;

            visited[ny][nx] = true;
            came_from[ny][nx] = cur;
            queue[tail++] = (Vec2i){nx, ny};
        }
    }

    if (!found)
        return;

    // Reconstruct path
    Vec2i cur = (Vec2i){tx, ty};
    while (!(cur.x == sx && cur.y == sy))
    {
        if (out->length >= 128)
            break;

        out->nodes[out->length++] = cur;
        cur = came_from[cur.y][cur.x];
    }

    // Reverse
    for (int i = 0; i < out->length / 2; i++)
    {
        Vec2i tmp = out->nodes[i];
        out->nodes[i] = out->nodes[out->length - 1 - i];
        out->nodes[out->length - 1 - i] = tmp;
    }
}

static void feind_ensure_path(WurmGame* g, BossWurm* gh) {

    int gx = (int)(gh->px / TILE_SIZE);
    int gy = (int)(gh->py / TILE_SIZE);

    gh->body[0].x = gx;
    gh->body[0].y = gy;

    if (gh->mode == BOSSMODE_VERWUNDBAR)
        return;

    if (gh->last_mode != gh->mode)
    {
        gh->path.length = 0;
        gh->path.index  = 0;
        gh->last_mode   = gh->mode;
    }

    Vec2i tgt = get_feind_target(gh->id, gh->mode, g);

    // ⭐ TUNNEL-AWARE TARGET ADJUSTMENT
    {
        Vec2i left_tun, right_tun;
        if (find_tunnel_on_row(g, gy, &left_tun, &right_tun))
        {
            int w = g->grid_w;

            // direct horizontal distance
            int dx_direct = abs(tgt.x - gx);

            // compute wrap distances for left and right tunnels
            int dx_wrap_left  = INT_MAX;
            int dx_wrap_right = INT_MAX;

            if (left_tun.x != -1)
            {
                dx_wrap_left =
                abs(left_tun.x - gx) +
                abs(((tgt.x + w) % w) - left_tun.x);
            }

            if (right_tun.x != -1)
            {
                dx_wrap_right =
                abs(right_tun.x - gx) +
                abs(((tgt.x + w) % w) - right_tun.x);
            }

            // pick the shorter tunnel route
            int dx_best = dx_wrap_left;
            Vec2i best_tunnel = left_tun;

            if (dx_wrap_right < dx_best)
            {
                dx_best = dx_wrap_right;
                best_tunnel = right_tun;
            }

            // If tunnel route is clearly shorter, retarget to tunnel entrance
            if (dx_best + 2 < dx_direct)
            {
                tgt = best_tunnel;
            }
        }
    }

    if (tgt.x != gh->last_target.x ||
        tgt.y != gh->last_target.y)


    {
        feind_compute_path(g, gh, gx, gy, tgt.x, tgt.y, &gh->path);
        gh->path.index   = 0;
        gh->last_target  = tgt;
        return;
    }

    if (gh->path.length == 0 || gh->path.index >= gh->path.length)
    {
        feind_compute_path(g, gh, gx, gy, tgt.x, tgt.y, &gh->path);
        gh->path.index   = 0;
        gh->last_target  = tgt;
    }

    if (gh->path.length == 0 &&
        (gx != tgt.x || gy != tgt.y))
    {
        Vec2i stürmen = get_stürmen_target(g, gh->id);
        feind_compute_path(g, gh, gx, gy, stürmen.x, stürmen.y, &gh->path);
        gh->path.index   = 0;
        gh->last_target  = stürmen;
    }
}

static void feind_follow_path(WurmGame* g, BossWurm* gh, float speed, float dt) {

    int gx = (int)(gh->px / TILE_SIZE);
    int gy = (int)(gh->py / TILE_SIZE);

    gh->body[0].x = gx;
    gh->body[0].y = gy;

    // ⭐ TUNNEL TRAVEL MODE
    if (gh->tunnel_travel)
    {
        float step = speed * dt * 0.5f; // tunnels are slower
        gh->px += dir_dx[gh->tunnel_dir] * step;

        int map_px_width = g->grid_w * TILE_SIZE;

        // wrap horizontally
        if (gh->px < 0) gh->px += map_px_width;
        else if (gh->px >= map_px_width) gh->px -= map_px_width;

        int new_gx = (int)(gh->px / TILE_SIZE);
        int new_gy = (int)(gh->py / TILE_SIZE);

        gh->body[0].x = new_gx;
        gh->body[0].y = new_gy;

        // exit tunnel when leaving tunnel tiles
        if (g->terrain[new_gy][new_gx] != FRESS_TUNNEL)
        {
            gh->tunnel_travel = false;
            gh->path.length = 0; // force new path
        }

        return;
    }

    // ⭐ ENTER TUNNEL
    if (g->terrain[gy][gx] == FRESS_TUNNEL)
    {
        gh->tunnel_travel = true;
        gh->tunnel_dir = (gh->dir == WURM_DIR_LEFT || gh->dir == WURM_DIR_RIGHT)
        ? gh->dir
        : WURM_DIR_LEFT;
        return;
    }

    // ⭐ NORMAL PATH FOLLOWING
    if (gh->path.length == 0 || gh->path.index >= gh->path.length)
        return;

    Vec2i tile = gh->path.nodes[gh->path.index];

    // reached current node?
    if (gx == tile.x && gy == tile.y)
    {
        gh->path.index++;
        if (gh->path.index >= gh->path.length)
            return;

        tile = gh->path.nodes[gh->path.index];
    }

    int dx = tile.x - gx;
    int dy = tile.y - gy;

    WurmDirection desired = gh->dir;

    if (abs(dx) > abs(dy))
        desired = (dx > 0 ? WURM_DIR_RIGHT : WURM_DIR_LEFT);
    else if (dy != 0)
        desired = (dy > 0 ? WURM_DIR_DOWN : WURM_DIR_UP);

    gh->dir = desired;

    float step = speed * dt;

    // ⭐ CONTINUOUS MOVEMENT ON GRID LINES
    if (gh->dir == WURM_DIR_LEFT || gh->dir == WURM_DIR_RIGHT)
    {
        // lock to row center
        gh->py = gy * TILE_SIZE + TILE_SIZE * 0.5f;
        gh->px += dir_dx[gh->dir] * step;
    }
    else
    {
        // lock to column center
        gh->px = gx * TILE_SIZE + TILE_SIZE * 0.5f;
        gh->py += dir_dy[gh->dir] * step;
    }

    // update tile index
    int new_gx = (int)(gh->px / TILE_SIZE);
    int new_gy = (int)(gh->py / TILE_SIZE);

    gh->body[0].x = new_gx;
    gh->body[0].y = new_gy;
}

static void feind_move(WurmGame* g, BossWurm* gh, float dt) {

    // ⭐ TUNNEL TRAVEL MODE
    if (gh->tunnel_travel)
    {
        float step = feind_get_effective_speed(g, gh) * dt * 0.5f;

        gh->px += dir_dx[gh->tunnel_dir] * step;

        int map_px_width = g->grid_w * TILE_SIZE;
        if (gh->px < 0) gh->px += map_px_width;
        else if (gh->px >= map_px_width) gh->px -= map_px_width;

        int gx = (int)(gh->px / TILE_SIZE);
        int gy = (int)(gh->py / TILE_SIZE);

        gh->body[0].x = gx;
        gh->body[0].y = gy;

        if (g->terrain[gy][gx] != FRESS_TUNNEL)
        {
            gh->tunnel_travel = false;
            gh->path.length = 0;
        }

        return;
    }

    if (!gh->body || gh->len <= 0) return;
    if (gh->mode == BOSSMODE_IM_BUNKER) return;

    if (gh->mode == BOSSMODE_VERWUNDBAR)
    {
        feind_move_vulnerable(g, gh, dt);
        return;
    }

    // ⭐ STEP 1: compute tile BEFORE ensure_path overwrites it
    int gx = (int)(gh->px / TILE_SIZE);
    int gy = (int)(gh->py / TILE_SIZE);

    // ⭐ STEP 2: BLITZKRIEG arrival check BEFORE ensure_path
    if (gh->mode == BOSSMODE_BLITZKRIEG)
    {
        Vec2i tgt = get_stürmen_target(g, gh->id);

        if (gx == tgt.x && gy == tgt.y)
        {
            switch_feind_mode(gh, BOSSMODE_JAGDT);
            return;
        }
    }

    // ⭐ STEP 3: NOW compute path
    feind_ensure_path(g, gh);

    // ⭐ STEP 4: follow path if any
    if (gh->path.length == 0 || gh->path.index >= gh->path.length)
        return;

    float speed = feind_get_effective_speed(g, gh);
    feind_follow_path(g, gh, speed, dt);
}

static void release_next_unreleased_boss(WurmGame* g) {

    for (int i = 0; i < g->boss_count; i++)
    {
        BossWurm* gh = &g->bosses[i];

        if (gh->mode == BOSSMODE_IM_BUNKER)
        {
            // same release logic you already have
            gh->mode = (g->mode_index % 2 == 0)
            ? BOSSMODE_BLITZKRIEG
            : BOSSMODE_JAGDT;

            gh->body[0].x = g->bunker_x;
            gh->body[0].y = g->bunker_y - 1;

            gh->px = gh->body[0].x * TILE_SIZE + TILE_SIZE * 0.5f;
            gh->py = gh->body[0].y * TILE_SIZE + TILE_SIZE * 0.5f;

            gh->dir = WURM_DIR_LEFT;
            gh->bunker_bounce_timer = 0.0f;
            return;
        }
    }
}

static void feind_bunker_logic(WurmGame* g, BossWurm* gh, float dt) {

    gh->bunker_bounce_timer += dt;

    // 1) DEFINE PARKING SPOTS (relative layout)
    // Layout (relative to bunker top-left):
    //
    // Row 1:  [V8] [V10] [R6]
    // Row 2:  [V6] [R4]  [R3]
    //
    static const Vec2i bunker_wait_spots[BOSS_COUNT] = {
        { 4, 0 }, // V10
        { 3, 0 }, // V8
        { 5, 0 }, // R6
        { 3, 1 }, // V6
        { 4, 1 }, // R4
        { 5, 1 }  // R3
    };

    // Compute bunker top-left corner
    int bunker_left = g->gate_left_x - 3;
    int bunker_top  = g->gate_y + 1;

    // Convert relative parking spot → world tile
    int target_x = bunker_left + bunker_wait_spots[gh->id].x;
    int target_y = bunker_top  + bunker_wait_spots[gh->id].y;

    // 2) MOVE TOWARD PARKING SPOT (tile-based)
    int gx = gh->body[0].x;
    int gy = gh->body[0].y;

    int dx = (target_x > gx) - (target_x < gx);
    int dy = (target_y > gy) - (target_y < gy);

    // Try horizontal movement first
    if (dx != 0 && !is_wall_for_feind(gh, g, gx + dx, gy))
    {
        gh->body[0].x += dx;
    }
    // Otherwise try vertical
    else if (dy != 0 && !is_wall_for_feind(gh, g, gx, gy + dy))
    {
        gh->body[0].y += dy;
    }

    // Update pixel position
    gh->px = gh->body[0].x * TILE_SIZE + TILE_SIZE * 0.5f;
    gh->py = gh->body[0].y * TILE_SIZE + TILE_SIZE * 0.5f;

    // 3) ADD BOUNCE EFFECT (visual only)
    float offset = sinf(gh->bunker_bounce_timer * 9.0f) * 4.0f;
    gh->py += offset;

    // 4) RELEASE LOGIC
    static const int release_sprit[BOSS_COUNT] = {
        0,   // 👾 V10_Boss
        0,   // 👾 V8_Boss
        32,  // 👾 R6_Boss
        64,  // 👾 V6_Boss
        80,  // 👾 R4_Boss
        96   // 👾 R3_Boss
    };

    if (g->gasoline_eaten >= release_sprit[gh->id])
    {
        // Determine normal mode
        BossMode normal_mode =
        (g->vulnerable_timer > 0.0f)
        ? BOSSMODE_VERWUNDBAR
        : ((g->mode_index % 2 == 0)
        ? BOSSMODE_BLITZKRIEG
        : BOSSMODE_JAGDT);

        gh->mode = normal_mode;

        // Move feind to exit tile
        gh->body[0].x = g->bunker_x;
        gh->body[0].y = g->bunker_y - 1;

        gh->px = gh->body[0].x * TILE_SIZE + TILE_SIZE * 0.5f;
        gh->py = gh->body[0].y * TILE_SIZE + TILE_SIZE * 0.5f;

        gh->dir = WURM_DIR_LEFT;
        gh->bunker_bounce_timer = 0.0f;
    }
}

static void handle_fresser_death(WurmGame* g) {

    g->fress_lives--;

    if (g->fress_lives <= 0)
    {
        // Trigger FRESSER death animation
        g->fress_state  = FRESS_STATE_DEATH_FREEZE;
        g->state_timer = DEATH_FREEZE_TIME;
        // trigger global game over after freeze
        g->game_over = true;

        return;
    }

    // Normal life loss → play death animation
    g->fress_state  = FRESS_STATE_DEATH_FREEZE;
    g->state_timer = DEATH_FREEZE_TIME;
}

static void check_collisions(WurmGame* g) {
    int px = g->wurm[0].x;
    int py = g->wurm[0].y;

    for (int i = 0; i < g->boss_count; i++)
    {
        BossWurm* gh = &g->bosses[i];

        int gx = gh->body[0].x;
        int gy = gh->body[0].y;

        // No collision
        if (px != gx || py != gy)
            continue;

        // FRESSER eats vulnerable feind
        if (gh->mode == BOSSMODE_VERWUNDBAR)
        {
            int points = 100 << g->feinde_besiegt_this_power;
            if (points > 1000) points = 1000;

            g->score += points;
            g->feinde_besiegt_this_power++;

            if (!g->training_mode)
                play_sound_on_channel("hit", -1);

            // Switch feind to  mode
            gh->mode = BOSSMODE_BESIEGT;

            // short HITSTOP FREEZE
            g->feind_eat_freeze_timer = 0.2f;

            continue;
        }

        // Feind kills FRESSER
        if (gh->mode != BOSSMODE_BESIEGT)
        {
            if (!g->training_mode) {
                play_sound_on_channel("kraken_roar", -1);
                play_sound_on_channel("defeat_1", -1);
            }

            handle_fresser_death(g);
            return;
        }
    }
}

static void check_fruit_collision(WurmGame* g) {
    if (!g->fruit_active)
        return;

    int px = g->wurm[0].x;
    int py = g->wurm[0].y;

    if (px == g->fruit_x && py == g->fruit_y)
    {
        g->score += g->fruit_score;
        g->fruit_active = false;

        if (!g->training_mode)
            play_sound_on_channel("heal", -1);
    }
}

static void update_fruit(WurmGame* g, float dt) {
    // Fruit not active yet → check spawn conditions
    if (!g->fruit_active)
    {
        if (g->gasoline_eaten == 64 || g->gasoline_eaten == 160)
        {
            const LevelParams* lp = get_level_params(g->fress_level);

            g->fruit_active = true;
            g->fruit_timer  = 12.0f;

            g->fruit_x = FRUIT_START_X;
            g->fruit_y = FRUIT_START_Y;

            g->fruit_type  = lp->fruit_type;
            g->fruit_score = lp->fruit_score;
        }
        return;
    }

    // Fruit is active → countdown
    g->fruit_timer -= dt;

    if (g->fruit_timer <= 0.0f)
        g->fruit_active = false;
}

// BLITZKRIEG → JAGDT (cycle)
static const float mode_times[8] = { 7.0f, 20.0f, 6.0f, 25.0f, 5.0f, 30.0f, 4.0f, 35.0f };

static void update_mode_timers(WurmGame* g, float dt) {
    // Do not switch modes while vulnerable mode is active
    if (g->vulnerable_timer > 0.0f)
        return;

    g->mode_timer -= dt;

    if (g->mode_timer <= 0.0f)
    {
        g->mode_index++;

        // loop back to start
        if (g->mode_index >= 8)
            g->mode_index = 0;

        BossMode new_mode =
        (g->mode_index % 2 == 0)
        ? BOSSMODE_BLITZKRIEG
        : BOSSMODE_JAGDT;

        // Apply mode change to all feinde
        for (int i = 0; i < g->boss_count; i++)
        {
            BossWurm* gh = &g->bosses[i];

            if (gh->mode == BOSSMODE_BLITZKRIEG ||
                gh->mode == BOSSMODE_JAGDT)
            {
                switch_feind_mode(gh, new_mode);
            }
        }

        g->mode_timer = mode_times[g->mode_index];
    }
}

static void update_vulnerable_timer(WurmGame* g, float dt) {

    if (g->vulnerable_timer <= 0.0f) return;

    g->vulnerable_timer -= dt;

    if (g->vulnerable_timer <= VULNERABLE_FLASH_START) {

        g->vulnerable_flashing = true;

    }

    if (g->vulnerable_timer <= 0.0f) {

        g->vulnerable_timer = 0.0f;
        g->vulnerable_flashing = false;

        BossMode normal_mode =

        (g->mode_index % 2 == 0) ? BOSSMODE_BLITZKRIEG : BOSSMODE_JAGDT;

        for (int i = 0; i < BOSS_COUNT; i++) {

            BossWurm* gh = &g->bosses[i];

            if (gh->mode == BOSSMODE_VERWUNDBAR) {

                switch_feind_mode(gh, normal_mode);
            }
        }
    }
}

static void update_rage(WurmGame* g) {

    const LevelParams* lp = get_level_params(g->fress_level);
    BossWurm* v10 = &g->bosses[V10_ENGINE];

    bool old_rage1 = v10->rage1;
    bool old_rage2 = v10->rage2;

    v10->rage1 = false;
    v10->rage2 = false;

    if (g->gasoline_remaining <= lp->rage2_sprit)
        v10->rage2 = true;
    else if (g->gasoline_remaining <= lp->rage1_sprit)
        v10->rage1 = true;

    // Rage changed?
    if (old_rage1 != v10->rage1 || old_rage2 != v10->rage2)
    {
        // Force V10 to recompute path immediately
        v10->last_target = (Vec2i){ -999, -999 };
        v10->path.length = 0;

        // R3 slowdown depends on V10 rage → force R3 update too
        BossWurm* r3 = &g->bosses[R3_ENGINE];
        r3->last_target = (Vec2i){ -999, -999 };
        r3->path.length = 0;
    }
}

static void count_gasoline_and_akkumulators(WurmGame* g) {

    g->gasoline_remaining = 0;
    g->akkumulatoren_remaining = 0;

    for (int y = 0; y < g->grid_h; y++)
    {
        for (int x = 0; x < g->grid_w; x++)
        {
            WurmTerrain t = g->terrain[y][x];

            if (t == FRESS_SPRIT)
                g->gasoline_remaining++;

            if (t == FRESS_AKKUMULATOR)
                g->akkumulatoren_remaining++;
        }
    }
}

static WurmDirection fresser_random_spawn_dir(WurmGame* g) {

    WurmDirection dirs[4] = {
        WURM_DIR_UP,
        WURM_DIR_DOWN,
        WURM_DIR_LEFT,
        WURM_DIR_RIGHT
    };

    WurmDirection safe[4];
    int count = 0;

    int px = FRESS_START_X;
    int py = FRESS_START_Y;

    for (int i = 0; i < 4; i++)
    {
        WurmDirection d = dirs[i];
        if (can_move_fresser(g, px, py, d))
            safe[count++] = d;
    }

    if (count == 0)
        return WURM_DIR_LEFT; // fallback

    int r = rand() % count;
    return safe[r];
}

static void reset_positions(WurmGame* g) {

    const LevelParams* lp = get_level_params(g->fress_level);

    WurmStageType type = wurm_stage_get_type(g->stage);

    // FRESSER (player)
    if (type == WURM_STAGE_TYPE_FRESSA)
    {
        // Head only
        if (g->wurm_len < 1)
            g->wurm_len = 1;

        g->wurm[0].x = FRESS_START_X;
        g->wurm[0].y = FRESS_START_Y;

        g->fress_px = g->wurm[0].x * TILE_SIZE + TILE_SIZE * 0.5f;
        g->fress_py = g->wurm[0].y * TILE_SIZE + TILE_SIZE * 0.5f;

        // 🎲 Random initial direction for Fresser AI
        if (g->ai_mode != WURM_AI_OFF)
        {
            WurmDirection rnd = fresser_random_spawn_dir(g);
            g->dir        = rnd;
            g->queued_dir = rnd;
        }
        else
        {
            // Human-controlled default
            g->dir        = WURM_DIR_LEFT;
            g->queued_dir = WURM_DIR_NONE;
        }

        g->fress_speed  = lp->fress_speed;
        g->gasoline_eaten = 0;
        g->feinde_besiegt_this_power = 0;
        g->forced_release_timer = 0.0f;

        g->fress_move_cooldown = false;
        g->feind_eat_freeze_timer    = 0.0f;

        // Boss Würmer
        for (int i = 0; i < g->boss_count; i++)
        {
            BossWurm* gh = &g->bosses[i];

            gh->id     = (BossID)i;
            gh->speed  = lp->feind_speed;
            gh->rage1 = false;
            gh->rage2 = false;

            if (i == V10_ENGINE)
            {
                gh->mode      = BOSSMODE_BLITZKRIEG;
                gh->body[0].x = g->bunker_x;
                gh->body[0].y = g->bunker_y - 1;
            }
            else
            {
                gh->mode      = BOSSMODE_IM_BUNKER;
                gh->body[0].x = g->bunker_x;
                gh->body[0].y = g->bunker_y;
            }

            gh->px = gh->body[0].x * TILE_SIZE + TILE_SIZE * 0.5f;
            gh->py = gh->body[0].y * TILE_SIZE + TILE_SIZE * 0.5f;

            gh->dir = WURM_DIR_LEFT;
            gh->bunker_bounce_timer = 0.0f;

            // ⭐ REQUIRED: FULL PATH RESET
            gh->path.length = 0;
            gh->path.index  = 0;
            gh->last_target = (Vec2i){ -999, -999 };
            gh->last_mode   = gh->mode;
            gh->tunnel_travel = false;
            gh->tunnel_dir = WURM_DIR_LEFT;
        }

        g->level_complete = false;

        // MODE SYSTEM
        g->mode_index = 0;
        g->mode_timer = mode_times[0];

        g->vulnerable_timer    = 0.0f;
        g->vulnerable_flashing = false;

        // FRUIT + LEVEL STATE
        g->fruit_active = false;
        g->fruit_timer  = 0.0f;
        g->fruit_x      = -1;
        g->fruit_y      = -1;
        g->fruit_score  = 0;

        // Fresser AI Agent
        g->fress_last_ai_dir = WURM_DIR_NONE;
        g->fress_ai_cooldown = 0.0f;
        g->fress_ai_just_respawned = true;

        return;
    }
}

// 🕶️ Simple Fresser Agent 🕴️ TODO cannot solve the maze...yet...
static float fresser_feind_danger(WurmGame* g, int nx, int ny) {

    float danger = 0.0f;

    for (int i = 0; i < g->boss_count; i++)
    {
        BossWurm* gh = &g->bosses[i];

        // Ignore besiegte Feinde (harmless)
        if (gh->mode == BOSSMODE_BESIEGT)
            continue;

        int gx = gh->body[0].x;
        int gy = gh->body[0].y;

        int dx = abs(gx - nx);
        int dy = abs(gy - ny);
        int dist = dx + dy; // Manhattan distance

        if (dist <= 4) // Only care about nearby feinde
        {
            // Danger increases sharply when close
            danger += (float)(5 - dist) * 50.0f;
        }
    }

    return danger;
}

// Improved: forward preference + turn scoring + stickiness
static WurmDirection fresser_ai_choose_dir(WurmGame* g) {

    int px = g->wurm[0].x;
    int py = g->wurm[0].y;

    WurmDirection forward = g->dir;
    WurmDirection opp = fress_opposite[g->dir];

    float forward_score = 1e9f;

    // 1) Evaluate FORWARD direction
    if (can_move_fresser(g, px, py, forward))
    {
        int nx = px + dir_dx[forward];
        int ny = py + dir_dy[forward];

        if (nx < 0) nx = g->grid_w - 1;
        else if (nx >= g->grid_w) nx = 0;

        float gas_score = 1e9f;

        for (int y = 0; y < g->grid_h; y++)
        {
            for (int x = 0; x < g->grid_w; x++)
            {
                if (g->terrain[y][x] == FRESS_SPRIT ||
                    g->terrain[y][x] == FRESS_AKKUMULATOR)
                {
                    float dx = (float)(x - nx);
                    float dy = (float)(y - ny);
                    float dist = dx*dx + dy*dy;

                    if (dist < gas_score)
                        gas_score = dist;
                }
            }
        }

        float danger = fresser_feind_danger(g, nx, ny);
        forward_score = gas_score + danger;
    }

    // 2) Evaluate TURN directions
    WurmDirection best_turn = WURM_DIR_NONE;
    float best_turn_score = 1e9f;

    for (WurmDirection d = WURM_DIR_UP; d <= WURM_DIR_LEFT; d++)
    {
        if (d == forward || d == opp)
            continue;

        if (!can_move_fresser(g, px, py, d))
            continue;

        int nx = px + dir_dx[d];
        int ny = py + dir_dy[d];

        if (nx < 0) nx = g->grid_w - 1;
        else if (nx >= g->grid_w) nx = 0;

        float gas_score = 1e9f;

        for (int y = 0; y < g->grid_h; y++)
        {
            for (int x = 0; x < g->grid_w; x++)
            {
                if (g->terrain[y][x] == FRESS_SPRIT ||
                    g->terrain[y][x] == FRESS_AKKUMULATOR)
                {
                    float dx = (float)(x - nx);
                    float dy = (float)(y - ny);
                    float dist = dx*dx + dy*dy;

                    if (dist < gas_score)
                        gas_score = dist;
                }
            }
        }

        float danger = fresser_feind_danger(g, nx, ny);
        float total_score = gas_score + danger;

        if (total_score < best_turn_score)
        {
            best_turn_score = total_score;
            best_turn = d;
        }
    }

    // 3) Prefer FORWARD if not worse
    if (can_move_fresser(g, px, py, forward) &&
        forward_score <= best_turn_score)
    {
        return forward;
    }

    // 4) Stickiness: prefer last direction if similar
    if (best_turn != WURM_DIR_NONE)
    {
        WurmDirection last = g->fress_last_ai_dir;

        if (last != WURM_DIR_NONE &&
            last != opp &&
            can_move_fresser(g, px, py, last))
        {
            // Compute score of last direction
            int lx = px + dir_dx[last];
            int ly = py + dir_dy[last];

            if (lx < 0) lx = g->grid_w - 1;
            else if (lx >= g->grid_w) lx = 0;

            float gas_score = 1e9f;

            for (int y = 0; y < g->grid_h; y++)
            {
                for (int x = 0; x < g->grid_w; x++)
                {
                    if (g->terrain[y][x] == FRESS_SPRIT ||
                        g->terrain[y][x] == FRESS_AKKUMULATOR)
                    {
                        float dx = (float)(x - lx);
                        float dy = (float)(y - ly);
                        float dist = dx*dx + dy*dy;

                        if (dist < gas_score)
                            gas_score = dist;
                    }
                }
            }

            float danger = fresser_feind_danger(g, lx, ly);
            float last_score = gas_score + danger;

            if (fabsf(last_score - best_turn_score) < 4.0f)
                return last;
        }

        return best_turn;
    }

    // 5) Fallback
    for (WurmDirection d = WURM_DIR_UP; d <= WURM_DIR_LEFT; d++)
    {
        if (d != opp && can_move_fresser(g, px, py, d))
            return d;
    }

    return WURM_DIR_NONE;
}

static void fresser_ai_update(WurmGame* g, float dt) {

    // Only active when "normal" AI is enabled + stage is Fresser
    if (g->ai_mode == WURM_AI_OFF)
        return;

    if (wurm_stage_get_type(g->stage) != WURM_STAGE_TYPE_FRESSA)
        return;

    // 0) Prevent AI from running immediately after respawn
    //    (fixes LEFT/RIGHT oscillation after death)
    if (g->fress_ai_just_respawned)
    {
        // Wait until Fresser has moved off the spawn tile
        if (g->wurm[0].x == FRESS_START_X &&
            g->wurm[0].y == FRESS_START_Y)
        {
            return; // Do NOT run AI yet
        }

        // Fresser has moved → AI can activate
        g->fress_ai_just_respawned = false;
    }

    // 1) Cooldown
    if (g->fress_ai_cooldown > 0.0f)
    {
        g->fress_ai_cooldown -= dt;
        if (g->fress_ai_cooldown < 0.0f)
            g->fress_ai_cooldown = 0.0f;
    }

    // 2) Tile center check
    int tx = g->wurm[0].x;
    int ty = g->wurm[0].y;

    float cx = (tx + 0.5f) * TILE_SIZE;
    float cy = (ty + 0.5f) * TILE_SIZE;

    bool at_center =
    fabsf(g->fress_px - cx) < 0.5f &&
    fabsf(g->fress_py - cy) < 0.5f;

    if (!at_center)
        return;

    if (g->fress_ai_cooldown > 0.0f)
        return;

    // 3) Choose direction
    WurmDirection ai_dir = fresser_ai_choose_dir(g);
    if (ai_dir != WURM_DIR_NONE)
    {
        g->queued_dir = ai_dir;
        g->fress_last_ai_dir = ai_dir;   // stickiness
        g->fress_ai_cooldown = 0.25f;    // 250 ms
    }
}

void update_fresser_mode(WurmGame* g, float dt) {

    // -2. 🧊 GLOBAL HITSTOP: freeze everything except besiegte feind eyes
    if (g->feind_eat_freeze_timer > 0.0f)
    {
        g->feind_eat_freeze_timer -= dt;
        if (g->feind_eat_freeze_timer < 0.0f)
            g->feind_eat_freeze_timer = 0.0f;

        // During freeze, feinde in BESIEGT MODE still move
        for (int i = 0; i < g->boss_count; i++)
        {
            BossWurm* gh = &g->bosses[i];
            if (gh->mode == BOSSMODE_BESIEGT)
                feind_move(g, gh, dt);
        }

        return; // everything else is frozen
    }

    // 0. HACK; Boost logic for FRESSER
    update_player_boost(g, dt);
    update_engine_sound(g);

    // 1. Handle FRESSER state machine
    switch (g->fress_state)
    {
        case FRESS_STATE_GAME_OVER:
            return;

        case FRESS_STATE_DEATH_FREEZE:
            g->state_timer -= dt;
            if (g->state_timer <= 0.0f)
            {
                g->fress_state = FRESS_STATE_RESPAWN_WAIT;
                g->state_timer = RESPAWN_DELAY_TIME;
            }
            return;

        case FRESS_STATE_RESPAWN_WAIT:
            g->state_timer -= dt;
            if (g->state_timer <= 0.0f)
            {
                reset_positions(g);
                g->fress_state = FRESS_STATE_PLAYING;
            }
            return;

        case FRESS_STATE_LEVEL_COMPLETE_FREEZE:

            if (wurm_stage_get_type(g->stage) == WURM_STAGE_TYPE_FRESSA)
            {
                if (g->fress_level < FRESS_LEVEL_4)
                    g->fress_level++;
            }

            g->state_timer -= dt;
            if (g->state_timer <= 0.0f)
            {
                wurm_advance_stage(g); // NOTE: has its "own version of victory freeze!"
            }
            return;

        case FRESS_STATE_PLAYING:
            // 🕴️ SIMPLE FRESSER AI
            fresser_ai_update(g, dt);

        default:
            break;
    }

    // 2. Update FRESSER systems
    update_mode_timers(g, dt);
    update_vulnerable_timer(g, dt);
    update_fresser(g, dt);

    // 2.5 Forced boss release timer
    g->forced_release_timer += dt;

    if (g->forced_release_timer >= FRESSER_FORCED_RELEASE_TIME)
    {
        release_next_unreleased_boss(g);
        g->forced_release_timer = 0.0f;
    }

    // 3. Update feinde
    for (int i = 0; i < g->boss_count; i++)
    {
        BossWurm* gh = &g->bosses[i];

        switch (gh->mode)
        {
            case BOSSMODE_IM_BUNKER:
                feind_bunker_logic(g, gh, dt);
                break;

            case BOSSMODE_BESIEGT:
            case BOSSMODE_VERWUNDBAR:
            case BOSSMODE_BLITZKRIEG:
            case BOSSMODE_JAGDT:
                feind_move(g, gh, dt);
                break;
        }

        // Feind returns to house after being besiegt
        if (gh->mode == BOSSMODE_BESIEGT &&
            gh->body[0].x == g->bunker_x &&
            gh->body[0].y == g->bunker_y)
        {
            gh->mode = BOSSMODE_IM_BUNKER;

            gh->px = g->bunker_x * TILE_SIZE + TILE_SIZE * 0.5f;
            gh->py = g->bunker_y * TILE_SIZE + TILE_SIZE * 0.5f;

            gh->bunker_bounce_timer = 0.0f;
        }
    }

    // 4. Collisions + fruit + Rage
    check_collisions(g);
    check_fruit_collision(g);
    update_fruit(g, dt);
    update_rage(g);

    // 5. Level complete?
    if (g->level_complete && g->fress_state == FRESS_STATE_PLAYING)
    {
        g->fress_state = FRESS_STATE_LEVEL_COMPLETE_FREEZE;
        g->state_timer = LEVEL_FREEZE_TIME;

        if (!g->training_mode)
            play_sound_on_channel("victory_1", -1);
    }
}

static void fresser_init_feinde(WurmGame* g) {

    g->boss_count = MAX_WURM_BOSSES;

    for (int i = 0; i < g->boss_count; ++i)
    {
        BossWurm* gh = &g->bosses[i];

        // Free old body if it exists
        if (gh->body) {
            free(gh->body);
            gh->body = NULL;
        }

        memset(gh, 0, sizeof(*gh));

        gh->capacity = 1;
        gh->body = (WurmCell*)malloc(sizeof(WurmCell) * gh->capacity);
        gh->len = 1;

        gh->alive = true;
        gh->panic_mode = false;
        gh->panic_timer = 0.0f;

        // Assign feind ID
        switch (i) {
            case 0: gh->id = V10_ENGINE; break;
            case 1: gh->id = V8_ENGINE;  break;
            case 2: gh->id = R6_ENGINE;  break;
            case 3: gh->id = V6_ENGINE;  break;
            case 4: gh->id = R4_ENGINE;  break;
            case 5: gh->id = R3_ENGINE;  break;
        }

        gh->mode = BOSSMODE_IM_BUNKER;
        gh->dir  = WURM_DIR_LEFT;
        gh->queued_dir = gh->dir;

        gh->px = g->bunker_x * TILE_SIZE + TILE_SIZE * 0.5f;
        gh->py = g->bunker_y * TILE_SIZE + TILE_SIZE * 0.5f;

        gh->body[0].x = g->bunker_x;
        gh->body[0].y = g->bunker_y;

        gh->rage1 = false;
        gh->rage2 = false;
        gh->bunker_bounce_timer = 0.0f;

        // Pathfinding stuff
        gh->last_mode   = -1;          // or BOSSMODE_BLITZKRIEG, doesn't matter
        gh->last_target = (Vec2i){-999, -999};
        gh->tunnel_travel = false;
        gh->tunnel_dir = WURM_DIR_LEFT;

        // inside fresser_init_feinde, after assigning gh->id
        switch (gh->id) {
            case V10_ENGINE: gh->color = (SDL_Color){255,   0,   0, 255}; break; // red
            case V8_ENGINE:  gh->color = (SDL_Color){255, 184, 255, 255}; break; // pink
            case R6_ENGINE:  gh->color = (SDL_Color){  0, 255, 255, 255}; break; // cyan
            case V6_ENGINE:  gh->color = (SDL_Color){255, 184,  82, 255}; break; // orange
            case R4_ENGINE:  gh->color = (SDL_Color){  0,  64, 255, 255}; break; // blue
            case R3_ENGINE:  gh->color = (SDL_Color){255, 255,   0, 255}; break; // yellow
            case BOSS_COUNT: break;
            }
    }
}

void fresser_init_game(WurmGame* g, uint32_t seed) {

    // Clear all FRESSER related fields
    g->stürmen_ready = false;

    for (int i = 0; i < BOSS_COUNT; i++)
        g->stürmen_targets[i] = (Vec2i){ -1, -1 };

    g->fress_lives             = 3;
    g->fress_bonus_life_awarded = false;

    g->gasoline_eaten            = 0;
    g->feinde_besiegt_this_power = 0;
    g->forced_release_timer      = 0.0f;

    g->mode_index            = 0;
    g->mode_timer            = mode_times[0];

    g->vulnerable_total      = 0.0f;
    g->vulnerable_timer      = 0.0f;
    g->vulnerable_flashing   = false;

    g->fruit_active          = false;
    g->fruit_timer           = 0.0f;
    g->fruit_x               = -1;
    g->fruit_y               = -1;

    g->level_complete        = false;
    g->state_timer           = 0.0f;

    // FRESSER state machine
    g->fress_state             = FRESS_STATE_PLAYING;

    // RNG
    g->rng_state = seed ? seed : 0x12345678u;

    // Load FRESSER map into terrain[][]
    const WurmTerrain* maze = wurm_get_maze_for_stage(g->stage);
    fresser_load_terrain(g, maze, g->grid_w, g->grid_h);

    fresser_find_gate(g);

    compute_stürmen_targets(g); // ← this sets stürmen_ready = true

    // 👾 initialize feinde (allocate body, set mode/id/pos)
    fresser_init_feinde(g);

    // Count sprit + akkumulatoren
    count_gasoline_and_akkumulators(g);

    // Reset FRESSER + feind positions
    reset_positions(g);

    // Score reset (FRESSER mode uses g->score)

    g->score = 0;

}

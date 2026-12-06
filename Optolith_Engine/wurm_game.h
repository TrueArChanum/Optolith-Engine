
// wurm_game.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef WURM_GAME_H
#define WURM_GAME_H

#include "GameStateManager.h"
#include "neat.h"
#include "wurm_game_map.h"

#define MAX_WURM_BOSSES 6

enum {
    NUM_FOOD               = 8,
    CALORIES_PER_GROWTH    = 80,
    LOOSE_CALORIES_POISON  = 100,

    STAGE00_VICTORY_SCORE  = 1000,   // basically the size of the bar
    STAGE00_MAX_FOOD       = 3,
                                    // add points in KRIEG for killing bosses.
    STAGE02_VICTORY_SCORE  = 500,   // multiplier for stronger bosses; x2, x3
    STAGE02_MAX_FOOD       = 3,

    GENOME_EVALUATION_STEPS = 2000
};

#define BASE_PLAYER_STEP_TIME 0.12f
#define BASE_BOSS_STEP_TIME   0.12f
#define BOOST_FACTOR           0.5f

// WURM_AI_RESTORATION stuff
#define AI_MAX_W 64        // 256 -> Linux = fine, but Windows = stack overflow
#define AI_MAX_H 64
#define AI_MAX_N (AI_MAX_W * AI_MAX_H)

// NOTE: Grids above ~256x256 risk stack overflow and pathological CPU usage.
_Static_assert(AI_MAX_W <= 256, "Grid width too large for AI");
_Static_assert(AI_MAX_H <= 256, "Grid height too large for AI");

extern GameStateManager* wurm_gsm;

// BASIC GRID TYPES
typedef struct {
    int width;
    int height;
    uint8_t occupied[AI_MAX_N];   // 1 = blocked
} AIGrid;

typedef enum {
    SYM_CHERRY, SYM_CHERRY_2, SYM_CHERRY_3,
    SYM_LEMON, SYM_ORANGE, SYM_PLUM,
    SYM_BATTERY, SYM_FUELCAN
} Food;

static const int payout_table[NUM_FOOD] = {
    10,  // SYM_CHERRY
    20,  // SYM_CHERRY_2
    30,  // SYM_CHERRY_3
    40,  // SYM_LEMON
    50,  // SYM_ORANGE
    60,  // SYM_PLUM
    80,  // SYM_BATTERY
    100  // SYM_FUELCAN (Leaded gasoline)
};

typedef struct WurmGame WurmGame;

typedef struct {
    int x;
    int y;
} WurmCell;

typedef struct {
    WurmCell cell;
    Food type;
    bool poisoned;
    bool active;
} Stage00Food;

typedef enum {
    WURM_DIR_UP = 0,
    WURM_DIR_RIGHT,
    WURM_DIR_DOWN,
    WURM_DIR_LEFT,
    WURM_DIR_NONE = 4
} WurmDirection;

typedef struct {
    int grid_width;          // e.g. 20
    int grid_height;         // e.g. 14
    float step_time;         // e.g. 0.12f
    int initial_length;      // >= 2
    unsigned int rng_seed;   // 0 = time-based
} WurmGameConfig;

// (optional) simple high-level state...
typedef enum {
    WURM_STATE_TITLE = 0,
    WURM_STATE_PLAY,
    WURM_STATE_GAME_OVER
} WurmScreenState;

typedef enum {
    WURM_AI_OFF = 0,
    WURM_AI_GREEDY,
    WURM_AI_PATH,
    WURM_AI_RESTORATION,
    WURM_AI_NEAT
} WurmAIType;

typedef enum {
    PW_NONE,
    PW_GREEN,
    PW_BLUE,
    PW_RED
} PasswordReward;

typedef struct KriegEvent {
    bool active;
    int eater_boss_index;   // -1 = player, 0..boss_count-1 = boss
    WurmCell eater;
    WurmCell target;
    int type;               // 0 = lightning, 1 = lazer
    float timer;            // to spawn a Powerup
} KriegEvent;

typedef struct {
    bool active;
    int x, y;
    int type;
} KriegPowerup;

// Wurm AI
// HAMILTONIAN CYCLE
void build_cycle(int width, int height, int out_cycle[AI_MAX_N]);
void build_index(int cell_count, const int cycle[AI_MAX_N], int out_index[AI_MAX_N]);

// HAMILTONIAN CYCLE RESTORATION
int restore_cycle(int *cycle,
                  int n,
                  int head,
                  int out[AI_MAX_N],
                  int w);

WurmStageType wurm_stage_get_type(WurmStage s);
SDL_Color wurm_get_maze_wall_color(WurmStage stage);

void wurm_game_ai_update_greedy(WurmGame* g);
void wurm_game_ai_update_path(WurmGame* g);
void wurm_game_ai_update_restoration(WurmGame* g);
void wurm_game_ai_update_neat(WurmGame* g);

// Creation / destruction
WurmGame* wurm_game_create(const WurmGameConfig* config);
void       wurm_game_destroy(WurmGame* game);
void       wurm_game_reset(WurmGame* game);

// Per-frame update
void wurm_game_update(WurmGame* game, float dt_seconds);

// Direction input
void wurm_game_turn_up(WurmGame* game);
void wurm_game_turn_down(WurmGame* game);
void wurm_game_turn_left(WurmGame* game);
void wurm_game_turn_right(WurmGame* game);

// Queries
bool           wurm_game_is_game_over(const WurmGame* game);
bool           wurm_game_is_victory(const WurmGame* game);
int            wurm_game_get_score(const WurmGame* game);
int            wurm_game_get_wurm_length(const WurmGame* game);
WurmDirection  wurm_game_get_direction(const WurmGame* game);

const WurmCell* wurm_game_get_wurm_cells(const WurmGame* game, int* out_count);
WurmCell        wurm_game_get_food_cell(const WurmGame* game);

// Returns the current head position
void wurm_game_get_head_position(const WurmGame* game, int* out_x, int* out_y);

// getter
Food wurm_game_get_food_type(const WurmGame* game);
int  wurm_game_get_death_segment_index(const WurmGame* game);
void wurm_game_clear_death_segment_index(WurmGame* game);
void wurm_game_set_death_segment_index(WurmGame* game, int idx);

bool wurm_game_is_fruit_active(const WurmGame* g);
int wurm_game_get_fruit_x(const WurmGame* g);
int wurm_game_get_fruit_y(const WurmGame* g);
Food wurm_game_get_fruit_type(const WurmGame* g);
float wurm_game_get_stage00_timer(const WurmGame* g);
bool wurm_game_is_victory_freeze(const WurmGame* g);
const char* wurm_game_get_victory_message(const WurmGame* g);

// Panic / death state queries
bool  wurm_game_is_in_panic(const WurmGame* game);
float wurm_game_get_panic_timer(const WurmGame* game);
bool  wurm_game_is_in_death_anim(const WurmGame* game);
float wurm_game_get_death_timer(const WurmGame* game);

WurmStage wurm_game_get_stage(const WurmGame* g);
WurmTerrain wurm_game_get_terrain(const WurmGame* g, int x, int y);
int wurm_game_get_food_at(const WurmGame* g, int x, int y);
int wurm_game_get_remaining_food(const WurmGame* g);
void wurm_game_set_ai_mode(WurmGame* game, WurmAIType mode);
WurmAIType wurm_game_get_ai_mode(const WurmGame* game);

int  wurm_game_get_stage00_food_count(const WurmGame* g);
bool wurm_game_get_stage00_food(const WurmGame* g,
                                 int index,
                                 WurmCell* out_cell,
                                 Food* out_type,
                                 bool* out_poisoned);
bool wurm_game_is_training(const WurmGame* g);

RNG* wurm_get_rng(WurmGame* g);

PasswordReward wurm_game_get_last_reward(const WurmGame* g);
void wurm_game_clear_last_reward(WurmGame* g);

void wurm_game_set_stage(WurmGame* g, WurmStage stage);

void init_neat_for_wurm(void);
float neat_evaluate_genome(NEATGenome* genome);

GameStateManager* get_wurm_gsm(void);

float wurm_game_get_step_time(const WurmGame* g);
bool wurm_game_is_boosting(const WurmGame* g);

int wurm_game_get_grid_w(const WurmGame* g);
int wurm_game_get_grid_h(const WurmGame* g);

int wurm_game_get_stage_message_line_count(const WurmGame* g);
const char* wurm_game_get_stage_message_line(const WurmGame* g, int index);

// Boss getter
void wurm_boss_ai_update_restoration(WurmGame* g, int b_index);
int wurm_game_get_boss_score(const WurmGame* g, int b);
bool wurm_game_is_boss_alive(const WurmGame* g, int b);
int wurm_game_get_boss_target_score(const WurmGame* g);
float wurm_game_get_boss_step_time(const WurmGame* g, int b);
float wurm_game_get_boss_panic_timer(const WurmGame* g, int b);
void wurm_game_set_boss_explode_index(WurmGame* g, int b, int idx);
bool wurm_game_is_boss_in_death_anim(const WurmGame* g, int b);
SDL_Color wurm_game_get_boss_color(const WurmGame* g, int b);
int wurm_game_get_boss_count(const WurmGame* g);
const WurmCell* wurm_game_get_boss_cells(const WurmGame* g, int boss_index, int* out_count);
int wurm_game_get_boss_explode_index(const WurmGame* g, int boss_index);
void wurm_game_clear_boss_explode_index(WurmGame* g, int boss_index);
bool wurm_game_is_boss_in_panic(const WurmGame* g, int boss_index);
WurmDirection wurm_game_get_boss_direction(const WurmGame* g, int b);
void wurm_game_get_boss_tile(const WurmGame* g, int b, int* out_x, int* out_y);
float wurm_game_get_boss_px(const WurmGame* g, int b);
float wurm_game_get_boss_py(const WurmGame* g, int b);
bool wurm_game_is_boss_vulnerable(const WurmGame* g, int boss_index);
bool wurm_game_is_vulnerable_flashing(const WurmGame* g);
float wurm_game_get_state_time(const WurmGame* g);

// KRIEG MODE
void krieg_apply_speed_modifier(WurmGame* g, WurmCell target, float mult, float duration);
KriegEvent* wurm_game_get_krieg_event(WurmGame* g);
KriegPowerup* wurm_game_get_krieg_powerup(WurmGame* g);

// FRESSER getter
float wurm_game_get_fress_px(const WurmGame* g);
float wurm_game_get_fress_py(const WurmGame* g);
int wurm_game_get_fress_lives(const WurmGame* g);
int wurm_game_get_dir_dx(WurmDirection dir);
int wurm_game_get_dir_dy(WurmDirection dir);
bool wurm_game_is_boss_besiegt(const WurmGame* g, int index);
bool wurm_game_is_fresser_intro_playing(const WurmGame* g);
Uint32 wurm_game_get_fresser_intro_start(const WurmGame* g);
void wurm_game_set_fresser_intro_playing(WurmGame* g, bool value);
void wurm_game_set_fresser_intro_start(WurmGame* g, Uint32 ticks);
float wurm_game_get_vulnerable_elapsed(const WurmGame* g);

// CHEAT
void wurm_game_force_stage02(WurmGame* game);

// Mouse AI control
void wurm_game_set_mouse_ai(WurmGame* g, bool active);
void wurm_game_set_mouse_target(WurmGame* g, int tx, int ty);
void wurm_game_set_mouse_boost(WurmGame* g, bool active);
void wurm_game_set_greedy_player_flag(WurmGame* g, bool v);
bool wurm_game_get_greedy_player_flag(const WurmGame* g);

// HIGHSCORE getter
int  wurm_game_get_highscore(const WurmGame* g);
void wurm_game_set_highscore(WurmGame* g, int value);
void wurm_game_add_highscore(WurmGame* g, int amount);
int  wurm_game_get_pending_calories(const WurmGame* g);
void wurm_game_set_pending_calories(WurmGame* g, int value);
bool wurm_game_is_drip_active(const WurmGame* g);
void wurm_game_set_drip_active(WurmGame* g, bool active);

#endif

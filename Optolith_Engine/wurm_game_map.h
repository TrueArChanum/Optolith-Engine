
//  wurm_game_map.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

enum {  STAGE_WIDTH     = 20,
        STAGE_HEIGHT    = 14    };

enum {  MAZE_WIDTH      = 20,
        MAZE_HEIGHT     = 14    };

enum {
        KRIEG_STAGE_WIDTH  = 32,
        KRIEG_STAGE_HEIGHT = 32  };

enum {
        FRESS_MAZE_WIDTH  = 48,
        FRESS_MAZE_HEIGHT = 48    };

enum {  MAX_GRID_W      = 64,
        MAX_GRID_H      = 64    };

typedef enum {
    // DEFAULT
    OPEN_SPACE = 0,
    IMPASSABLE,

    // KRIEG
    KRIEG_OPEN_SPACE = 10,
    KRIEG_WALL,
    KRIEG_TRAIL_PLAYER,
    KRIEG_TRAIL_ENEMY,
    KRIEG_CORNER_PLAYER,
    KRIEG_CORNER_ENEMY,
    KRIEG_CORNER_WALL,
    KRIEG_POWERUP_LIGHTNING,
    KRIEG_POWERUP_SUNORB,

    // FRESSER
    FRESS_WALL = 20,
    FRESS_SPRIT,          // Gas or Gasoline aka Sprit/Benzin = Food
    FRESS_AKKUMULATOR,
    FRESS_TUNNEL,
    FRESS_FEIND_GATE
} WurmTerrain;

extern const WurmTerrain wurm_stage_01[MAZE_HEIGHT][MAZE_WIDTH];
extern const WurmTerrain wurm_stage_03[MAZE_HEIGHT][MAZE_WIDTH];
extern const WurmTerrain wurm_stage_05[MAZE_HEIGHT][MAZE_WIDTH];
extern const WurmTerrain wurm_stage_07[MAZE_HEIGHT][MAZE_WIDTH];
extern const WurmTerrain wurm_stage_09[MAZE_HEIGHT][MAZE_WIDTH];
extern const WurmTerrain wurm_stage_11[MAZE_HEIGHT][MAZE_WIDTH];
extern const WurmTerrain wurm_stage_13[MAZE_HEIGHT][MAZE_WIDTH];
extern const WurmTerrain wurm_stage_15[MAZE_HEIGHT][MAZE_WIDTH];
extern const WurmTerrain wurm_stage_17[MAZE_HEIGHT][MAZE_WIDTH];
extern const WurmTerrain wurm_stage_19[MAZE_HEIGHT][MAZE_WIDTH];

// NOTE: Knabberer maps are handcrafted Mazes, fill with food
typedef enum {
    WURM_STAGE_00 = 0,  // open field map, random food
    WURM_STAGE_01 = 1,  // Knabberer Stage 01
    WURM_STAGE_02 = 2,  // Boss stage; first boss_1, random food
    WURM_STAGE_03 = 3,  // Knabberer Stage 02
    WURM_STAGE_04 = 4,  // Fresser Map 1
    WURM_STAGE_05 = 5,  // Knabberer Stage 03
    WURM_STAGE_06 = 6,  // boss_2, bigger map + Camera
    WURM_STAGE_07 = 7,  // Knabberer Stage 04
    WURM_STAGE_08 = 8,  // KRIEG, 1 boss
    WURM_STAGE_09 = 9,  // Knabberer Stage 05
    WURM_STAGE_10 = 10, // Fresser Map 2
    WURM_STAGE_11 = 11, // Knabberer Stage 06
    WURM_STAGE_12 = 12, // KRIEG, 2
    WURM_STAGE_13 = 13, // Knabberer Stage 07
    WURM_STAGE_14 = 14, // Fresser Map 3
    WURM_STAGE_15 = 15, // Knabberer Stage 08
    WURM_STAGE_16 = 16, // KRIEG, 3
    WURM_STAGE_17 = 17, // Knabberer Stage 09
    WURM_STAGE_18 = 18, // Fresser Map 4
    WURM_STAGE_19 = 19, // Knabberer Stage 10
    WURM_STAGE_20 = 20  // boss_3, bigger map + Camera
} WurmStage;

typedef enum {
    WURM_STAGE_TYPE_FIELD,
    WURM_STAGE_TYPE_MAZE,
    WURM_STAGE_TYPE_BOSS,
    WURM_STAGE_TYPE_KRIEG,
    WURM_STAGE_TYPE_FRESSA
} WurmStageType;

typedef enum {
    FRESS_LEVEL_1 = 1,
    FRESS_LEVEL_2 = 2,
    FRESS_LEVEL_3 = 3,
    FRESS_LEVEL_4 = 4
} FresserLevel;

extern const WurmTerrain fress_level_1[FRESS_MAZE_HEIGHT][FRESS_MAZE_WIDTH];
extern const WurmTerrain fress_level_2[FRESS_MAZE_HEIGHT][FRESS_MAZE_WIDTH];
extern const WurmTerrain fress_level_3[FRESS_MAZE_HEIGHT][FRESS_MAZE_WIDTH];
extern const WurmTerrain fress_level_4[FRESS_MAZE_HEIGHT][FRESS_MAZE_WIDTH];

const WurmTerrain* wurm_get_maze_for_stage(WurmStage stage);

// HAMILTONIAN PATHS FOR MAZES (handcrafted)
enum {  MAZE_MAX_CYCLE  =   512  };

typedef struct {
    int x;
    int y;
} HCell;

// Only the static metadata goes here
typedef struct {
    WurmStage   stage;    // e.g. WURM_STAGE_01
    const char*  route;    // "RRRULLD..."
    int          start_x;  // starting cell
    int          start_y;
} MazeHamiltonDef;

// NOTE: Per‑stage, variable grid sizes for WURM_STAGE_TYPE_FIELD
typedef struct {
    int width;
    int height;
} StageFieldSize;

static const StageFieldSize stage_field_sizes[21] = {
    {STAGE_WIDTH,      STAGE_HEIGHT},           // 00 🌍 (open field)
    {MAZE_WIDTH,        MAZE_HEIGHT},           // 01 🧱 (maze)
    {20,                         14},           // 02 👹 (1.boss)
    {MAZE_WIDTH,        MAZE_HEIGHT},           // 03 🧱
    {FRESS_MAZE_WIDTH,FRESS_MAZE_HEIGHT},       // 04 👾
    {MAZE_WIDTH,        MAZE_HEIGHT},           // 05 🧱
    {24,                        24},            // 06 👹
    {MAZE_WIDTH,        MAZE_HEIGHT},           // 07 🧱
    {KRIEG_STAGE_WIDTH,  KRIEG_STAGE_HEIGHT},   // 08 🏍️
    {MAZE_WIDTH,        MAZE_HEIGHT},           // 09 🧱
    {FRESS_MAZE_WIDTH,    FRESS_MAZE_HEIGHT},   // 10 👾
    {MAZE_WIDTH,        MAZE_HEIGHT},           // 11 🧱
    {KRIEG_STAGE_WIDTH,  KRIEG_STAGE_HEIGHT},   // 12 🏍️
    {MAZE_WIDTH,        MAZE_HEIGHT},           // 13 🧱
    {FRESS_MAZE_WIDTH,FRESS_MAZE_HEIGHT},       // 14 👾
    {MAZE_WIDTH,        MAZE_HEIGHT},           // 15 🧱
    {KRIEG_STAGE_WIDTH,  KRIEG_STAGE_HEIGHT},   // 16 🏍️
    {MAZE_WIDTH,        MAZE_HEIGHT},           // 17 🧱
    {FRESS_MAZE_WIDTH,FRESS_MAZE_HEIGHT},       // 18 👾
    {MAZE_WIDTH,        MAZE_HEIGHT},           // 19 🧱
    {32,                         32},           // 20 👹
};

void wurm_stage_get_field_size(WurmStage stage, int* out_w, int* out_h);

// Runtime storage for expanded paths lives in .c file
const HCell* wurm_get_maze_cycle(WurmStage stage, int* out_len);

// Build all maze Hamilton paths from their route strings
void wurm_build_all_maze_hamilton_paths(void);

void wurm_stage00_build_hamiltonian_cycle(int w, int h, HCell* out_cycle);

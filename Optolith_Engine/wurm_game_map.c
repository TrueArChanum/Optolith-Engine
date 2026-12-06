
//  wurm_game_map.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "wurm_game_map.h"
#include <time.h>

#undef O
#undef I

#define O OPEN_SPACE //Floor
#define I IMPASSABLE //Boarder

// 🟩 Knabberer Stage 01
const WurmTerrain wurm_stage_01[MAZE_HEIGHT][MAZE_WIDTH] = {

    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, I, O, O, O, O, I, O, O, O, O, O, O, I },
    { I, O, I, O, I, I, O, O, O, I, I, O, O, O, I, I, O, I, O, I },
    { I, O, I, O, O, I, O, I, I, I, I, I, I, O, O, I, O, I, O, I },
    { I, O, I, I, O, O, O, I, O, O, O, O, I, I, O, I, O, O, O, I },
    { I, O, O, I, O, I, O, O, O, I, I, O, O, O, O, O, O, I, O, I },
    { I, I, O, I, O, I, I, I, I, I, I, I, I, I, I, I, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, I, I, I, I, I, I, O, I, O, I, I, I, I, I, I, O, I },
    { I, O, I, O, O, O, O, O, O, O, I, O, O, O, O, O, O, I, O, I },
    { I, O, O, O, O, O, O, O, I, O, I, O, I, O, O, O, O, O, O, I },
    { I, O, I, I, I, I, I, I, I, O, I, O, I, I, I, I, I, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },

};

// 🟩 Knabberer Stage 02
const WurmTerrain wurm_stage_03[MAZE_HEIGHT][MAZE_WIDTH] = {

    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, I, I, O, O, O, O, O, O, O, O, I },
    { I, O, O, O, I, O, I, I, O, O, O, O, I, I, O, I, O, O, O, I },
    { I, O, O, O, I, O, O, O, O, I, I, O, O, O, O, I, O, O, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, O, O, I, I, I, I, I, O, O, I, I, I, I, I, O, O, O, I },
    { I, O, O, O, I, O, O, O, O, O, O, O, O, O, O, I, O, O, O, I },
    { I, O, O, O, I, O, O, O, O, O, O, O, O, O, O, I, O, O, O, I },
    { I, O, O, O, I, I, I, I, I, I, I, I, I, I, I, I, O, O, O, I },
    { I, I, I, O, I, O, O, O, O, I, I, O, O, O, O, I, O, I, I, I },
    { I, O, O, O, O, O, I, O, O, O, O, O, O, I, O, O, O, O, O, I },
    { I, O, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },

};

// 🟩 Knabberer Stage 03
const WurmTerrain wurm_stage_05[MAZE_HEIGHT][MAZE_WIDTH] = {

    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, O, I, O, I, O, I, O, O, I, O, I, O, I, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, O, I, O, I, O, I, O, O, I, O, I, O, I, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, O, O, I, O, O, O, I, O, O, I, O, O, O, I, O, O, O, I },
    { I, O, I, O, O, O, I, O, O, O, O, O, O, I, O, O, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, O, I, O, I, O, I, O, O, I, O, I, O, I, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, O, I, O, I, O, I, O, O, I, O, I, O, I, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },

};

// 🟩 Knabberer Stage 04
const WurmTerrain wurm_stage_07[MAZE_HEIGHT][MAZE_WIDTH] = {

    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I, O, O, O, I },
    { I, O, O, I, I, I, O, I, I, I, O, O, O, O, O, I, O, I, O, I },
    { I, O, O, I, O, O, O, O, O, I, O, O, O, O, O, I, O, O, O, I },
    { I, O, O, O, O, O, I, O, O, O, O, O, O, O, O, I, I, I, O, I },
    { I, O, O, I, O, O, O, O, O, I, O, O, O, O, O, O, O, O, O, I },
    { I, O, O, I, I, I, O, I, I, I, O, O, O, O, O, I, I, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, O, O, O, O, O, O, O, O, O, O, I, O, I, I, I },
    { I, O, O, O, I, O, O, O, O, O, O, O, O, O, O, I, O, O, O, I },
    { I, O, I, O, I, O, O, O, O, O, O, O, O, O, O, I, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },

};

// 🟩 Knabberer Stage 05
const WurmTerrain wurm_stage_09[MAZE_HEIGHT][MAZE_WIDTH] = {

    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, I, I, I, I, I, I, I, O, I, I, I, I, I, I, I, O, I },
    { I, O, I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I, O, I },
    { I, O, I, O, I, I, I, I, I, O, I, I, I, I, I, I, O, I, O, I },
    { I, O, I, O, I, O, O, O, O, O, O, O, O, O, O, I, O, I, O, I },
    { I, O, O, O, I, O, I, O, O, I, I, I, O, I, O, O, O, I, O, I },
    { I, O, I, O, O, O, I, O, I, I, I, O, O, I, O, I, O, O, O, I },
    { I, O, I, O, I, O, O, O, O, O, O, O, O, O, O, I, O, I, O, I },
    { I, O, I, O, I, I, I, I, I, I, O, I, I, I, I, I, O, I, O, I },
    { I, O, I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I, O, I },
    { I, O, I, I, I, I, I, I, I, O, I, I, I, I, I, I, I, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },

};

// 🟩 Knabberer Stage 06
const WurmTerrain wurm_stage_11[MAZE_HEIGHT][MAZE_WIDTH] = {

    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, O, I, O, O, O, O, I, O, O, O, I },
    { I, O, I, I, I, O, I, I, I, O, I, O, O, I, O, O, O, I, O, I },
    { I, O, I, O, O, O, O, O, I, O, I, O, O, I, O, I, O, I, O, I },
    { I, O, I, O, I, I, I, O, I, O, I, O, O, I, O, I, O, I, O, I },
    { I, O, I, O, O, O, O, O, O, O, I, O, O, I, O, O, O, I, O, I },
    { I, O, O, O, O, I, I, I, I, O, I, O, O, I, O, O, O, I, O, I },
    { I, O, I, I, I, I, O, O, O, O, O, O, O, I, I, I, I, I, O, I },
    { I, O, O, O, O, O, O, O, I, I, I, O, O, O, O, O, O, O, O, I },
    { I, I, I, O, I, I, I, O, O, O, I, O, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, O, I, O, O, O, O, O, O, O, O, I },
    { I, O, O, I, O, O, I, O, I, I, I, I, I, I, O, I, I, I, O, I },
    { I, O, O, I, O, O, I, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },

};

// 🟩 Knabberer Stage 07
const WurmTerrain wurm_stage_13[MAZE_HEIGHT][MAZE_WIDTH] = {

    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, O, I, I, O, I, I, I, I, I, O, I, I, I, I, I, O, I },
    { I, O, I, O, O, I, O, I, O, O, O, O, O, O, O, O, O, I, O, I },
    { I, O, I, O, O, I, O, O, O, I, O, I, I, I, O, I, O, O, O, I },
    { I, O, I, I, O, I, O, I, O, O, O, O, O, O, O, O, O, I, O, I },
    { I, O, O, O, O, O, O, I, I, I, I, I, O, I, I, I, I, I, O, I },
    { I, O, I, I, O, I, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, O, O, I, O, I, I, I, I, I, I, I, I, O, I, I, O, I },
    { I, O, I, O, O, I, O, I, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, O, O, I, O, O, O, O, O, O, O, I, O, I, O, I, O, I },
    { I, O, I, O, I, I, O, I, I, I, I, I, I, I, O, I, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },

};

// 🟩 Knabberer Stage 08
const WurmTerrain wurm_stage_15[MAZE_HEIGHT][MAZE_WIDTH] = {

    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, O, O, I, I, O, I, O, O, I, O, I, O, O, O, I, O, I },
    { I, O, O, I, O, O, O, O, O, I, I, O, O, I, O, O, I, O, O, I },
    { I, O, O, O, I, O, O, O, O, I, I, O, O, O, O, I, O, O, O, I },
    { I, O, I, O, O, I, O, O, O, I, I, O, O, O, I, O, O, I, O, I },
    { I, O, O, I, O, O, I, I, O, I, I, O, I, I, O, O, I, O, O, I },
    { I, O, O, I, O, O, I, I, O, I, I, O, I, I, O, O, I, O, O, I },
    { I, O, I, O, O, I, O, O, O, I, I, O, O, O, I, O, O, I, O, I },
    { I, O, O, O, I, O, O, O, O, I, I, O, O, O, O, I, O, O, O, I },
    { I, O, O, I, O, O, I, O, O, I, I, O, O, O, O, O, I, O, O, I },
    { I, O, I, O, O, O, I, O, I, O, O, I, O, I, I, O, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },

};

// 🟩 Knabberer Stage 09
const WurmTerrain wurm_stage_17[MAZE_HEIGHT][MAZE_WIDTH] = {

    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, O, O, I, I, I, I, I, I, I, I, I, I, O, O, I, O, I },
    { I, O, O, I, O, O, O, O, O, O, O, O, O, O, O, O, I, O, O, I },
    { I, O, O, O, I, O, O, I, I, I, O, I, I, O, O, I, O, O, O, I },
    { I, O, O, O, O, I, O, O, O, I, O, O, O, O, I, O, O, O, O, I },
    { I, I, I, I, O, O, I, O, O, I, I, O, O, I, O, O, I, I, I, I },
    { I, O, O, O, O, O, I, I, O, O, O, O, I, O, O, O, O, O, O, I },
    { I, O, I, I, I, I, O, O, I, O, O, I, O, O, I, I, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, I, I, O, O, O, I, O, O, I, O, I },
    { I, O, I, I, O, I, I, O, O, I, I, O, O, O, O, O, O, I, O, I },
    { I, O, O, I, O, I, O, O, I, O, O, I, O, I, I, I, I, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },

};

// 🟩 Knabberer Stage 10
const WurmTerrain wurm_stage_19[MAZE_HEIGHT][MAZE_WIDTH] = {

    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, I, I, I, O, O, I, I, I, I, O, O, I, I, I, I, O, I },
    { I, O, O, O, O, O, O, O, I, I, I, I, O, O, I, I, I, I, O, I },
    { I, O, I, I, I, O, O, O, I, I, I, I, O, O, I, I, I, O, O, I },
    { I, O, I, O, O, O, O, O, I, I, I, I, O, O, I, O, I, O, O, I },
    { I, O, I, O, O, O, O, O, I, I, I, I, O, O, I, O, O, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, O, I, O, O, I, O, O, I, I, I, I, O, O, I, O, O, I, O, I },
    { I, O, I, O, O, I, O, O, I, I, I, I, O, O, I, O, O, I, O, I },
    { I, O, O, I, I, O, O, O, I, I, I, I, O, O, I, O, O, I, O, I },
    { I, O, O, I, I, O, O, O, I, I, I, I, O, O, I, I, I, I, O, I },
    { I, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, I },
    { I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I, I },

};

#undef O
#undef I

const WurmTerrain* wurm_get_maze_for_stage(WurmStage stage) {
    switch (stage) {
        // Knabberer
        case WURM_STAGE_01: return &wurm_stage_01[0][0];
        case WURM_STAGE_03: return &wurm_stage_03[0][0];
        case WURM_STAGE_05: return &wurm_stage_05[0][0];
        case WURM_STAGE_07: return &wurm_stage_07[0][0];
        case WURM_STAGE_09: return &wurm_stage_09[0][0];
        case WURM_STAGE_11: return &wurm_stage_11[0][0];
        case WURM_STAGE_13: return &wurm_stage_13[0][0];
        case WURM_STAGE_15: return &wurm_stage_15[0][0];
        case WURM_STAGE_17: return &wurm_stage_17[0][0];
        case WURM_STAGE_19: return &wurm_stage_19[0][0];

        // FRESSER
        case WURM_STAGE_04: return &fress_level_1[0][0];
        case WURM_STAGE_10: return &fress_level_2[0][0];
        case WURM_STAGE_14: return &fress_level_3[0][0];
        case WURM_STAGE_18: return &fress_level_4[0][0];

        default:
            return NULL;
    }
}

// NOTE: for all field maps
void wurm_stage_get_field_size(WurmStage stage, int* out_w, int* out_h) {
    StageFieldSize s = stage_field_sizes[stage];
    *out_w = s.width;
    *out_h = s.height;
}

void wurm_stage00_build_hamiltonian_cycle(int w, int h, HCell* out_cycle) {
    int idx = 0;

    for (int y = 0; y < h; ++y) {
        if (y % 2 == 0) {
            for (int x = 1; x < w; ++x)
                out_cycle[idx++] = (HCell){x, y};
        } else {
            for (int x = w - 1; x >= 1; --x)
                out_cycle[idx++] = (HCell){x, y};
        }
    }

    for (int y = h - 1; y >= 0; --y)
        out_cycle[idx++] = (HCell){0, y};
}

// NOTE: for all Maze stages: handcrafted traversal route
// 1) Route strings per maze stage AKA "Pain-Train"
static const char route_stage_01[] =
"RRRRRRRRUULLULDLULLLDDDLLUUULLDLULDLULDL" //bottom right corner
"LUUURRRUUUULUURRRDDDDRRURRRDRRRUULUURRRD" //send help! 🫨
"DDRRDDDDDDLLLULDLULLDDDLLLLLLLLLLUURRURD" //bottom left corner
"RURRRRUULLLLLLLUULUUUURRDDRDRRUURRURRRDR" //top right corner
"RDRDDRRUUUURRDDDDDDLLLLLLLDDRRDRURRDRRDD" //bottom right corner
"LLLLLLLLLLLLLLLLLUURRURDRURRRRUULLLLLLLU" //Top left corner
"ULUUUURRRRRDRRURRRDRRURRRDDDDDDLLLLLL"    //centre, GG! 278 Moves needed?
; // Pls END. i dont wanna do this 9x again, pls send help!

static const char* route_stage_03 =
"RRRRRRRRUULLUURRULLURRULLURRULLURRULLLLD" //top right corner
"DDLLLLDDRRRRDLLLLLLLLLURRRRUULLLLLLDDDDD" //bottom left corner
"DLLDDRRRRRRRRRRRRRRRRRUULLUUUUUULLUUULLL" //top middle
"DDRRDLLLLLUUULLLLLDDDLUUULDDDDDDDRRDDRRU" //bottom left corner
"RRRDRRRURRRDRRUURRULLURRULLURRULLURRULLL" //top right corner
"LLLLDLLLDLLLUULLLDDDDDDDRDDRRURRDRRRRR"   //GG!
;

static const char* route_stage_05 =
"UURRDDLLLUULLDDLLUUUURRRRRDDRRRRDDLLLLLU"   //Freak circle
"ULLLLUURRURRRRRDRRRRRRDDLLLLLLLLLLLLLDDL"   //mid
"LUUUUURRURRURRRRRRRRRRRDDDDDDDLLUUUUULLU"   //brainfog 😵‍💫
"LLDDDDDDLLUUULULLDDLLLLUURRUUURRRRRRRRRR"   //top right
"RRRUULLLLUULLDDLLUULLLDDLLUULLDDLLDDDDDD"   //bottom left
"DDDRRRRRRRRRRRRRRRUUUULLDDLLUULLLUURURRR"   //middle towards; top right
"RRRDRRUUUUULLLLLLLLLLLLLLLLLDDDDRRRRDDDL"   //middle towards; bottom left
"LUULLDDDDRRDDRRRRRRRUURRDDRRUURRRRUULLUU"   //middle towards; top right
"RRUUUUULLDDDDLLUULLDDLLUUUULDDLLDDLLUULL"   //top left
"DDLLDDDRRRRRRRRUUUU"                        //GG
;

static const char* route_stage_07 =
"RRRRRRRRUULLDDLLLLLLLLLLLLLLLUURRDDRRUUU"  //MID
"URUULLURURRDRRRDRRRRRRRRDDLLDDDDLLULLLLL"  //bOTT MID
"LLLURRRRRRRRULLLLLLLLURRRRRRRRRRRRUULLLL"  //MID RIGHT
"DLLLLUULLDLLLLUURRUUURDRURDRDDDLLULDDLLL"  //LEFT TOP
"ULLLURULURURDRURDRURRRRRRRRDLLLDRRRDLLLD"  //rIGHT TOP
"RRRDLLLLULLLDLDDLLLLLURULUUUUURRRRRRRRRR"  //blabla
"RRRDDDDDRRRRUUUULLDDR"                     //GG
;

static const char* route_stage_09 =
"RRRRRRRRUUUUULLDDDLLLLLLLDDLLLLLLLLUUUUU" //MID LEFT
"URRDRRDRRRRRDDRRRRRRUUUULLDDLLLURUULLLLD" //MID
"LULLDDLLDDDRRRRRRDDLLLLLLLLUUUUUURRUUURR" //TOP LEFT MID
"RRRRDDRRRRRDDDLLLLLLLUUULLDDLLDDDRRRRRRR" //MID BOTTOM
"RRRRRRUUUUUUULLLLLLUULLLLLLLLLDDDDDDDDDD" //BOTTOM RIGHT
"DRRRRRRRRRRRRRRRRRUUUUUUUUUUULLLLLLL"     //GG
;

static const char* route_stage_11 =
"RRRRUULLLUUUURULURULURURRDRRURRDDDDDDDLL" //MID RIGHT
"LLLLULLLLLDDRRDLLDDRRRRRRRRRRRUULLLLLLLU" //MID
"URUULURULURULURRRDDDDDRRUUUUURRDDDDDDDLL" //MID
"LLLLLDDRRRRRRRDDLLLLLLLLLLLUUUUURRRRRULU" //MID
"RULURULURRRDDDDDRURUUUURRDDDDDDDLLLLLLLU" //MID Xd
"LLUUUUUULLLLDDRRDDLLLDLLLDDRRRRRURDDRRDL" //MID BOTTOM
"LDDRRRRRRRRRRRUULLLLLLLUURRRRRRRUUUUUUUL" //TOP RIGHT
"LDDDDDLLUUUUULLDDLDRDLDDLLUULLUULLUULLLL" //TOP LEFT
"DDDDDDDRRDDRDDRUURRDDRRRRRRRRRRRUULLLLLL" //MID RIGHT
"LUURRRRRRRUUUUUUULLDDDDDLLUUUUULLDDDDDDL" //MID
"LLUULLUULLLLDDDLLDDRRDDLDDLUU"            //GG
;

static const char* route_stage_13 =
"RRRRUUULLDLULDLULDLLDDLLLUURULURUUUUULUU" //TOP LEFT
"RRRDDDRRDRRUURRRRDDRRURRDDDLLLDDRDDDLLLL" //BOTTOM
"LLLLLLLLLLLUUUUUUUUUUURRDDDRDDRRUURRURRD" //TOP MID
"DRRRRRRUULLLLUURRRRRRDDDDDDDDDDDLLUUULUU" //MID RIGHT
"LLLLLLLLLDDDDDLLLUURULURUULLLUUUUURRRRRD" //TOP CENTRE
"DDRRURRRRRRRRDDLLLLDDRRRDDRRRUUUUUUUULLL" //TOP RIGHT
"LLLLLLLL"                                 //GG
;

static const char* route_stage_15 =
"RRRRRUULULULLUUURRURURURURRDDLDLDLDLDRDR" //RIGHT
"DRDRDDLLULULLLDDLLULDLLUURUULLDLDLDLDLLU" //BOTTOM LEFT
"URURURURULULULULUURRDRDRDRDRRUULUURRDRUR" //TOP
"RDDLDRRRUUURRRRDDDDDLDRDDDDDLLLUULLULLDR" //BOTTOM
"DDLLLLLLLLLLLUUUUURULUUUUURRRRRRRRDRURRD" //TOP
"DLDDRRURURUURRRDDLDRDDLDRDDDDDLLLUULLLDD" //BOTTOM, RIGHT
"LLULDLLUUUULDLDDDLLLLUURURURURULULULLUUU" //TOP,LEFT
"RRDRDRRDDRUUUURRRRRRRRRRRDDDDDDDDDDDLLLL" //BOTTOM, RIGHT
"LLLLLLLUURUUUU"                           //GG
;

static const char* route_stage_17 =
"RRUUUURURURURRRUUUULLDLDLDLDLDLDLDLULUUL" //TOP,LEFT
"LULULULULLDDRDRDRDRDLLLLDDRRRRRURDRDLDDR" //BOTTOM, CENTRE
"RURDRRUULURRUURRUURURURUULLDLDLDLDLLLUUL" //TOP, CENTRE
"LLLLLUULLLDDDDRRRDDLLLDDDDRDRRUUURRRDDLD" //BOTTOM
"RRRRRRRRRRRRUUUUULLDDDLLLLURUURURURURURU" //DED
"ULLDLDLLLLLLLLLLLUULLLDDDDRRRDDLLLDDDDDR" //BOTTOM LEFT
"RRRRRRRRRRRRRRRRUUUUULLDDLDLLUUURURURRRU" //TOP,RIGHT
"UUULLLLLLLLLLLLLLDDRRDDRD"                //GG
;

static const char* route_stage_19 =
"RRRRRRRRUUUUULLULDLLDDDDDLLLLLLUUUUURRRR" //MID
"RDDDDRDRRRRRUUUUULLDDDLUUULLUUUUUULDDDDD" //MID
"DLLLLLDDDDDLUULDDLLLLURULUUUUUUURRRRDDLL" //RIGHT
"DDDDRUURRUURUUUURRRRRRRRRRRDDDLDRDDDDDDD" //BOTTOM,RIGHT
"LLLLLUUUUUUUUUULDDDDDDDDDDLLLLLLUUUUUURU" //FINTE+3
"LLDDLUULDDLLUUUUUURRRRRDDDRUUURRRRRRRRRR" //TOP
"RDDDDDDLLLUU"                             //GG, no re! 🪦
;

// 2) Metadata array
static MazeHamiltonDef g_maze_defs[10];

// 3) Runtime storage for expanded cycles
static HCell g_maze_cycles[10][MAZE_MAX_CYCLE];
static int   g_maze_cycle_lengths[10];
static int   g_maze_defs_count = 0;

// Fill metadata at runtime
static void wurm_init_maze_defs(void) {

    int i = 0;

    g_maze_defs[i++] = (MazeHamiltonDef){
        WURM_STAGE_01, route_stage_01, MAZE_WIDTH / 2, MAZE_HEIGHT - 2
    };
    g_maze_defs[i++] = (MazeHamiltonDef){
        WURM_STAGE_03, route_stage_03, MAZE_WIDTH / 2, MAZE_HEIGHT - 2
    };
    g_maze_defs[i++] = (MazeHamiltonDef){
        WURM_STAGE_05, route_stage_05, MAZE_WIDTH / 2, MAZE_HEIGHT - 2
    };
    g_maze_defs[i++] = (MazeHamiltonDef){
        WURM_STAGE_07, route_stage_07, MAZE_WIDTH / 2, MAZE_HEIGHT - 2
    };
    g_maze_defs[i++] = (MazeHamiltonDef){
        WURM_STAGE_09, route_stage_09, MAZE_WIDTH / 2, MAZE_HEIGHT - 2
    };
    g_maze_defs[i++] = (MazeHamiltonDef){
        WURM_STAGE_11, route_stage_11, MAZE_WIDTH / 2, MAZE_HEIGHT - 2
    };
    g_maze_defs[i++] = (MazeHamiltonDef){
        WURM_STAGE_13, route_stage_13, MAZE_WIDTH / 2, MAZE_HEIGHT - 2
    };
    g_maze_defs[i++] = (MazeHamiltonDef){
        WURM_STAGE_15, route_stage_15, MAZE_WIDTH / 2, MAZE_HEIGHT - 2
    };
    g_maze_defs[i++] = (MazeHamiltonDef){
        WURM_STAGE_17, route_stage_17, MAZE_WIDTH / 2, MAZE_HEIGHT - 2
    };
    g_maze_defs[i++] = (MazeHamiltonDef){
        WURM_STAGE_19, route_stage_19, MAZE_WIDTH / 2, MAZE_HEIGHT - 2
    };

    g_maze_defs_count = i;
}

// Helper: find index in g_maze_defs for a stage
static int maze_def_index_for_stage(WurmStage stage) {

    for (int i = 0; i < g_maze_defs_count; ++i) {
        if (g_maze_defs[i].stage == stage)
            return i;
    }
    return -1;
}

// Expand one route into its HCell cycle
static void build_maze_hamilton_from_route(int def_index) {

    const MazeHamiltonDef* def = &g_maze_defs[def_index];
    HCell* cycle               = g_maze_cycles[def_index];
    int*   cycle_len           = &g_maze_cycle_lengths[def_index];

    *cycle_len = 0;

    if (!def->route)
        return;

    int x = def->start_x;
    int y = def->start_y;

    cycle[(*cycle_len)++] = (HCell){ x, y };

    for (const char* p = def->route; *p; ++p)
    {
        char c = *p;
        switch (c) {
            case 'R': x++; break;
            case 'L': x--; break;
            case 'U': y--; break;
            case 'D': y++; break;
            default:
                continue;
        }

        if (x < 0) x = 0;
        if (y < 0) y = 0;
        if (x >= MAZE_WIDTH)  x = MAZE_WIDTH  - 1;
        if (y >= MAZE_HEIGHT) y = MAZE_HEIGHT - 1;

        if (*cycle_len >= MAZE_MAX_CYCLE)
            break;

        cycle[(*cycle_len)++] = (HCell){ x, y };
    }
}

// Build all maze Hamilton paths once at startup
void wurm_build_all_maze_hamilton_paths(void) {

    wurm_init_maze_defs();

    for (int i = 0; i < g_maze_defs_count; ++i) {
        build_maze_hamilton_from_route(i);
    }
}

// Query: get cycle pointer + length for a stage
const HCell* wurm_get_maze_cycle(WurmStage stage, int* out_len) {

    int idx = maze_def_index_for_stage(stage);
    if (idx < 0) {
        if (out_len) *out_len = 0;
        return 0;
    }
    if (out_len)
        *out_len = g_maze_cycle_lengths[idx];
    return g_maze_cycles[idx];
}

// BEGIN 👾 FRESSER
#undef W
#undef D
#undef A
#undef T
#undef G
#undef O

// 👾 FRESSER Levels 🟦
#define W FRESS_WALL  // 🧱
#define D FRESS_SPRIT // ⛽ Diesel
#define A FRESS_AKKUMULATOR  // 🔋
#define T FRESS_TUNNEL
#define G FRESS_FEIND_GATE   // NOTE: 🚪 two-TILE entry
#define O OPEN_SPACE

// 🔺
const WurmTerrain fress_level_1[FRESS_MAZE_HEIGHT][FRESS_MAZE_WIDTH] = {
    //0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 0
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 1
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 2
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 3
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 4
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 5
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 6
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 7
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 8
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,D,D,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 9
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 10
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 11
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,A,W,W,A,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 12
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,O,W,W,O,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 13
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,D,W,W,D,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 14
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,D,W,W,D,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 15
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 16
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 17
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,D,D,D,D,W,W,D,D,D,D,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 18
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 19
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 20
    { W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 21
    { W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 22
    { W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W }, // 23
    { W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W }, // 24
    { W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,D,D,W,W,D,D,D,D,W,W,D,D,D,D,W,W,D,D,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W }, // 25
    { W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,O,W,W,O,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W }, // 26
    { W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,D,W,W,W,W,W,O,W,W,O,W,W,W,W,W,D,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W }, // 27
    { W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,W,D,W,W,O,O,O,O,O,O,O,O,O,O,W,W,D,W,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W }, // 28
    { W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,D,W,W,O,W,W,W,G,G,W,W,W,O,W,W,D,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W }, // 29
    { W,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,D,W,W,O,W,O,O,O,O,O,O,W,O,W,W,D,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,W }, // 30
    { W,W,W,W,W,W,W,W,D,D,O,O,O,O,O,O,D,O,O,O,W,O,O,O,O,O,O,W,O,O,O,D,O,O,O,O,O,O,D,D,W,W,W,W,W,W,W,W }, // 31
    { W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,O,W,O,O,O,O,O,O,W,O,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W }, // 32
    { W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,D,W,W,O,W,W,W,W,W,W,W,W,O,W,W,D,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W }, // 33
    { W,W,W,W,W,W,W,D,W,W,W,A,W,W,W,W,D,W,W,O,O,O,O,O,O,O,O,O,O,W,W,D,W,W,W,W,A,W,W,W,D,W,W,W,W,W,W,W }, // 34
    { W,W,W,W,W,W,D,D,W,W,W,O,W,W,W,W,D,W,W,O,W,W,W,W,W,W,W,W,O,W,W,D,W,W,W,W,O,W,W,W,D,D,W,W,W,W,W,W }, // 35
    { W,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,D,W,W,O,W,W,W,W,W,W,W,W,O,W,W,D,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,W }, // 36
    { W,W,W,W,W,D,D,W,W,W,W,D,D,D,D,D,D,D,D,D,D,D,D,W,W,D,D,D,D,D,D,D,D,D,D,D,D,W,W,W,W,D,D,W,W,W,W,W }, // 37
    { W,W,W,W,W,D,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,D,W,W,W,W,W }, // 38
    { W,W,W,W,D,D,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,D,D,W,W,W,W }, // 39
    { W,W,W,W,D,W,W,W,D,D,D,D,D,D,W,W,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,W,W,D,D,D,D,D,D,W,W,W,D,W,W,W,W }, // 40
    { W,W,W,D,D,W,W,W,D,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,D,W,W,W,D,D,W,W,W }, // 41
    { W,W,W,D,W,W,W,W,D,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,D,W,W,W,W,D,W,W,W }, // 42
    { W,W,D,D,W,W,W,W,D,W,W,D,D,D,D,D,D,W,W,D,D,D,D,W,W,D,D,D,D,W,W,D,D,D,D,D,D,W,W,D,W,W,W,W,D,D,W,W }, // 43
    { W,W,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,W,W }, // 44
    { W,O,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,O,W }, // 45
    { T,O,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,O,T }, // 46
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 47

};

// ◽
const WurmTerrain fress_level_2[FRESS_MAZE_HEIGHT][FRESS_MAZE_WIDTH] = {
    //0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 0
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 1
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 2
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 3
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 4
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 5
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 6
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 7
    { T,O,O,O,O,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,O,O,O,O,T }, // 8
    { W,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,W }, // 9
    { W,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,W }, // 10
    { W,W,W,W,W,D,W,W,D,D,D,D,D,O,A,W,W,D,W,W,D,D,D,W,W,D,D,D,W,W,D,W,W,A,O,D,D,D,D,D,W,W,D,W,W,W,W,W }, // 11
    { W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,D,W,W,D,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W }, // 12
    { W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,D,W,W,D,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W }, // 13
    { W,W,W,W,W,D,W,W,D,W,W,D,D,D,D,D,D,D,W,W,D,D,D,D,D,D,D,D,W,W,D,D,D,D,D,D,D,W,W,D,W,W,D,W,W,W,W,W }, // 14
    { W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W }, // 15
    { W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W }, // 16
    { W,W,W,W,W,D,W,W,D,W,W,D,D,D,D,D,D,D,W,W,D,D,D,W,W,D,D,D,W,W,D,D,D,D,D,D,D,W,W,D,W,W,D,W,W,W,W,W }, // 17
    { W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,D,W,W,W,W,D,W,W,D,W,W,W,W,D,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W }, // 18
    { W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,D,W,W,W,W,D,W,W,D,W,W,W,W,D,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W }, // 19
    { W,W,W,W,W,D,W,W,D,D,D,D,D,D,D,W,W,D,D,O,O,O,O,O,O,O,O,O,O,D,D,W,W,D,D,D,D,D,D,D,W,W,D,W,W,W,W,W }, // 20
    { W,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,O,W,W,W,G,G,W,W,W,O,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,W }, // 21
    { W,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,O,W,O,O,O,O,O,O,W,O,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,W }, // 22
    { T,O,O,O,O,O,O,O,O,O,O,O,W,W,D,D,D,D,D,O,W,O,O,O,O,O,O,W,O,D,D,D,D,D,W,W,O,O,O,O,O,O,O,O,O,O,O,T }, // 23
    { W,W,W,W,W,D,W,W,W,W,W,O,W,W,D,W,W,W,W,O,W,O,O,O,O,O,O,W,O,W,W,W,W,D,W,W,O,W,W,W,W,W,D,W,W,W,W,W }, // 24
    { W,W,W,W,W,D,W,W,W,W,W,D,D,D,D,W,W,W,W,O,W,W,W,W,W,W,W,W,O,W,W,W,W,D,D,D,D,W,W,W,W,W,D,W,W,W,W,W }, // 25
    { W,W,W,W,W,D,W,W,W,W,W,D,W,W,D,W,W,D,D,O,O,O,O,O,O,O,O,O,O,D,D,W,W,D,W,W,D,W,W,W,W,W,D,W,W,W,W,W }, // 26
    { W,W,W,W,W,D,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,D,W,W,W,W,W }, // 27
    { W,W,W,W,W,D,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,D,W,W,W,W,W }, // 28
    { W,W,W,W,W,D,D,D,D,D,D,D,W,W,D,W,W,D,D,D,D,D,D,W,W,D,D,D,D,D,D,W,W,D,W,W,D,D,D,D,D,D,D,W,W,W,W,W }, // 29
    { W,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,W }, // 30
    { W,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,W }, // 31
    { W,W,W,W,W,D,W,W,A,W,W,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,W,W,A,W,W,D,W,W,W,W,W }, // 32
    { W,W,W,W,W,D,W,W,O,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,O,W,W,D,W,W,W,W,W }, // 33
    { W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W }, // 34
    { W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,D,D,D,D,D,D,W,W,D,D,D,D,D,D,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W }, // 35
    { W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W }, // 36
    { W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W }, // 37
    { T,O,O,O,O,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,O,O,O,O,T }, // 38
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 39
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 40
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 41
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 42
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 43
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 44
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 45
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 46
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 47

};

// ⚪
const WurmTerrain fress_level_3[FRESS_MAZE_HEIGHT][FRESS_MAZE_WIDTH] = {
    //0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 0
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 1
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,D,D,D,D,D,D,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 2
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,O,O,O,O,O,O,O,O,O,O,O,O,O,O,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 3
    { W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,O,O,O,W,W,W,W,W,W,W,W,W,W,W,W,O,O,O,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 4
    { W,W,W,W,W,W,W,W,W,W,W,D,D,O,O,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,O,O,D,D,W,W,W,W,W,W,W,W,W,W,W }, // 5
    { W,W,W,W,W,W,W,W,W,W,D,O,O,W,W,W,W,W,W,W,W,W,O,A,O,O,W,W,W,W,W,W,W,W,W,O,O,D,W,W,W,W,W,W,W,W,W,W }, // 6
    { W,W,W,W,W,W,W,W,W,D,O,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,O,D,W,W,W,W,W,W,W,W,W }, // 7
    { W,W,W,W,W,W,W,W,D,O,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,O,D,W,W,W,W,W,W,W,W }, // 8
    { W,W,W,W,W,W,W,D,O,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,O,D,W,W,W,W,W,W,W }, // 9
    { W,W,W,W,W,W,D,O,O,O,O,O,O,O,O,O,O,W,W,D,D,D,D,D,D,D,D,D,D,W,W,O,O,O,O,O,O,O,O,O,O,D,W,W,W,W,W,W }, // 10
    { W,W,W,W,W,D,O,W,W,W,W,W,W,W,W,W,O,W,W,D,W,W,W,W,W,W,W,W,D,W,W,O,W,W,W,W,W,W,W,W,W,O,D,W,W,W,W,W }, // 11
    { W,W,W,W,W,D,O,W,W,W,W,W,W,W,W,W,O,W,W,D,W,W,W,W,W,W,W,W,D,W,W,O,W,W,W,W,W,W,W,W,W,O,D,W,W,W,W,W }, // 12
    { W,W,W,W,D,O,W,W,W,W,W,D,D,D,D,D,D,D,D,D,D,D,D,W,W,D,D,D,D,D,D,D,D,D,D,D,D,W,W,W,W,W,O,D,W,W,W,W }, // 13
    { W,W,W,W,D,O,W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W,O,D,W,W,W,W }, // 14
    { W,W,W,D,O,W,W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W,W,O,D,W,W,W }, // 15
    { W,W,W,D,O,W,W,W,W,W,W,D,W,W,D,D,D,D,D,D,W,W,D,W,W,D,W,W,D,D,D,D,D,D,W,W,D,W,W,W,W,W,W,O,D,W,W,W }, // 16
    { T,O,D,O,O,W,W,W,W,W,W,D,W,W,D,W,W,W,W,O,W,W,D,D,D,D,W,W,O,W,W,W,W,D,W,W,D,W,W,W,W,W,W,O,O,D,O,T }, // 17
    { W,W,D,O,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,O,W,W,W,W,W,W,W,W,O,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,O,D,W,W }, // 18
    { W,W,D,O,W,W,W,O,D,D,D,D,D,D,D,D,D,W,W,O,W,W,W,W,W,W,W,W,O,W,W,D,D,D,D,D,D,D,D,D,O,W,W,W,O,D,W,W }, // 19
    { W,W,D,O,W,W,W,O,W,W,W,W,W,W,W,W,D,W,W,O,O,O,O,O,O,O,O,O,O,W,W,D,W,W,W,W,W,W,W,W,A,W,W,W,O,D,W,W }, // 20
    { W,W,D,O,W,W,W,A,W,W,W,W,W,W,W,W,D,W,W,O,W,W,W,G,G,W,W,W,O,W,W,D,W,W,W,W,W,W,W,W,O,W,W,W,O,D,W,W }, // 21
    { W,W,D,O,W,W,W,O,D,D,D,D,D,D,D,D,D,W,W,O,W,O,O,O,O,O,O,W,O,W,W,D,D,D,D,D,D,D,D,D,O,W,W,W,O,D,W,W }, // 22
    { W,W,D,O,W,W,W,W,W,W,W,D,W,W,W,W,D,O,O,O,W,O,O,O,O,O,O,W,O,O,O,D,W,W,W,W,D,W,W,W,W,W,W,W,O,D,W,W }, // 23
    { W,W,D,O,W,W,W,W,W,W,W,D,W,W,W,W,D,W,W,O,W,O,O,O,O,O,O,W,O,W,W,D,W,W,W,W,D,W,W,W,W,W,W,W,O,D,W,W }, // 24
    { W,W,D,O,W,W,W,W,W,W,W,D,D,D,W,W,D,W,W,O,W,W,W,W,W,W,W,W,O,W,W,D,W,W,D,D,D,W,W,W,W,W,W,W,O,D,W,W }, // 25
    { W,W,D,O,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,O,O,O,O,O,O,O,O,O,O,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,O,D,W,W }, // 26
    { W,W,D,O,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,O,W,W,W,W,O,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,O,D,W,W }, // 27
    { W,W,D,O,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,O,W,W,W,W,O,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,O,D,W,W }, // 28
    { W,W,D,O,W,W,W,W,W,W,W,W,W,D,D,D,D,D,D,D,D,D,W,W,W,W,D,D,D,D,D,D,D,D,D,W,W,W,W,W,W,W,W,W,O,D,W,W }, // 29
    { T,O,D,O,O,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,O,O,D,O,T }, // 30
    { W,W,W,D,O,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,O,D,W,W,W }, // 31
    { W,W,W,D,O,O,O,O,O,O,O,O,O,D,D,D,D,W,W,D,D,D,O,O,O,O,D,D,D,W,W,D,D,D,D,O,O,O,O,O,O,O,O,O,D,W,W,W }, // 32
    { W,W,W,W,D,O,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,O,D,W,W,W,W }, // 33
    { W,W,W,W,D,O,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,O,D,W,W,W,W }, // 34
    { W,W,W,W,W,D,O,W,W,W,W,D,D,D,W,W,D,D,D,D,D,D,D,W,W,D,D,D,D,D,D,D,W,W,D,D,D,W,W,W,W,O,D,W,W,W,W,W }, // 35
    { W,W,W,W,W,D,O,W,W,W,W,D,W,W,W,W,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,W,W,W,W,D,W,W,W,W,O,D,W,W,W,W,W }, // 36
    { W,W,W,W,W,W,D,O,W,W,W,D,W,W,W,W,D,W,W,W,W,W,D,W,W,D,W,W,W,W,W,D,W,W,W,W,D,W,W,W,O,D,W,W,W,W,W,W }, // 37
    { W,W,W,W,W,W,W,D,O,W,W,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,W,W,O,D,W,W,W,W,W,W,W }, // 38
    { W,W,W,W,W,W,W,W,D,O,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,O,D,W,W,W,W,W,W,W,W }, // 39
    { W,W,W,W,W,W,W,W,W,D,O,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,O,D,W,W,W,W,W,W,W,W,W }, // 40
    { W,W,W,W,W,W,W,W,W,W,D,O,O,W,W,W,W,W,W,W,W,W,O,O,A,O,W,W,W,W,W,W,W,W,W,O,O,D,W,W,W,W,W,W,W,W,W,W }, // 41
    { W,W,W,W,W,W,W,W,W,W,W,D,D,O,O,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,O,O,D,D,W,W,W,W,W,W,W,W,W,W,W }, // 42
    { W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,O,O,O,W,W,W,W,W,W,W,W,W,W,W,W,O,O,O,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 43
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,O,O,O,O,O,O,O,O,O,O,O,O,O,O,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 44
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,D,D,D,D,D,D,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 45
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 46
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 47

};

// 🔻
const WurmTerrain fress_level_4[FRESS_MAZE_HEIGHT][FRESS_MAZE_WIDTH] = {
    //0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 0
    { T,O,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,O,T }, // 1
    { W,O,D,W,W,D,W,W,W,W,W,D,W,W,D,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,D,W,W,D,W,W,W,W,W,D,W,W,D,O,W }, // 2
    { W,W,D,W,W,D,W,W,W,W,W,D,W,W,D,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,D,W,W,D,W,W,W,W,W,D,W,W,D,W,W }, // 3
    { W,W,D,D,W,D,D,W,W,A,W,D,W,W,D,W,W,W,W,D,W,W,D,D,D,D,W,W,D,W,W,W,W,D,W,W,D,W,A,W,W,D,D,W,D,D,W,W }, // 4
    { W,W,W,D,W,W,D,W,W,O,W,D,W,W,D,D,D,D,D,D,W,W,D,W,W,D,W,W,D,D,D,D,D,D,W,W,D,W,O,W,W,D,W,W,D,W,W,W }, // 5
    { W,W,W,D,D,W,D,D,W,D,W,D,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,D,W,D,W,D,D,W,D,D,W,W,W }, // 6
    { W,W,W,W,D,W,W,D,W,D,W,D,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,D,W,D,W,D,W,W,D,W,W,W,W }, // 7
    { W,W,W,W,D,D,W,D,D,D,W,D,D,D,D,D,D,W,W,D,D,D,D,W,W,D,D,D,D,W,W,D,D,D,D,D,D,W,D,D,D,W,D,D,W,W,W,W }, // 8
    { W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,O,W,W,O,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W }, // 9
    { W,W,W,W,W,D,D,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,O,W,W,O,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,D,D,W,W,W,W,W }, // 10
    { W,W,W,W,W,W,D,W,W,W,W,W,W,D,D,D,D,W,W,O,O,O,O,O,O,O,O,O,O,W,W,D,D,D,D,W,W,W,W,W,W,D,W,W,W,W,W,W }, // 11
    { W,W,W,W,W,W,D,D,W,W,W,W,W,O,W,W,D,W,W,O,W,W,W,G,G,W,W,W,O,W,W,D,W,W,O,W,W,W,W,W,D,D,W,W,W,W,W,W }, // 12
    { W,W,W,W,W,W,W,D,W,W,D,O,O,O,W,W,D,W,W,O,W,O,O,O,O,O,O,W,O,W,W,D,W,W,O,O,O,D,W,W,D,W,W,W,W,W,W,W }, // 13
    { W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,D,O,O,O,W,O,O,O,O,O,O,W,O,O,O,D,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W }, // 14
    { W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,O,W,O,O,O,O,O,O,W,O,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W }, // 15
    { W,W,W,W,W,W,W,W,D,D,D,O,O,O,W,W,D,W,W,O,W,W,W,W,W,W,W,W,O,W,W,D,W,W,O,O,O,D,D,D,W,W,W,W,W,W,W,W }, // 16
    { W,W,W,W,W,W,W,W,W,D,W,W,W,O,W,W,D,W,W,O,O,O,O,O,O,O,O,O,O,W,W,D,W,W,O,W,W,W,D,W,W,W,W,W,W,W,W,W }, // 17
    { W,W,W,W,W,W,W,W,W,D,D,W,W,D,D,D,D,W,W,W,W,W,O,W,W,O,W,W,W,W,W,D,D,D,D,W,W,D,D,W,W,W,W,W,W,W,W,W }, // 18
    { W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,O,W,W,O,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W }, // 19
    { W,W,W,W,W,W,W,W,W,W,D,D,W,D,W,W,D,D,D,D,D,D,D,W,W,D,D,D,D,D,D,D,W,W,D,W,D,D,W,W,W,W,W,W,W,W,W,W }, // 20
    { W,W,W,W,W,W,W,W,W,W,W,D,W,D,W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W,D,W,D,W,W,W,W,W,W,W,W,W,W,W }, // 21
    { W,W,W,W,W,W,W,W,W,W,W,D,D,D,W,W,W,W,W,D,W,W,D,W,W,D,W,W,D,W,W,W,W,W,D,D,D,W,W,W,W,W,W,W,W,W,W,W }, // 22
    { W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,D,D,D,D,W,W,D,D,D,D,W,W,D,D,D,D,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W }, // 23
    { W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W }, // 24
    { W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,D,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 25
    { W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,W,W,D,D,D,D,D,D,D,D,D,D,W,W,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 26
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 27
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 28
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,D,D,D,D,W,W,D,D,D,D,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 29
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 30
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,D,D,D,D,D,D,D,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 31
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,D,W,W,W,W,W,W,D,W,A,O,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 32
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,D,W,D,D,D,D,W,D,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 33
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,W,D,W,W,W,W,D,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 34
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,D,D,D,D,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 35
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 36
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 37
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,A,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 38
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,O,W,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 39
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,O,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 40
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,O,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 41
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,O,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 42
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,W,W,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 43
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 44
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 45
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 46
    { W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W }, // 47

};

#undef W
#undef D
#undef A
#undef T
#undef G
#undef O

// END 👾 FRESSER


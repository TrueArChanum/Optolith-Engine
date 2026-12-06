
// shaia_map.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shaia_map.h"
#include <wchar.h>

#define O TILE_EMPTY
#define W TILE_SOLID
#define C TILE_CRUMBLE
#define S TILE_SLASHABLE
#define B TILE_BASHABLE
#define c TILE_RESPAWN
#define l TILE_SLOPE_L1
#define L TILE_SLOPE_L2
#define r TILE_SLOPE_R1
#define R TILE_SLOPE_R2
#define x TILE_MONSTER_SHAIA_CLONE
#define s TILE_MONSTER_SKELETON

// DUNGEON MAPS
static const ShaiaTileType dungeon_stage_000_raw[] = {
    // NOTE: first 4x column of TILEs are basically "DUNGEON WALL" area.
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,    // y = 0–9 (air)
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,    // DOORs are ~5 TILEs high
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,s,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  C,C,C,C,C,C,C,C,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,    // y = 10 (solid ground) + PIT (8 tiles)
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W     // its only partially shown on screen!
};

static const ShaiaMapData dungeon_stage_000 = {
    .width  = 48,
    .height = 12,
    .tiles  = dungeon_stage_000_raw,

    .spawn_left_tx  = 5,
    .spawn_left_ty  = 9,       //NOTE: inverted coord. was 10; but this is FLOOR level; needs to be higher? > 7 too high! 9 seems good!

    .spawn_right_tx = 42,
    .spawn_right_ty = 9,

    .spawn_center_tx = 16,
    .spawn_center_ty = 9,

};

static const ShaiaTileType dungeon_stage_001_raw[] = {
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,x,  O,O,O,O,O,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W
};

static const ShaiaMapData dungeon_stage_001 = {
    .width  = 48,
    .height = 12,
    .tiles  = dungeon_stage_001_raw,

    .spawn_left_tx  = 5,
    .spawn_left_ty  = 9,

    .spawn_right_tx = 42,
    .spawn_right_ty = 9,

    .spawn_center_tx = 16,
    .spawn_center_ty = 9,
};

static const ShaiaTileType dungeon_stage_002_raw[] = {

    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,C,C,C,C,  C,C,C,C,C,C,C,C,C,C,  B,B,B,R,r,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,B,B,B,R,r,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,S,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,B,B,B,B,B,B,B,B,B,  B,B,B,B,c,c,c,c,c,c,  c,c,c,c,c,c,c,c,c,c,  c,c,c,c,W,W,W,W,

    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,c,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  c,c,R,r,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,S,O,O,S,O,O,S,  O,O,S,O,O,S,O,O,S,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,c,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,c,c,c,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,c,c,c,c,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W

};

static const ShaiaMapData dungeon_stage_002 = {
    .width  = 48,
    .height = 24,
    .tiles  = dungeon_stage_002_raw,

    .spawn_left_tx  = 5,
    .spawn_left_ty  = 21,

    .spawn_right_tx = 42,
    .spawn_right_ty = 21,

    .spawn_center_tx = 16,
    .spawn_center_ty = 9,
};

static const ShaiaTileType dungeon_stage_003_raw[] = {
    B,B,B,B,B,B,B,B,B,B,  B,B,B,B,B,B,B,B,B,B,
    B,B,B,O,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,O,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,O,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,O,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,O,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,B,B,R,r,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,  // 12x Rows, not 10x btw -.-

    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,C,C,  C,C,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,C,C,  C,C,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,C,C,  C,C,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,C,C,  C,C,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,C,C,  C,C,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,C,C,  C,C,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,C,C,  C,C,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,C,C,  C,C,O,O,O,O,B,B,B,B,

    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,

    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,

    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,

    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,

    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,

    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,B,B,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,

    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,B,B,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,B,B,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,l,L,B,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,l,L,B,B,B,B,B,B,B,

    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,R,r,O,O,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,B,B,R,r,O,O,  O,O,O,O,O,O,B,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,O,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,O,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,O,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,O,B,B,B,
    B,B,B,B,O,O,O,O,O,O,  O,O,O,O,O,O,O,B,B,B,
    B,B,B,B,B,B,B,B,B,B,  B,B,B,B,B,B,B,B,B,B,
    B,B,B,B,B,B,B,B,B,B,  B,B,B,B,B,B,B,B,B,B,

};

static const ShaiaMapData dungeon_stage_003 = {
    .width  = 20,
    .height = 120,
    .tiles  = dungeon_stage_003_raw,

    .spawn_left_tx  = 5,
    .spawn_left_ty  = 5,

    .spawn_right_tx =  15,
    .spawn_right_ty =  117,

    .spawn_center_tx =  10,
    .spawn_center_ty =  117,
};


static const ShaiaTileType dungeon_stage_004_raw[] = {
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W, W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O, O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O, O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O, O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O, O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,W,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O, O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O, O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,S,O,O,O,O,  O,O,O,c,C,O,O,O, O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,l,L,  B,B,B,B,B,c,c,c,c,c,  C,C,C,C,C,S,R,r,O,O,  O,O,S,O,O,O,O,O,O,O,  O,c,O,O,O,O,O,O, c,O,O,c,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,l,L,S,S,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,S,S,S,R,r,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O, O,O,O,O,O,O,O,O,O,O,  O,l,L,C,C,C,C,C,C,C,  C,C,C,C,C,C,C,R,r,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,C,C,C,C,C,C,C,C,C,  C,C,C,C,C,C,C,C, C,C,C,C,C,C,C,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W, W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W
};

static const ShaiaMapData dungeon_stage_004 = {
    .width  = 96,
    .height = 12,
    .tiles  = dungeon_stage_004_raw,

    .spawn_left_tx  = 5,
    .spawn_left_ty  = 9,

    .spawn_right_tx = 90,
    .spawn_right_ty = 9,

    .spawn_center_tx = 32,
    .spawn_center_ty = 9,
};

static const ShaiaTileType dungeon_stage_005_raw[] = {
    W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,O,O,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,W,
    W,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,W,
    W,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,W,
    W,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,W,
    W,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,B,B,W,
    W,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,O,O,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,B,B,W,
    W,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,B,B,W,
    W,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,O,O,O,O,O,l,L,B,B,B,B,R,r,O,O,O,O,O,O,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,B,B,B,B,B,B,O,O,O,O,O,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,B,B,B,B,O,O,O,O,O,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,B,B,O,O,O,O,O,O,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,x,x,x,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,O,O,O,O,O,B,B,B,B,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,O,O,O,O,O,B,B,B,B,B,B,B,O,O,O,O,O,B,B,B,B,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,O,O,O,O,O,B,B,B,B,B,B,B,B,B,O,O,O,O,B,B,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,O,O,O,O,O,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,O,O,O,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,O,O,O,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,O,O,O,O,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,O,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,O,O,O,O,O,O,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,O,O,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,O,O,O,O,O,O,O,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,B,B,W,
    W,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,W,
    W,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,W,
    W,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,B,B,B,B,B,B,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,l,L,B,B,B,B,W,
    W,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,l,L,B,B,B,B,B,B,B,B,W,
    W,B,B,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,l,L,B,B,B,B,B,R,r,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,l,L,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,O,O,O,O,O,O,O,l,L,B,B,R,r,O,O,O,O,O,O,O,O,l,L,B,B,B,B,R,r,O,O,O,O,O,O,O,O,O,O,O,O,l,L,B,B,B,B,B,B,B,B,B,B,R,r,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,l,L,B,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,O,O,O,O,O,l,L,B,B,B,B,B,B,R,r,O,O,l,L,B,B,B,B,B,B,B,B,B,B,B,B,R,r,O,O,O,O,O,O,l,L,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,R,r,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,O,l,L,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,W,
    W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W
};

static const ShaiaMapData dungeon_stage_005 = {
    .width  = 100,
    .height = 50,
    .tiles  = dungeon_stage_005_raw,
    .spawn_left_tx   = 3,
    .spawn_left_ty   = 46,
    .spawn_right_tx  = 86,
    .spawn_right_ty  = 41,
    .spawn_center_tx = 50,
    .spawn_center_ty = 43,
};





// FOREST MAPS
static const ShaiaTileType forest_stage_000_raw[] = {
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W
};

static const ShaiaMapData forest_stage_000 = {
    .width  = 48,
    .height = 12,
    .tiles  = forest_stage_000_raw,

    .spawn_left_tx  = 5,
    .spawn_left_ty  = 9,

    .spawn_right_tx = 42,
    .spawn_right_ty = 9,

    .spawn_center_tx = 16,
    .spawn_center_ty = 9,
};

static const ShaiaTileType forest_stage_001_raw[] = {
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,O,  O,O,O,O,O,W,W,W,
    W,W,W,O,O,O,O,O,O,O,  O,O,O,O,O,O,O,O,O,s,  s,s,s,s,s,s,s,s,s,s,  s,s,s,s,s,s,s,s,s,s,  s,O,O,O,O,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,
    W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W,W,W,  W,W,W,W,W,W,W,W
};

static const ShaiaMapData forest_stage_001 = {
    .width  = 48,
    .height = 12,
    .tiles  = forest_stage_001_raw,

    .spawn_left_tx  = 5,
    .spawn_left_ty  = 9,

    .spawn_right_tx = 42,
    .spawn_right_ty = 9,

    .spawn_center_tx = 16,
    .spawn_center_ty = 9,
};

#undef O
#undef W
#undef C
#undef S
#undef B
#undef c
#undef l
#undef L
#undef r
#undef R
#undef x

const ShaiaMapData* shaia_load_stage(int stage) {
    switch (stage) {
        case DUNGEON_STAGE_000: return &dungeon_stage_000;
        case DUNGEON_STAGE_001: return &dungeon_stage_001;
        case DUNGEON_STAGE_002: return &dungeon_stage_002;
        case DUNGEON_STAGE_003: return &dungeon_stage_003;
        case DUNGEON_STAGE_004: return &dungeon_stage_004;
        case DUNGEON_STAGE_005: return &dungeon_stage_005;

        case FOREST_STAGE_000:  return &forest_stage_000;
        case FOREST_STAGE_001:  return &forest_stage_001;

        default: return NULL;
    }
}


// house_editor.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "house_editor.h"
#include "tile.h"
#include "cave.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern CaveTileMapping cave_mappings[];     // Mapping array defined in cave.c
extern size_t cave_mappings_size;           // Size of the array defined in cave.c

#define ARRAY_SIZE(arr) (sizeof(arr) / (sizeof((arr)[0]) ? sizeof((arr)[0]) : 1))

#undef A
#undef a
#undef B
#undef b
#undef l
#undef r
#undef C
#undef j
#undef J
#undef L
#undef Q
#undef w
#undef Z
#undef X
#undef O

#undef S
#undef s

#undef z
#undef T
#undef f
#undef h
#undef g
#undef Y
#undef U
#undef V
#undef e

#undef G
#undef F
#undef H
#undef M
#undef D
#undef W
#undef R

// 🏠 Handcrafted house layout
#define A 'A'  // Floor
#define a 'a'  // Floor alt
#define B 'B'  // Wall lower top
#define b 'b'  // Wall lower bottom
#define l 'l'  // Wall lower bottom left
#define r 'r'  // Wall lower bottom right
#define C 'C'  // Wall upper top
#define j 'j'  // Wall upper bottom
#define J 'J'  // Wall upper passable
#define L 'L'  // Wall upper left/right
#define Q 'Q'  // Wall upper corner TL
#define w 'w'  // Wall upper corner TR
#define Z 'Z'  // Wall upper corner BL
#define X 'X'  // Wall upper corner BR
#define O 'O'  // Door

#define S 'S'  // Stairs up
#define s 's'  // Stairs down

#define z 'z'  // Roof centre
#define T 'T'  // Roof top
#define f 'f'  // Roof bottom
#define h 'h'  // Roof left
#define g 'g'  // Roof right
#define Y 'Y'  // Roof corner TL
#define U 'U'  // Roof corner TR
#define V 'V'  // Roof corner BL
#define e 'e'  // Roof corner BR

#define G 'G' // Grass (fallback)
#define F 'F'
#define H 'H'
#define M 'M'
#define D 'D'
#define W 'W'
#define R 'R'

static HouseTileMapping house_mappings[] = {
    { A, HOUSE_FLOOR, {
        {
            { {147, false, false}, {147, false, false}, {147, false, false} },
            { {147, false, false}, {147, false, false}, {147, false, false} },
            { {147, false, false}, {147, false, false}, {147, false, false} }
        }
    }},

    { a, HOUSE_FLOOR_ALT, {
        {
            { {163, false, false}, {163, false, false}, {163, false, false} },
            { {163, false, false}, {163, false, false}, {163, false, false} },
            { {163, false, false}, {163, false, false}, {163, false, false} }
        }
    }},

    { B, HOUSE_WALL_LOWER_TOP, {   //TODO Ziegelsteine pro TILE abwechseln & evlt. 90° drehen! ->  HOUSE_WALL_LOWER_TOP_ALT ?
        {
            { {176, false, false}, {177, false, false}, {178, false, false} },
            { {160, false, false}, {161, false, false}, {162, false, false} },
            { {176, false, false}, {177, false, false}, {178, false, false} }
        }
    }},

    { b, HOUSE_WALL_LOWER_BOTTOM, {     //TODO Ziegelsteine an den Ecken abwechseln!
        {
            { {69, false, false}, {69, false, false}, {69, false, false} },
            { {69, false, false}, {69, false, false}, {69, false, false} },
            { {187, false, false}, {187, false, false}, {187, false, false} }
        }
    }},

    { l, HOUSE_WALL_LOWER_BOTTOM_LEFT, {
        {
            { {192, false, false}, {193, false, false}, {69, false, false} },
            { {201, true, false}, {69, false, false}, {69, false, false} },
            { {203, false, false}, {204, false, false}, {187, false, false} }
        }
    }},

    { r, HOUSE_WALL_LOWER_BOTTOM_RIGHT, {
        {
            { {69, false, false}, {193, true, false}, {192, true, false} },
            { {69, false, false}, {69, false, false}, {201, false, false} },
            { {187, false, false}, {204, true, false}, {203, true, false} }
        }
    }},

    { C, HOUSE_WALL_UPPER_TOP, { // NOTE 4x SUB_TILE version
        {
            { {129, false, false}, {129, false, false}, {129, false, false} },
            { {129, false, true}, {129, false, true}, {129, false, true} },
            { {160, false, false}, {161, false, false}, {162, false, false} },
        }
    }},

    { j, HOUSE_WALL_UPPER_BOTTOM, {
        {
            { {129, true, false}, {129, true, false}, {129, true, false} },
            { {129, false, true}, {129, false, true}, {129, false, true} },
            { {69, false, false}, {69, false, false}, {69, false, false} }
        }
    }},

    { 'J', HOUSE_WALL_UPPER_PASSABLE, { // NOTE: a Doorbeam basically, similar to HOUSE_WALL_UPPER_BOTTOM, but does not block movement!
        {
            { {129, true, false}, {129, true, false}, {129, true, false} },
            { {129, false, true}, {129, false, true}, {129, false, true} },
            { {69, false, false}, {69, false, false}, {69, false, false} }
        }
    }},

    { L, HOUSE_WALL_UPPER_LEFT_OR_RIGHT, { // NOTE = fine!
        {
            { {144, false, false}, {5, false, false}, {144, true, false} },
            { {144, false, false}, {5, false, false}, {144, true, false} },
            { {144, false, false}, {5, false, false}, {144, true, false} }
        }
    }},

    { Q, HOUSE_WALL_UPPER_CORNER_TOP_LEFT, { // NOTE 4x SUB_TILE version
        {
            { {128, false, false}, {129, false, false}, {129, false, false} },
            { {144, false, false}, {5, false, false}, {112, true, false} },
            { {144, false, false}, {5, false, false}, {144, true, false} }
        }
    }},

    { w, HOUSE_WALL_UPPER_CORNER_TOP_RIGHT, {
        {
            { {129, false, false}, {129, false, false}, {128, true, false} },
            { {112, false, false}, {5, false, false}, {144, true, false} },
            { {144, false, false}, {5, false, false}, {144, true, false} }
        }
    }},

    { Z, HOUSE_WALL_UPPER_CORNER_BOTTOM_LEFT, {
        {
            { {144, false, false}, {5, false, false}, {112, true, true} },
            { {128, false, true}, {129, false, true}, {129, false, true} },
            { {201, true, false}, {69, false, false}, {69, false, false} }
        }
    }},

    { X, HOUSE_WALL_UPPER_CORNER_BOTTOM_RIGHT, {
        {
            { {112, false, true}, {5, false, false}, {144, true, false} },
            { {129, false, true}, {129, false, true}, {128, true, true} },
            { {69, false, false}, {69, false, false}, {201, false, false} }
        }
    }},

    { O, HOUSE_DOOR, {
        {
            { {148, false, false}, {149, false, false}, {148, true, false} },
            { {196, false, false}, {197, false, false}, {196, true, false} },
            { {180, false, false}, {181, false, false}, {180, true, false} }
        }
    }},

    { S, STAIR_UP, {
        {
            { {208, false, false}, {209, false, false}, {210, false, false} },
            { {224, false, false}, {225, false, false}, {226, false, false} },
            { {240, false, false}, {241, false, false}, {242, false, false} }
        }
    }},

    { s, STAIR_DOWN, {
        {
            { {211, false, false}, {212, false, false}, {213, false, false} },
            { {227, false, false}, {228, false, false}, {229, false, false} },
            { {243, false, false}, {244, false, false}, {245, false, false} }
        }
    }},

    { z, HOUSE_ROOF_CENTRE, {
        {
            { {138, false, false}, {139, false, false}, {138, false, false} },  //TODO make Roof pretty; dont forget the "8px Blend TILE in house.c"
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} }
        }
    }},


    { T, HOUSE_ROOF_TOP, {
        {
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} }
        }
    }},

    { f, HOUSE_ROOF_BOTTOM, {
        {
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} }
        }
    }},

    { h, HOUSE_ROOF_LEFT, {
        {
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} }
        }
    }},

    { g, HOUSE_ROOF_RIGHT, {
        {
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} }
        }
    }},

    { Y, HOUSE_ROOF_CORNER_TOP_LEFT, {
        {
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} }
        }
    }},

    { U, HOUSE_ROOF_CORNER_TOP_RIGHT, {
        {
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} }
        }
    }},

    { V, HOUSE_ROOF_CORNER_BOTTOM_LEFT, {
        {
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} }
        }
    }},

    { e, HOUSE_ROOF_CORNER_BOTTOM_RIGHT, {
        {
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} },
            { {138, false, false}, {139, false, false}, {138, false, false} }
        }
    }},

};

// 🏠 Symbolic handcrafted layout
const char handcrafted_house_grid[HOUSE_EDITOR_CHUNK_SIZE][HOUSE_EDITOR_CHUNK_SIZE] = {

    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, H, H, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, H, H, H, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, H, H, H, M, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, H, H, M, M, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, H, H, M, M, G, G, G, F, G, G, G, G, G, G, G, G, G, G, H, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, G, G, G, F, F, F, G, G, G, G, G, G, G, G, H, H, H, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, G, G, F, F, F, G, G, G, G, G, G, G, G, G, H, H, H, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, G, G, F, F, Q, C, C, C, C, C, w, G, G, G, H, H, H, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, G, G, F, G, L, B, B, B, B, B, L, G, G, G, M, H, H, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, G, G, G, G, G, L, s, A, A, A, A, L, G, G, M, M, H, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, L, A, A, A, A, A, L, G, G, M, M, H, G, G, G, G, G, G, G, G, R },
    { G, G, G, G, G, G, G, G, G, G, G, L, A, A, A, A, A, L, G, G, G, G, G, G, G, G, G, G, F, G, G, R },
    { G, G, G, G, G, G, G, G, G, G, G, L, A, A, A, A, A, L, G, G, G, G, G, G, G, G, G, F, F, F, G, R },
    { G, G, G, G, G, G, G, G, G, G, G, L, A, A, A, A, A, L, G, G, G, G, W, W, G, G, G, F, F, F, G, R },
    { G, G, G, G, G, G, G, G, G, G, G, Z, j, j, J, j, j, X, G, G, G, W, W, W, G, G, G, F, F, G, G, R },
    { G, G, G, G, G, G, G, G, G, G, G, l, b, r, O, l, b, r, G, G, G, W, W, G, G, G, G, G, G, G, G, R },
    { G, G, G, G, G, G, G, G, H, H, G, G, G, G, R, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, R },
    { G, G, G, G, G, G, G, H, H, H, H, F, G, G, R, R, R, R, R, R, R, R, R, R, R, R, R, R, R, R, R, R },
    { G, G, G, G, G, G, G, H, H, H, H, F, F, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, H, H, F, F, F, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, F, F, F, G, G, D, G, G, G, H, H, H, H, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, F, G, G, G, D, D, G, G, G, H, H, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, D, D, D, D, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, D, D, D, D, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, D, D, D, G, G, G, G, F, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, F, F, F, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, F, F, F, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, F, G, G, G, G, G, G, G, G, G, G }

};

const char handcrafted_basement_grid[HOUSE_EDITOR_CHUNK_SIZE][HOUSE_EDITOR_CHUNK_SIZE] = {

    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, Q, C, C, C, C, C, w, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, L, B, B, B, B, B, L, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, L, A, A, A, A, A, L, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, L, A, A, A, A, A, L, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, L, A, A, A, A, S, L, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, L, A, A, A, A, A, L, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, L, A, A, A, A, A, L, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, Z, j, j, j, j, j, X, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, M, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, D, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, D, D, D, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, D, D, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G },
    { G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G, G }

};

#undef A
#undef a
#undef B
#undef b
#undef l
#undef r
#undef C
#undef j
#undef J
#undef L
#undef Q
#undef w
#undef Z
#undef X
#undef O

#undef S
#undef s

#undef z
#undef T
#undef f
#undef h
#undef g
#undef Y
#undef U
#undef V
#undef e

#undef G
#undef F
#undef H
#undef M
#undef D
#undef W
#undef R

// 🖼️ Get default visual for a house tile type
void chunk_get_default_house_visual(HouseTileType type, TileVisual* visual) {
    for (size_t i = 0; i < ARRAY_SIZE(house_mappings); i++) {
    //for (size_t i = 0; i < sizeof(house_mappings)/sizeof(house_mappings[0]); i++) {
        if (house_mappings[i].type == type) {
            *visual = house_mappings[i].visual;
            return;
        }
    }
    house_get_default_visual(visual);
}

static bool get_tile_from_char(char c,
                               EditorTile* out_tile,
                               const CaveTileMapping* cave_map,
                               size_t cave_map_size) {
    switch (c) {
        case 'G': out_tile->kind = TILE_TERRAIN; out_tile->data.terrain = TERRAIN_GRASS; return true;
        case 'W': out_tile->kind = TILE_TERRAIN; out_tile->data.terrain = TERRAIN_WATER; return true;
        case 'R': out_tile->kind = TILE_TERRAIN; out_tile->data.terrain = TERRAIN_ROAD; return true;
        case 'M': out_tile->kind = TILE_TERRAIN; out_tile->data.terrain = TERRAIN_MOUNTAIN; return true;
        case 'F': out_tile->kind = TILE_TERRAIN; out_tile->data.terrain = TERRAIN_FOREST; return true;
        case 'D': out_tile->kind = TILE_TERRAIN; out_tile->data.terrain = TERRAIN_DESERT; return true;
        case 'H': out_tile->kind = TILE_TERRAIN; out_tile->data.terrain = TERRAIN_HILL; return true;
        default:
            // 🏠 Check house tile mappings
            for (size_t i = 0; i < sizeof(house_mappings) / sizeof(house_mappings[0]); i++) {
                if (house_mappings[i].c == c) {
                    out_tile->kind = TILE_HOUSE;
                    out_tile->data.house.house_type = house_mappings[i].type;
                    out_tile->data.house.tagged_visual.visual = house_mappings[i].visual;
                    out_tile->data.house.tagged_visual.source = VISUAL_SOURCE_HOUSE;
                    return true;
                }
            }

            // 🕳️ Check cave tile mappings
            for (size_t i = 0; i < cave_map_size; i++) {
                if (cave_map[i].c == c) {
                    out_tile->kind = TILE_HOUSE;
                    out_tile->data.house.house_type = cave_tile_to_warp_type(cave_map[i].type);

                    out_tile->data.house.tagged_visual.visual = cave_map[i].visual;
                    out_tile->data.house.tagged_visual.source = VISUAL_SOURCE_CAVE;
                    return true;
                }
            }

            // 🚫 Fallback to default terrain
            printf("Warning: Invalid tile char '%c', using default grass\n", c);
            out_tile->kind = TILE_TERRAIN;
            out_tile->data.terrain = TERRAIN_GRASS;
            return false;
    }
}

// 💾 Save to character grid
void chunk_save_to_chars(const EditorChunk* chunk, char grid[HOUSE_EDITOR_CHUNK_SIZE][HOUSE_EDITOR_CHUNK_SIZE]) {
    if (!chunk) return;

    for (int y = 0; y < HOUSE_EDITOR_CHUNK_SIZE; y++) {
        for (int x = 0; x < HOUSE_EDITOR_CHUNK_SIZE; x++) {
            EditorTile tile = chunk->tiles[y][x];
            char c = '?';

            if (tile.kind == TILE_TERRAIN) {
                switch (tile.data.terrain) {
                    case TERRAIN_GRASS:    c = 'G'; break;
                    case TERRAIN_WATER:    c = 'W'; break;
                    case TERRAIN_ROAD:     c = 'R'; break;
                    case TERRAIN_MOUNTAIN: c = 'M'; break;
                    case TERRAIN_FOREST:   c = 'F'; break;
                    case TERRAIN_DESERT:   c = 'D'; break;
                    case TERRAIN_HILL:     c = 'H'; break;
                    default:               c = '?'; break;
                }
            } else if (tile.kind == TILE_HOUSE) {
                //for (size_t i = 0; i < sizeof(house_mappings)/sizeof(house_mappings[0]); i++) {
                for (size_t i = 0; i < ARRAY_SIZE(house_mappings); i++) {

                    if (house_mappings[i].type == tile.data.house.house_type) {
                        c = house_mappings[i].c;
                        break;
                    }
                }
            }

            grid[y][x] = c;
        }
    }
}

// 🧩 Load from character grid with debug logging
bool chunk_load_from_chars(EditorChunk* chunk, const char grid[HOUSE_EDITOR_CHUNK_SIZE][HOUSE_EDITOR_CHUNK_SIZE]) {
    if (!chunk) return false;

    bool success = true;

    for (int y = 0; y < HOUSE_EDITOR_CHUNK_SIZE; y++) {
        for (int x = 0; x < HOUSE_EDITOR_CHUNK_SIZE; x++) {
            char c = grid[y][x];
            if (!get_tile_from_char(c, &chunk->tiles[y][x], cave_mappings, cave_mappings_size)) {
                printf("⚠️ Invalid tile char '%c' at (%d, %d) — defaulting to grass\n", c, x, y);
                success = false;
            }
        }
    }

    if (!success) {
        printf("❌ chunk_load_from_chars() failed — grid contains invalid characters\n");
    } else {
        printf("✅ chunk_load_from_chars() succeeded — all characters parsed\n");
    }

    return success;
}

void chunk_apply_to_house(const EditorChunk* chunk, House* house, int offset_x, int offset_y) {
    if (!chunk || !house) return;

    for (int y = 0; y < HOUSE_EDITOR_CHUNK_SIZE; y++) {
        for (int x = 0; x < HOUSE_EDITOR_CHUNK_SIZE; x++) {
            EditorTile tile = chunk->tiles[y][x];
            if (tile.kind != TILE_HOUSE) continue;

            int wx = offset_x + x;
            int wy = offset_y + y;
            HouseTileType type = tile.data.house.house_type;
            TaggedVisual tagged = tile.data.house.tagged_visual;

            // 🏠 Route roof tiles to roof_tiles array
            if (type >= HOUSE_ROOF_CENTRE && type <= HOUSE_ROOF_CORNER_BOTTOM_RIGHT) {
                house_add_roof_tile(house, wx, wy, type, &tagged.visual);
            } else {
                house_add_tile(house, wx, wy, type, &tagged.visual, tagged.source);  // ✅ FIXED
            }
        }
    }
}

// 🏞️ Apply terrain tiles from editor chunk to world terrain
void chunk_apply_to_terrain(const EditorChunk* editor_chunk, int offset_x, int offset_y) {
    if (!editor_chunk) return;

    for (int y = 0; y < HOUSE_EDITOR_CHUNK_SIZE; y++) {
        for (int x = 0; x < HOUSE_EDITOR_CHUNK_SIZE; x++) {
            EditorTile tile = editor_chunk->tiles[y][x];
            if (tile.kind != TILE_TERRAIN) continue;

            int world_x = offset_x + x;
            int world_y = offset_y + y;

            Tile* t = get_tile(world_x, world_y);
            if (t) {
                TerrainType terrain = tile.data.terrain;
                t->terrain_type = terrain;
                t->movement_cost = MOVEMENT_COSTS[terrain];
                t->dirty = true;
            }
        }
    }
}

bool chunk_validate_house(const EditorChunk* chunk) {
    if (!chunk) return false;

    bool has_entry = false;
    for (int y = 0; y < HOUSE_EDITOR_CHUNK_SIZE; y++) {
        for (int x = 0; x < HOUSE_EDITOR_CHUNK_SIZE; x++) {
            EditorTile tile = chunk->tiles[y][x];
            if (tile.kind == TILE_HOUSE &&
                tile.data.house.house_type == HOUSE_FLOOR) {
                has_entry = true;
            break;
                }
        }
        if (has_entry) break;
    }

    if (!has_entry) {
        printf("Validation error: No HOUSE_FLOOR tile found\n");
        return false;
    }

    return true;
}

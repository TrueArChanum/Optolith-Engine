
//  terrain_types.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "terrain_types.h"

// 🧭 Movement cost table for each terrain type
const int MOVEMENT_COSTS[TERRAIN_COUNT] = {
    100, // GRASS
    225, // FOREST
    250, // HILL
    255, // MOUNTAIN    NOTE: 255=impassable
    100, // ROAD
    255, // WATER
    120  // DESERT
};

// 🧱 Default subtile templates for rendering
const TileTemplate terrain_templates[TERRAIN_COUNT] = {
    { .subtiles = { {43, 43, 43}, {43, 43, 43}, {43, 43, 43} } },             // GRASS
    { .subtiles = { {3, 4, 5}, {19, 20, 21}, {35, 36, 37} } },                // FOREST
    { .subtiles = { {0, 1, 2}, {16, 17, 18}, {32, 33, 34} } },                // HILL
    { .subtiles = { {106, 107, 108}, {122, 123, 124}, {138, 139, 140} } },    // MOUNTAIN
    { .subtiles = { {93, 93, 93}, {93, 93, 93}, {93, 93, 93} } },             // ROAD
    { .subtiles = { {78, 78, 78}, {78, 78, 78}, {78, 78, 78} } },             // WATER
    { .subtiles = { {44, 44, 44}, {44, 44, 44}, {44, 44, 44} } }              // DESERT
};

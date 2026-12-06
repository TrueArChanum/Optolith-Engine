

// TODO the NEW Desert should blend into ROAD not the other way round (looks bad);  fix Desert+Water blending; looks terrible!


// TODO 🅰️ Corner Blending – The Tricky One
// TODO 🅱️ Cross-Terrain Blend Expansion – The Gruntwork

// TODO
// ⛰️ MOUNTAIN only Blend with Water -> NOTE Spritesheet 16 needed! SKIP!
// ⛰️ WATER Blend cant blend (e.g. not with Mountain, nor Forest, nor Desert) not needed? Road blend alrdy done!
// ⛰️ DESERT Blend probably not needed?...

// terrain_blending.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "terrain_blending.h"
#include <string.h>

void load_blend_templates(void) {
    // Reserved for dynamic loading/extensions
}
// 🎯 Dispatcher
const TileTemplate* get_blend_template(TerrainType center, TerrainType context[3][3]) {
    switch (center) {
        case TERRAIN_GRASS:
            return get_grass_blend_template(context);

        case TERRAIN_FOREST:
            return get_forest_blend_template(context);

        case TERRAIN_HILL:
            return get_hill_blend_template(context);

        case TERRAIN_MOUNTAIN:
            // You can implement this as needed
            // return get_mountain_blend_template(context);
            break;

        case TERRAIN_DESERT:
            return get_desert_blend_template(context);
            break;

            // Future types:
            // case TERRAIN_WATER:
            // case TERRAIN_DESERT:
            // etc.

        default:
            return NULL;
    }

    return NULL;
}

//
// 🟩 GRASS Blend
// logic is top-down, so the first matching condition wins!
// Suggested Order for Blend Logic:
// Fully surrounded
// 3-flank blends
// Corner blends (dual flanks)
// Vertical/horizontal blends
// Single-direction blends
// Fallback/default
const TileTemplate* get_grass_blend_template(TerrainType context[3][3]) {
    // FOREST adjacency
    bool forest_left   = (context[1][0] == TERRAIN_FOREST);
    bool forest_right  = (context[1][2] == TERRAIN_FOREST);
    bool forest_top    = (context[0][1] == TERRAIN_FOREST);
    bool forest_bottom = (context[2][1] == TERRAIN_FOREST);

    // 🎯 Fully surrounded by forest
    if (forest_left && forest_right && forest_top && forest_bottom) {
        static TileTemplate encased_blend = { .subtiles = {
            {85, 81, 36},
            {31, 43, 29},
            {48, 49, 50}
        }};
        return &encased_blend;
    }

    // 🌲 3-flank forest blends
    if (forest_top && forest_left && forest_bottom && !forest_right) {
        static TileTemplate forest_three_flank_left = { .subtiles = {
            {85, 81, 43},
            {31, 43, 43},
            {48, 49, 43}
        }};
        return &forest_three_flank_left;
    }

    if (forest_top && forest_right && forest_bottom && !forest_left) {
        static TileTemplate forest_three_flank_right = { .subtiles = {
            {43, 81, 85},
            {43, 43, 29},
            {43, 49, 48}
        }};
        return &forest_three_flank_right;
    }

    if (forest_left && forest_right && forest_top && !forest_bottom) {
        static TileTemplate forest_three_flank_top = { .subtiles = {
            {85, 81, 36},
            {31, 43, 29},
            {43, 43, 43}
        }};
        return &forest_three_flank_top;
    }

    if (forest_left && forest_right && forest_bottom && !forest_top) {
        static TileTemplate forest_three_flank_bottom = { .subtiles = {
            {43, 43, 43},
            {31, 43, 29},
            {48, 49, 50}
        }};
        return &forest_three_flank_bottom;
    }

    // 🧩 Corner edge cases (dual flanks)
    if (forest_top && forest_left) {
        static TileTemplate top_left_corner_blend = { .subtiles = {
            {45, 46, 47},
            {31, 43, 43},
            {47, 43, 43}
        }};
        return &top_left_corner_blend;
    }

    if (forest_top && forest_right) {
        static TileTemplate top_right_corner_blend = { .subtiles = {
            {45, 46, 47},
            {43, 43, 29},
            {43, 43, 45}
        }};
        return &top_right_corner_blend;
    }

    if (forest_bottom && forest_left) {
        static TileTemplate bottom_left_corner_blend = { .subtiles = {
            {15, 43, 43},
            {31, 43, 43},
            {13, 14, 15}
        }};
        return &bottom_left_corner_blend;
    }

    if (forest_bottom && forest_right) {
        static TileTemplate bottom_right_corner_blend = { .subtiles = {
            {43, 43, 13},
            {43, 43, 29},
            {13, 14, 15}
        }};
        return &bottom_right_corner_blend;
    }

    // 🌲 Forest blends
    if (forest_top && forest_bottom) {
        static TileTemplate vertical_blend = { .subtiles = {
            {45, 46, 47},
            {43, 43, 43},
            {13, 14, 15}
        }};
        return &vertical_blend;
    }

    if (forest_left && forest_right) {
        static TileTemplate horizontal_blend = { .subtiles = {
            {15, 43, 13},
            {31, 43, 29},
            {47, 43, 45}
        }};
        return &horizontal_blend;
    }

    if (forest_top) {
        static TileTemplate top_blend = { .subtiles = {
            {45, 46, 47},
            {43, 43, 43},
            {43, 43, 43}
        }};
        return &top_blend;
    }

    if (forest_bottom) {
        static TileTemplate bottom_blend = { .subtiles = {
            {43, 43, 43},
            {43, 43, 43},
            {13, 14, 15}
        }};
        return &bottom_blend;
    }

    if (forest_left) {
        static TileTemplate left_blend = { .subtiles = {
            {15, 43, 43},
            {31, 43, 43},
            {47, 43, 43}
        }};
        return &left_blend;
    }

    if (forest_right) {
        static TileTemplate right_blend = { .subtiles = {
            {43, 43, 13},
            {43, 43, 29},
            {43, 43, 45}
        }};
        return &right_blend;
    }

    // HILL adjacency
    bool hill_left   = (context[1][0] == TERRAIN_HILL);
    bool hill_right  = (context[1][2] == TERRAIN_HILL);
    bool hill_top    = (context[0][1] == TERRAIN_HILL);
    bool hill_bottom = (context[2][1] == TERRAIN_HILL);


    // 🎯 Fully surrounded by hill
    if (hill_left && hill_right && hill_top && hill_bottom) {
        static TileTemplate hill_encased_blend = { .subtiles = {
            {89, 90, 91},
            {76, 43, 71},
            {55, 56, 57}
        }};
        return &hill_encased_blend;
    }

    // 🌄 3-flank hill blends
    if (hill_top && hill_left && hill_bottom && !hill_right) {
        static TileTemplate hill_three_flank_left = { .subtiles = {
            {89, 90, 43},
            {76, 43, 43},
            {55, 56, 43}
        }};
        return &hill_three_flank_left;
    }

    if (hill_top && hill_right && hill_bottom && !hill_left) {
        static TileTemplate hill_three_flank_right = { .subtiles = {
            {43, 90, 91},
            {43, 43, 71},
            {43, 56, 57}
        }};
        return &hill_three_flank_right;
    }

    if (hill_left && hill_right && hill_top && !hill_bottom) {
        static TileTemplate hill_three_flank_top = { .subtiles = {
            {89, 90, 91},
            {76, 43, 71},
            {43, 43, 43}
        }};
        return &hill_three_flank_top;
    }

    if (hill_left && hill_right && hill_bottom && !hill_top) {
        static TileTemplate hill_three_flank_bottom = { .subtiles = {
            {43, 43, 43},
            {76, 43, 71},
            {55, 56, 57}
        }};
        return &hill_three_flank_bottom;
    }

    // 🧩 Hill corner edge cases (dual flanks)
    if (hill_top && hill_left) {
        static TileTemplate hill_top_left_corner = { .subtiles = {
            {89, 90, 91},
            {76, 43, 43},
            {92, 43, 43}
        }};
        return &hill_top_left_corner;
    }

    if (hill_top && hill_right) {
        static TileTemplate hill_top_right_corner = { .subtiles = {
            {89, 90, 91},
            {43, 43, 71},
            {43, 43, 87}
        }};
        return &hill_top_right_corner;
    }

    if (hill_bottom && hill_left) {
        static TileTemplate hill_bottom_left_corner = { .subtiles = {
            {60, 43, 43},
            {76, 43, 43},
            {55, 56, 57}
        }};
        return &hill_bottom_left_corner;
    }

    if (hill_bottom && hill_right) {
        static TileTemplate hill_bottom_right_corner = { .subtiles = {
            {43, 43, 55},
            {43, 43, 71},
            {55, 56, 57}
        }};
        return &hill_bottom_right_corner;
    }

    // 🌄 Hill blends
    if (hill_top && hill_bottom) {
        static TileTemplate hill_vertical = { .subtiles = {
            {89, 90, 91},
            {43, 43, 43},
            {55, 56, 57}
        }};
        return &hill_vertical;
    }

    if (hill_left && hill_right) {
        static TileTemplate hill_horizontal = { .subtiles = {
            {60, 43, 55},
            {76, 43, 71},
            {92, 43, 87}
        }};
        return &hill_horizontal;
    }

    if (hill_top) {
        static TileTemplate hill_top_blend = { .subtiles = {
            {89, 90, 91},
            {43, 43, 43},
            {43, 43, 43}
        }};
        return &hill_top_blend;
    }

    if (hill_bottom) {
        static TileTemplate hill_bottom_blend = { .subtiles = {
            {43, 43, 43},
            {43, 43, 43},
            {55, 56, 57}
        }};
        return &hill_bottom_blend;
    }

    if (hill_left) {
        static TileTemplate hill_left_blend = { .subtiles = {
            {60, 43, 43},
            {76, 43, 43},
            {92, 43, 43}
        }};
        return &hill_left_blend;
    }

    if (hill_right) {
        static TileTemplate hill_right_blend = { .subtiles = {
            {43, 43, 55},
            {43, 43, 71},
            {43, 43, 87}
        }};
        return &hill_right_blend;
    }

    //MOUNTAIN adjacency
    bool mountain_left   = (context[1][0] == TERRAIN_MOUNTAIN);
    bool mountain_right  = (context[1][2] == TERRAIN_MOUNTAIN);
    bool mountain_top    = (context[0][1] == TERRAIN_MOUNTAIN);
    bool mountain_bottom = (context[2][1] == TERRAIN_MOUNTAIN);

    // 🎯 Fully surrounded by mountain
    if (mountain_left && mountain_right && mountain_top && mountain_bottom) {
        static TileTemplate mountain_encased_blend = { .subtiles = {
            {255, 255, 254},
            {233, 43, 170},
            {144, 243, 244}
        }};
        return &mountain_encased_blend;
    }

    // ⛰️ 3-flank mountain blends
    if (mountain_top && mountain_left && mountain_bottom && !mountain_right) {
        static TileTemplate mountain_three_flank_left = { .subtiles = {
            {255, 255, 43},
            {233, 43, 43},
            {144, 243, 43}
        }};
        return &mountain_three_flank_left;
    }

    if (mountain_top && mountain_right && mountain_bottom && !mountain_left) {
        static TileTemplate mountain_three_flank_right = { .subtiles = {
            {43, 255, 254},
            {43, 43, 170},
            {43, 243, 244}
        }};
        return &mountain_three_flank_right;
    }

    if (mountain_left && mountain_right && mountain_top && !mountain_bottom) {
        static TileTemplate mountain_three_flank_top = { .subtiles = {
            {255, 255, 254},
            {233, 43, 170},
            {43, 43, 43}
        }};
        return &mountain_three_flank_top;
    }

    if (mountain_left && mountain_right && mountain_bottom && !mountain_top) {
        static TileTemplate mountain_three_flank_bottom = { .subtiles = {
            {43, 43, 43},
            {233, 43, 170},
            {144, 243, 244}
        }};
        return &mountain_three_flank_bottom;
    }

    // 🧩 Mountain corner edge cases (dual flanks)
    if (mountain_top && mountain_left) {
        static TileTemplate mountain_top_left_corner = { .subtiles = {
            {255, 255, 254},
            {233, 43, 43},
            {249, 43, 43}
        }};
        return &mountain_top_left_corner;
    }

    if (mountain_top && mountain_right) {
        static TileTemplate mountain_top_right_corner = { .subtiles = {
            {255, 255, 254},
            {43, 43, 170},
            {43, 43, 154}
        }};
        return &mountain_top_right_corner;
    }

    if (mountain_bottom && mountain_left) {
        static TileTemplate mountain_bottom_left_corner = { .subtiles = {
            {217, 43, 43},
            {233, 43, 43},
            {144, 243, 244}
        }};
        return &mountain_bottom_left_corner;
    }

    if (mountain_bottom && mountain_right) {
        static TileTemplate mountain_bottom_right_corner = { .subtiles = {
            {43, 43, 154},
            {43, 43, 170},
            {144, 243, 244}
        }};
        return &mountain_bottom_right_corner;
    }

    // ⛰️ Mountain blends
    if (mountain_top && mountain_bottom) {
        static TileTemplate mountain_vertical_blend = { .subtiles = {
            {255, 255, 254},
            {43, 43, 43},
            {144, 243, 244}
        }};
        return &mountain_vertical_blend;
    }

    if (mountain_left && mountain_right) {
        static TileTemplate mountain_horizontal_blend = { .subtiles = {
            {217, 43, 154},
            {233, 43, 170},
            {249, 43, 154}
        }};
        return &mountain_horizontal_blend;
    }

    if (mountain_top) {
        static TileTemplate mountain_top_blend = { .subtiles = {
            {255, 255, 254},
            {43, 43, 43},
            {43, 43, 43}
        }};
        return &mountain_top_blend;
    }

    if (mountain_bottom) {
        static TileTemplate mountain_bottom_blend = { .subtiles = {
            {43, 43, 43},
            {43, 43, 43},
            {144, 243, 244}
        }};
        return &mountain_bottom_blend;
    }

    if (mountain_left) {
        static TileTemplate mountain_left_blend = { .subtiles = {
            {217, 43, 43},
            {233, 43, 43},
            {249, 43, 43}
        }};
        return &mountain_left_blend;
    }

    if (mountain_right) {
        static TileTemplate mountain_right_blend = { .subtiles = {
            {43, 43, 154},
            {43, 43, 170},
            {43, 43, 154}
        }};
        return &mountain_right_blend;
    }

    // 🏜️ Desert blends
    bool desert_left   = (context[1][0] == TERRAIN_DESERT);
    bool desert_right  = (context[1][2] == TERRAIN_DESERT);
    bool desert_top    = (context[0][1] == TERRAIN_DESERT);
    bool desert_bottom = (context[2][1] == TERRAIN_DESERT);

    // 🎯 Fully surrounded by desert
    if (desert_left && desert_right && desert_top && desert_bottom) {
        static TileTemplate desert_encased_blend = { .subtiles = {
            {61, 62, 63},
            {70, 43, 70},
            {61, 62, 63}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_encased_blend.vflip, 0, sizeof(desert_encased_blend.vflip));
            memset(desert_encased_blend.hflip, 0, sizeof(desert_encased_blend.hflip));
            desert_encased_blend.vflip[0][0] = true;
            desert_encased_blend.vflip[0][1] = true;
            desert_encased_blend.vflip[0][2] = true;
            initialized = true;
        }
        return &desert_encased_blend;
    }

    // 🧩 3-flank desert blends
    if (desert_top && desert_left && desert_bottom && !desert_right) {
        static TileTemplate desert_three_flank_left = { .subtiles = {
            {61, 62, 43},
            {70, 43, 43},
            {61, 62, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_three_flank_left.vflip, 0, sizeof(desert_three_flank_left.vflip));
            memset(desert_three_flank_left.hflip, 0, sizeof(desert_three_flank_left.hflip));
            desert_three_flank_left.vflip[0][0] = true;
            desert_three_flank_left.vflip[0][1] = true;
            desert_three_flank_left.vflip[0][2] = false;
            desert_three_flank_left.hflip[0][0] = true;
            desert_three_flank_left.hflip[1][0] = true;
            desert_three_flank_left.hflip[2][0] = true;
            initialized = true;
        }
        return &desert_three_flank_left;
    }

    if (desert_top && desert_right && desert_bottom && !desert_left) {
        static TileTemplate desert_three_flank_right = { .subtiles = {
            {43, 62, 63},
            {43, 43, 70},
            {43, 62, 63}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_three_flank_right.vflip, 0, sizeof(desert_three_flank_right.vflip));
            memset(desert_three_flank_right.hflip, 0, sizeof(desert_three_flank_right.hflip));
            desert_three_flank_right.vflip[0][0] = true;
            desert_three_flank_right.vflip[0][1] = true;
            desert_three_flank_right.vflip[0][2] = true;
            initialized = true;
        }
        return &desert_three_flank_right;
    }

    if (desert_left && desert_right && desert_top && !desert_bottom) {
        static TileTemplate desert_three_flank_top = { .subtiles = {
            {61, 62, 63},
            {70, 43, 70},
            {43, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_three_flank_top.vflip, 0, sizeof(desert_three_flank_top.vflip));
            memset(desert_three_flank_top.hflip, 0, sizeof(desert_three_flank_top.hflip));
            desert_three_flank_top.vflip[0][0] = true;
            desert_three_flank_top.vflip[0][1] = true;
            desert_three_flank_top.vflip[0][2] = true;
            initialized = true;
        }
        return &desert_three_flank_top;
    }

    if (desert_left && desert_right && desert_bottom && !desert_top) {
        static TileTemplate desert_three_flank_bottom = { .subtiles = {
            {43, 43, 43},
            {70, 43, 70},
            {61, 62, 63}
        }};
        return &desert_three_flank_bottom;
    }

    // 🧩 desert corner edge cases (dual flanks)
    if (desert_top && desert_left) {
        static TileTemplate desert_top_left_corner = { .subtiles = {
            {61, 62, 63},
            {70, 43, 43},
            {86, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_top_left_corner.vflip, 0, sizeof(desert_top_left_corner.vflip));
            memset(desert_top_left_corner.hflip, 0, sizeof(desert_top_left_corner.hflip));
            desert_top_left_corner.vflip[0][0] = true;
            desert_top_left_corner.vflip[0][1] = true;
            desert_top_left_corner.vflip[0][2] = true;
            desert_top_left_corner.hflip[1][0] = true;
            desert_top_left_corner.hflip[2][0] = true;
            initialized = true;
        }
        return &desert_top_left_corner;
    }

    if (desert_top && desert_right) {
        static TileTemplate desert_top_right_corner = { .subtiles = {
            {61, 62, 63},
            {43, 43, 70},
            {43, 43, 86}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_top_right_corner.vflip, 0, sizeof(desert_top_right_corner.vflip));
            memset(desert_top_right_corner.hflip, 0, sizeof(desert_top_right_corner.hflip));
            desert_top_right_corner.vflip[0][0] = true;
            desert_top_right_corner.vflip[0][1] = true;
            desert_top_right_corner.vflip[0][2] = true;
            initialized = true;
        }
        return &desert_top_right_corner;
    }

    if (desert_bottom && desert_left) {
        static TileTemplate desert_bottom_left_corner = { .subtiles = {
            {54, 43, 43},
            {70, 43, 43},
            {61, 62, 63}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_bottom_left_corner.vflip, 0, sizeof(desert_bottom_left_corner.vflip));
            memset(desert_bottom_left_corner.hflip, 0, sizeof(desert_bottom_left_corner.hflip));
            desert_bottom_left_corner.hflip[0][0] = true;
            desert_bottom_left_corner.hflip[1][0] = true;
            desert_bottom_left_corner.hflip[2][0] = true;
            initialized = true;
        }
        return &desert_bottom_left_corner;
    }

    if (desert_bottom && desert_right) {
        static TileTemplate desert_bottom_right_corner = { .subtiles = {
            {43, 43, 54},
            {43, 43, 70},
            {61, 62, 63}
        }};
        return &desert_bottom_right_corner;
    }

    if (desert_top && desert_bottom) {
        static TileTemplate desert_vertical = { .subtiles = {
            {61, 62, 63},
            {43, 43, 43},
            {61, 62, 63}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_vertical.vflip, 0, sizeof(desert_vertical.vflip));
            memset(desert_vertical.hflip, 0, sizeof(desert_vertical.hflip));
            // Top row needs vertical flip
            desert_vertical.vflip[0][0] = true;
            desert_vertical.vflip[0][1] = true;
            desert_vertical.vflip[0][2] = true;
            initialized = true;
        }
        return &desert_vertical;
    }

    if (desert_left && desert_right) {
        static TileTemplate desert_horizontal = { .subtiles = {
            {54, 43, 54},
            {70, 43, 70},
            {86, 43, 86}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_horizontal.vflip, 0, sizeof(desert_horizontal.vflip));
            memset(desert_horizontal.hflip, 0, sizeof(desert_horizontal.hflip));
            // Left side only: apply horizontal flip
            desert_horizontal.hflip[0][0] = true;
            desert_horizontal.hflip[1][0] = true;
            desert_horizontal.hflip[2][0] = true;
            initialized = true;
        }
        return &desert_horizontal;
    }

    if (desert_top) {
        static TileTemplate desert_top_blend = { .subtiles = {
            {61, 62, 63},
            {43, 43, 43},
            {43, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_top_blend.vflip, 0, sizeof(desert_top_blend.vflip));
            memset(desert_top_blend.hflip, 0, sizeof(desert_top_blend.hflip));
            desert_top_blend.vflip[0][0] = true;
            desert_top_blend.vflip[0][1] = true;
            desert_top_blend.vflip[0][2] = true;
            initialized = true;
        }
        return &desert_top_blend;
    }

    if (desert_left) {
        static TileTemplate desert_left_blend = { .subtiles = {
            {54, 43, 43},
            {70, 43, 43},
            {86, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(desert_left_blend.vflip, 0, sizeof(desert_left_blend.vflip));
            memset(desert_left_blend.hflip, 0, sizeof(desert_left_blend.hflip));
            desert_left_blend.hflip[0][0] = true;
            desert_left_blend.hflip[1][0] = true;
            desert_left_blend.hflip[2][0] = true;
            initialized = true;
        }
        return &desert_left_blend;
    }

    if (desert_bottom) {
        static TileTemplate desert_bottom_blend = { .subtiles = {
            {43, 43, 43},
            {43, 43, 43},
            {61, 62, 63} //NO FLIP HERE!
        }};
        return &desert_bottom_blend;
    }

    if (desert_right) {
        static TileTemplate desert_right_blend = { .subtiles = {
            {43, 43, 54},   // NO FLIP HERE!
            {43, 43, 70},
            {43, 43, 86}
        }};
        return &desert_right_blend;
    }

    // 💧 WATER adjacency
    bool water_left   = (context[1][0] == TERRAIN_WATER);
    bool water_right  = (context[1][2] == TERRAIN_WATER);
    bool water_top    = (context[0][1] == TERRAIN_WATER);
    bool water_bottom = (context[2][1] == TERRAIN_WATER);

    // 🎯 Fully surrounded by water
    if (water_left && water_right && water_top && water_bottom) {
        static TileTemplate water_encased_blend = { .subtiles = {
            {96, 97, 98},
            {112, 43, 112},
            {128, 97, 128}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_encased_blend.vflip, 0, sizeof(water_encased_blend.vflip));
            memset(water_encased_blend.hflip, 0, sizeof(water_encased_blend.hflip));
            for (int i = 0; i < 3; i++) {
                water_encased_blend.vflip[0][i] = true;
                water_encased_blend.hflip[i][0] = true;
            }
            initialized = true;
        }
        return &water_encased_blend;
    }

    // 🧩 3-flank water blends
    if (water_top && water_left && water_bottom && !water_right) {
        static TileTemplate water_three_flank_left = { .subtiles = {
            {96, 97, 43},
            {112, 43, 43},
            {128, 97, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_three_flank_left.vflip, 0, sizeof(water_three_flank_left.vflip));
            memset(water_three_flank_left.hflip, 0, sizeof(water_three_flank_left.hflip));
            for (int i = 0; i < 3; i++) {
                water_three_flank_left.vflip[0][i] = true;
                water_three_flank_left.hflip[i][0] = true;
            }
            initialized = true;
        }
        return &water_three_flank_left;
    }

    if (water_top && water_right && water_bottom && !water_left) {
        static TileTemplate water_three_flank_right = { .subtiles = {
            {43, 97, 98},
            {43, 43, 112},
            {43, 97, 128}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_three_flank_right.vflip, 0, sizeof(water_three_flank_right.vflip));
            memset(water_three_flank_right.hflip, 0, sizeof(water_three_flank_right.hflip));
            for (int i = 0; i < 3; i++) {
                water_three_flank_right.vflip[0][i] = true;
            }
            initialized = true;
        }
        return &water_three_flank_right;
    }

    if (water_left && water_right && water_top && !water_bottom) {
        static TileTemplate water_three_flank_top = { .subtiles = {
            {96, 97, 98},
            {112, 43, 112},
            {43, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_three_flank_top.vflip, 0, sizeof(water_three_flank_top.vflip));
            memset(water_three_flank_top.hflip, 0, sizeof(water_three_flank_top.hflip));
            for (int i = 0; i < 3; i++) {
                water_three_flank_top.vflip[0][i] = true;
                water_three_flank_top.hflip[i][0] = true;
            }
            initialized = true;
        }
        return &water_three_flank_top;
    }

    if (water_left && water_right && water_bottom && !water_top) {
        static TileTemplate water_three_flank_bottom = { .subtiles = {
            {43, 43, 43},
            {112, 43, 112},
            {96, 97, 98}
        }};
        return &water_three_flank_bottom;
    }

    // 🧩 Water corner edge cases (dual flanks)
    if (water_top && water_left) {
        static TileTemplate water_top_left_corner = { .subtiles = {
            {96, 97, 98},
            {112, 43, 43},
            {128, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_top_left_corner.vflip, 0, sizeof(water_top_left_corner.vflip));
            memset(water_top_left_corner.hflip, 0, sizeof(water_top_left_corner.hflip));
            for (int i = 0; i < 3; i++) {
                water_top_left_corner.vflip[0][i] = true;   // Flip top row
                water_top_left_corner.hflip[i][0] = true;   // Flip left column
            }
            initialized = true;
        }
        return &water_top_left_corner;
    }

    if (water_top && water_right) {
        static TileTemplate water_top_right_corner = { .subtiles = {
            {96, 97, 98},
            {43, 43, 112},
            {43, 43, 128}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_top_right_corner.vflip, 0, sizeof(water_top_right_corner.vflip));
            memset(water_top_right_corner.hflip, 0, sizeof(water_top_right_corner.hflip));
            for (int i = 0; i < 3; i++) {
                water_top_right_corner.vflip[0][i] = true;  // Flip top row
            }
            initialized = true;
        }
        return &water_top_right_corner;
    }

    if (water_bottom && water_left) {
        static TileTemplate water_bottom_left_corner = { .subtiles = {
            {96, 43, 43},
            {112, 43, 43},
            {96, 97, 98}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_bottom_left_corner.vflip, 0, sizeof(water_bottom_left_corner.vflip));
            memset(water_bottom_left_corner.hflip, 0, sizeof(water_bottom_left_corner.hflip));
            for (int i = 0; i < 3; i++) {
                water_bottom_left_corner.hflip[i][0] = true;  // Flip left column
            }
            initialized = true;
        }
        return &water_bottom_left_corner;
    }

    if (water_bottom && water_right) {
        static TileTemplate water_bottom_right_corner = { .subtiles = {
            {43, 43, 96},
            {43, 43, 112},
            {96, 97, 98}
        }};
        return &water_bottom_right_corner;
    }

    if (water_top && water_bottom) {
        static TileTemplate water_vertical = { .subtiles = {
            {96, 97, 98},   // Top row needs vertical flip
            {43, 43, 43},
            {96, 97, 98}    // No flip needed
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_vertical.vflip, 0, sizeof(water_vertical.vflip));
            memset(water_vertical.hflip, 0, sizeof(water_vertical.hflip));
            for (int i = 0; i < 3; i++) {
                water_vertical.vflip[0][i] = true;  // Flip top row
            }
            initialized = true;
        }
        return &water_vertical;
    }

    if (water_left && water_right) {
        static TileTemplate water_horizontal = { .subtiles = {
            {96, 43, 96},  // Left side needs horizontal flip
            {112, 43, 112},
            {128, 43, 128}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_horizontal.vflip, 0, sizeof(water_horizontal.vflip));
            memset(water_horizontal.hflip, 0, sizeof(water_horizontal.hflip));
            for (int i = 0; i < 3; i++) {
                water_horizontal.hflip[i][0] = true;  // Flip left column
            }
            initialized = true;
        }
        return &water_horizontal;
    }

    if (water_top) {
        static TileTemplate water_top_blend = { .subtiles = {
            {96, 97, 98},   // Top row needs vertical flip
            {43, 43, 43},
            {43, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_top_blend.vflip, 0, sizeof(water_top_blend.vflip));
            memset(water_top_blend.hflip, 0, sizeof(water_top_blend.hflip));
            for (int i = 0; i < 3; i++) {
                water_top_blend.vflip[0][i] = true;  // Flip top row
            }
            initialized = true;
        }
        return &water_top_blend;
    }

    if (water_bottom) {
        static TileTemplate water_bottom_blend = { .subtiles = {
            {43, 43, 43},
            {43, 43, 43},
            {96, 97, 98}    // No flip needed
        }};
        return &water_bottom_blend;
    }

    if (water_left) {
        static TileTemplate water_left_blend = { .subtiles = {
            {96, 43, 43},  // Left column needs horizontal flip
            {112, 43, 43},
            {128, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_left_blend.vflip, 0, sizeof(water_left_blend.vflip));
            memset(water_left_blend.hflip, 0, sizeof(water_left_blend.hflip));
            for (int i = 0; i < 3; i++) {
                water_left_blend.hflip[i][0] = true;  // Flip left column
            }
            initialized = true;
        }
        return &water_left_blend;
    }

    if (water_right) {
        static TileTemplate water_right_blend = { .subtiles = {
            {43, 43, 96},   // No flip needed
            {43, 43, 112},
            {43, 43, 128}
        }};
        return &water_right_blend;
    }

    // 🛣️ ROAD adjacency
    bool road_left   = (context[1][0] == TERRAIN_ROAD);
    bool road_right  = (context[1][2] == TERRAIN_ROAD);
    bool road_top    = (context[0][1] == TERRAIN_ROAD);
    bool road_bottom = (context[2][1] == TERRAIN_ROAD);

    // 🎯 Fully surrounded by road
    if (road_left && road_right && road_top && road_bottom) {
        static TileTemplate road_encased_blend = { .subtiles = {
            {101, 100, 101},
            {115, 43, 115},
            {114, 100, 114}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_encased_blend.vflip, 0, sizeof(road_encased_blend.vflip));
            memset(road_encased_blend.hflip, 0, sizeof(road_encased_blend.hflip));
            for (int i = 0; i < 3; i++) {
                road_encased_blend.vflip[0][i] = true;
                road_encased_blend.hflip[i][0] = true;
            }
            initialized = true;
        }
        return &road_encased_blend;
    }

    // 🧩 3-flank road blends
    if (road_top && road_left && road_bottom && !road_right) {
        static TileTemplate road_three_flank_left = { .subtiles = {
            {101, 100, 43},
            {115, 43, 43},
            {114, 100, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_three_flank_left.vflip, 0, sizeof(road_three_flank_left.vflip));
            memset(road_three_flank_left.hflip, 0, sizeof(road_three_flank_left.hflip));
            for (int i = 0; i < 3; i++) {
                road_three_flank_left.vflip[0][i] = true;
                road_three_flank_left.hflip[i][0] = true;
            }
            initialized = true;
        }
        return &road_three_flank_left;
    }

    if (road_top && road_right && road_bottom && !road_left) {
        static TileTemplate road_three_flank_right = { .subtiles = {
            {43, 100, 101},
            {43, 43, 115},
            {43, 100, 114}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_three_flank_right.vflip, 0, sizeof(road_three_flank_right.vflip));
            memset(road_three_flank_right.hflip, 0, sizeof(road_three_flank_right.hflip));
            for (int i = 0; i < 3; i++) {
                road_three_flank_right.vflip[0][i] = true;
            }
            initialized = true;
        }
        return &road_three_flank_right;
    }

    if (road_left && road_right && road_top && !road_bottom) {
        static TileTemplate road_three_flank_top = { .subtiles = {
            {101, 100, 101},
            {115, 43, 115},
            {43, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_three_flank_top.vflip, 0, sizeof(road_three_flank_top.vflip));
            memset(road_three_flank_top.hflip, 0, sizeof(road_three_flank_top.hflip));
            for (int i = 0; i < 3; i++) {
                road_three_flank_top.vflip[0][i] = true;
                road_three_flank_top.hflip[i][0] = true;
            }
            initialized = true;
        }
        return &road_three_flank_top;
    }

    if (road_left && road_right && road_bottom && !road_top) {
        static TileTemplate road_three_flank_bottom = { .subtiles = {
            {43, 43, 43},
            {115, 43, 115},
            {101, 100, 101}
        }};
        return &road_three_flank_bottom;
    }

    // 🧩 road corner edge cases (dual flanks)
    if (road_top && road_left) {
        static TileTemplate road_top_left_corner = { .subtiles = {
            {101, 100, 101},
            {115, 43, 43},
            {114, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_top_left_corner.vflip, 0, sizeof(road_top_left_corner.vflip));
            memset(road_top_left_corner.hflip, 0, sizeof(road_top_left_corner.hflip));
            for (int i = 0; i < 3; i++) {
                road_top_left_corner.vflip[0][i] = true;   // Flip top row
                road_top_left_corner.hflip[i][0] = true;   // Flip left column
            }
            initialized = true;
        }
        return &road_top_left_corner;
    }

    if (road_top && road_right) {
        static TileTemplate road_top_right_corner = { .subtiles = {
            {101, 100, 101},
            {43, 43, 115},
            {43, 43, 114}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_top_right_corner.vflip, 0, sizeof(road_top_right_corner.vflip));
            memset(road_top_right_corner.hflip, 0, sizeof(road_top_right_corner.hflip));
            for (int i = 0; i < 3; i++) {
                road_top_right_corner.vflip[0][i] = true;  // Flip top row
            }
            initialized = true;
        }
        return &road_top_right_corner;
    }

    if (road_bottom && road_left) {
        static TileTemplate road_bottom_left_corner = { .subtiles = {
            {114, 43, 43},
            {115, 43, 43},
            {101, 100, 101}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_bottom_left_corner.vflip, 0, sizeof(road_bottom_left_corner.vflip));
            memset(road_bottom_left_corner.hflip, 0, sizeof(road_bottom_left_corner.hflip));
            for (int i = 0; i < 3; i++) {
                road_bottom_left_corner.hflip[i][0] = true;  // Flip left column
            }
            initialized = true;
        }
        return &road_bottom_left_corner;
    }

    if (road_bottom && road_right) {
        static TileTemplate road_bottom_right_corner = { .subtiles = {
            {43, 43, 114},
            {43, 43, 115},
            {101, 100, 101}
        }};
        return &road_bottom_right_corner;
    }

    if (road_top && road_bottom) {
        static TileTemplate road_vertical = { .subtiles = {
            {101, 100, 101},   // Top row needs vertical flip
            {43, 43, 43},
            {101, 100, 101}    // No flip needed
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_vertical.vflip, 0, sizeof(road_vertical.vflip));
            memset(road_vertical.hflip, 0, sizeof(road_vertical.hflip));
            for (int i = 0; i < 3; i++) {
                road_vertical.vflip[0][i] = true;
            }
            initialized = true;
        }
        return &road_vertical;
    }

    if (road_left && road_right) {
        static TileTemplate road_horizontal = { .subtiles = {
            {114, 43, 114},      // Left column needs horizontal flip
            {115, 43, 115},
            {114, 43, 114}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_horizontal.vflip, 0, sizeof(road_horizontal.vflip));
            memset(road_horizontal.hflip, 0, sizeof(road_horizontal.hflip));
            for (int i = 0; i < 3; i++) {
                road_horizontal.hflip[i][0] = true;
            }
            initialized = true;
        }
        return &road_horizontal;
    }

    if (road_top) {
        static TileTemplate road_top_blend = { .subtiles = {
            {101, 100, 101},     // Top row needs vertical flip
            {43, 43, 43},
            {43, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_top_blend.vflip, 0, sizeof(road_top_blend.vflip));
            memset(road_top_blend.hflip, 0, sizeof(road_top_blend.hflip));
            for (int i = 0; i < 3; i++) {
                road_top_blend.vflip[0][i] = true;
            }
            initialized = true;
        }
        return &road_top_blend;
    }

    if (road_bottom) {
        static TileTemplate road_bottom_blend = { .subtiles = {
            {43, 43, 43},
            {43, 43, 43},
            {101, 100, 101}    // No flip needed
        }};
        return &road_bottom_blend;
    }

    if (road_left) {
        static TileTemplate road_left_blend = { .subtiles = {
            {114, 43, 43},      // Left column needs horizontal flip
            {115, 43, 43},
            {114, 43, 43}
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_left_blend.vflip, 0, sizeof(road_left_blend.vflip));
            memset(road_left_blend.hflip, 0, sizeof(road_left_blend.hflip));
            for (int i = 0; i < 3; i++) {
                road_left_blend.hflip[i][0] = true;
            }
            initialized = true;
        }
        return &road_left_blend;
    }

    if (road_right) {
        static TileTemplate road_right_blend = { .subtiles = {
            {43, 43, 114},  // No flip needed
            {43, 43, 115},
            {43, 43, 114}
        }};
        return &road_right_blend;
    }

    // END
    return NULL;
}

// 🌲 FOREST Blend (stub) // NOTE !DONT DO DOUBLE BLENDING! e.g. into GRASS!
const TileTemplate* get_forest_blend_template(TerrainType context[3][3]) {
    // Skip GRASS — handled elsewhere

    // ⛰️ HILL adjacency detection
    bool hill_left   = (context[1][0] == TERRAIN_HILL);
    bool hill_right  = (context[1][2] == TERRAIN_HILL);
    bool hill_top    = (context[0][1] == TERRAIN_HILL);
    bool hill_bottom = (context[2][1] == TERRAIN_HILL);

    // 🎯 Fully surrounded by hill
    if (hill_left && hill_right && hill_top && hill_bottom) {
        static TileTemplate encased_hill_blend = { .subtiles = {
            {6, 7, 8},
            {11, 20, 12},
            {26, 27, 28}
        }};
        return &encased_hill_blend;
    }

    // ⛰️ 3-flank hill blends
    if (hill_top && hill_left && hill_bottom && !hill_right) {
        static TileTemplate hill_three_flank_left = { .subtiles = {
            {6, 7, 8},
            {19, 20, 12},
            {26, 27, 28}
        }};
        return &hill_three_flank_left;
    }

    if (hill_top && hill_right && hill_bottom && !hill_left) {
        static TileTemplate hill_three_flank_right = { .subtiles = {
            {6, 7, 8},
            {11, 20, 21},
            {26, 27, 28}
        }};
        return &hill_three_flank_right;
    }

    if (hill_left && hill_right && hill_top && !hill_bottom) {
        static TileTemplate hill_three_flank_top = { .subtiles = {
            {6, 4, 8},
            {11, 20, 12},
            {26, 27, 28}
        }};
        return &hill_three_flank_top;
    }

    if (hill_left && hill_right && hill_bottom && !hill_top) {
        static TileTemplate hill_three_flank_bottom = { .subtiles = {
            {6, 7, 8},
            {11, 20, 12},
            {26, 36, 28}
        }};
        return &hill_three_flank_bottom;
    }

    // 🧩 Corner edge cases (dual flanks)
    if (hill_top && hill_left) {
        static TileTemplate hill_top_left_corner = { .subtiles = {
            {6, 7, 8},
            {11, 20, 21},
            {26, 36, 37}
        }};
        return &hill_top_left_corner;
    }

    if (hill_top && hill_right) {
        static TileTemplate hill_top_right_corner = { .subtiles = {
            {6, 7, 8},
            {19, 20, 12},
            {35, 36, 28}
        }};
        return &hill_top_right_corner;
    }

    if (hill_bottom && hill_left) {
        static TileTemplate hill_bottom_left_corner = { .subtiles = {
            {6, 4, 5},
            {11, 20, 21},
            {26, 27, 28}
        }};
        return &hill_bottom_left_corner;
    }

    if (hill_bottom && hill_right) {
        static TileTemplate hill_bottom_right_corner = { .subtiles = {
            {3, 4, 8},
            {19, 20, 12},
            {26, 27, 28}
        }};
        return &hill_bottom_right_corner;
    }

    // ⛰️ Hill blends (single or dual flank)
    if (hill_top && hill_bottom) {
        static TileTemplate hill_vertical_blend = { .subtiles = {
            {6, 7, 8},
            {19, 20, 21},
            {26, 27, 28}
        }};
        return &hill_vertical_blend;
    }

    if (hill_left && hill_right) {
        static TileTemplate hill_horizontal_blend = { .subtiles = {
            {6, 4, 8},
            {11, 20, 12},
            {26, 36, 28}
        }};
        return &hill_horizontal_blend;
    }

    if (hill_top) {
        static TileTemplate hill_top_blend = { .subtiles = {
            {6, 7, 8},
            {19, 20, 21},
            {35, 36, 37}
        }};
        return &hill_top_blend;
    }

    if (hill_bottom) {
        static TileTemplate hill_bottom_blend = { .subtiles = {
            {3, 4, 5},
            {19, 20, 21},
            {26, 27, 28}
        }};
        return &hill_bottom_blend;
    }

    if (hill_left) {
        static TileTemplate hill_left_blend = { .subtiles = {
            {6, 4, 5},
            {11, 20, 21},
            {26, 36, 37}
        }};
        return &hill_left_blend;
    }

    if (hill_right) {
        static TileTemplate hill_right_blend = { .subtiles = {
            {3, 4, 8},
            {19, 20, 12},
            {35, 36, 28}
        }};
        return &hill_right_blend;
    }

    // ⛰️ MOUNTAIN adjacency detection //NOTE Better sprites -> NEED Spritesheet 16!
    bool mountain_left   = (context[1][0] == TERRAIN_MOUNTAIN);
    bool mountain_right  = (context[1][2] == TERRAIN_MOUNTAIN);
    bool mountain_top    = (context[0][1] == TERRAIN_MOUNTAIN);
    bool mountain_bottom = (context[2][1] == TERRAIN_MOUNTAIN);

    // 🎯 Fully surrounded by mountain
    if (mountain_left && mountain_right && mountain_top && mountain_bottom) {
        static TileTemplate encased_mountain_blend = { .subtiles = {
            {217, 255, 254},
            {249, 14, 170},
            {243, 244, 241}
        }};
        return &encased_mountain_blend;
    }

    // ⛰️ 3-flank mountain blends
    if (mountain_top && mountain_left && mountain_bottom && !mountain_right) {
        static TileTemplate mountain_three_flank_left = { .subtiles = {
            {217, 255, 254},
            {31, 14, 170},
            {243, 244, 241}
        }};
        return &mountain_three_flank_left;
    }

    if (mountain_top && mountain_right && mountain_bottom && !mountain_left) {
        static TileTemplate mountain_three_flank_right = { .subtiles = {
            {217, 255, 254},
            {249, 14, 29},
            {243, 244, 241}
        }};
        return &mountain_three_flank_right;
    }

    if (mountain_left && mountain_right && mountain_top && !mountain_bottom) {
        static TileTemplate mountain_three_flank_top = { .subtiles = {
            {217, 46, 254},
            {249, 43, 170},
            {243, 244, 241}
        }};
        return &mountain_three_flank_top;
    }

    if (mountain_left && mountain_right && mountain_bottom && !mountain_top) {
        static TileTemplate mountain_three_flank_bottom = { .subtiles = {
            {217, 255, 254},
            {249, 14, 170},
            {243, 14, 241}
        }};
        return &mountain_three_flank_bottom;
    }

    // 🧩 Corner edge cases (dual flanks)
    if (mountain_top && mountain_left) {
        static TileTemplate mountain_top_left_corner = { .subtiles = {
            {217, 255, 254},
            {249, 13, 14},
            {243, 29, 30}
        }};
        return &mountain_top_left_corner;
    }

    if (mountain_top && mountain_right) {
        static TileTemplate mountain_top_right_corner = { .subtiles = {
            {217, 255, 254},
            {14, 15, 170},
            {30, 31, 241}
        }};
        return &mountain_top_right_corner;
    }

    if (mountain_bottom && mountain_left) {
        static TileTemplate mountain_bottom_left_corner = { .subtiles = {
            {217, 13, 14},
            {249, 29, 30},
            {243, 244, 241}
        }};
        return &mountain_bottom_left_corner;
    }

    if (mountain_bottom && mountain_right) {
        static TileTemplate mountain_bottom_right_corner = { .subtiles = {
            {30, 31, 254},
            {46, 47, 170},
            {243, 244, 241}
        }};
        return &mountain_bottom_right_corner;
    }

    // ⛰️ Mountain blends (single or dual flank)
    if (mountain_top && mountain_bottom) {
        static TileTemplate mountain_vertical_blend = { .subtiles = {
            {217, 255, 254},
            {43, 43, 43},
            {243, 244, 241}
        }};
        return &mountain_vertical_blend;
    }

    if (mountain_left && mountain_right) {
        static TileTemplate mountain_horizontal_blend = { .subtiles = {
            {217, 43, 254},
            {249, 43, 170},
            {243, 43, 241}
        }};
        return &mountain_horizontal_blend;
    }

    if (mountain_top) {
        static TileTemplate mountain_top_blend = { .subtiles = {
            {217, 255, 254},
            {13, 14, 15},
            {29, 30, 31}
        }};
        return &mountain_top_blend;
    }

    if (mountain_bottom) {
        static TileTemplate mountain_bottom_blend = { .subtiles = {
            {3, 4, 5},
            {19, 20, 21},
            {243, 244, 241}
        }};
        return &mountain_bottom_blend;
    }

    if (mountain_left) {
        static TileTemplate mountain_left_blend = { .subtiles = {
            {217, 4, 5},
            {249, 20, 21},
            {243, 36, 37}
        }};
        return &mountain_left_blend;
    }

    if (mountain_right) {
        static TileTemplate mountain_right_blend = { .subtiles = {
            {3, 4, 254},
            {19, 20, 170},
            {35, 36, 241}
        }};
        return &mountain_right_blend;
    }

    //TODO Prevent Forest-desert, Forest-Water, Forest-road Adjacency (no Sprites!)

    // END
    return NULL;
}

// ⛰️ HILL Blend        //TODO Sprite 223 looks bad -> has GRASS inside... -> NOTE Spritesheet 16!
const TileTemplate* get_hill_blend_template(TerrainType context[3][3]) {
    // MOUNTAIN adjacency
    bool mountain_left   = (context[1][0] == TERRAIN_MOUNTAIN);
    bool mountain_right  = (context[1][2] == TERRAIN_MOUNTAIN);
    bool mountain_top    = (context[0][1] == TERRAIN_MOUNTAIN);
    bool mountain_bottom = (context[2][1] == TERRAIN_MOUNTAIN);

    // 🎯 Fully surrounded by mountain
    if (mountain_left && mountain_right && mountain_top && mountain_bottom) {
        static TileTemplate encased_blend = { .subtiles = {
            {149, 198, 223},
            {165, 17, 188},
            {181, 182, 207}
        }};
        return &encased_blend;
    }

    // 🧱 3-flank mountain blends
    if (mountain_top && mountain_left && mountain_bottom && !mountain_right) {
        static TileTemplate mountain_three_flank_left = { .subtiles = {
            {149, 198, 223},
            {16, 17, 188},
            {181, 182, 207}
        }};
        return &mountain_three_flank_left;
    }

    if (mountain_top && mountain_right && mountain_bottom && !mountain_left) {
        static TileTemplate mountain_three_flank_right = { .subtiles = {
            {149, 198, 223},
            {165, 17, 18},
            {181, 182, 207}
        }};
        return &mountain_three_flank_right;
    }

    if (mountain_left && mountain_right && mountain_top && !mountain_bottom) {
        static TileTemplate mountain_three_flank_top = { .subtiles = {
            {149, 198, 223},
            {165, 17, 188},
            {181, 33, 207}
        }};
        return &mountain_three_flank_top;
    }

    if (mountain_left && mountain_right && mountain_bottom && !mountain_top) {
        static TileTemplate mountain_three_flank_bottom = { .subtiles = {
            {149, 1, 223},
            {165, 17, 188},
            {181, 182, 207}
        }};
        return &mountain_three_flank_bottom;
    }

    // 🧩 Corner edge cases (dual flanks)
    if (mountain_top && mountain_left) {
        static TileTemplate top_left_corner_blend = { .subtiles = {
            {149, 198, 223},
            {165, 17, 18},
            {181, 33, 34}
        }};
        return &top_left_corner_blend;
    }

    if (mountain_top && mountain_right) {
        static TileTemplate top_right_corner_blend = { .subtiles = {
            {149, 198, 223},
            {16, 17, 188},
            {32, 33, 207}
        }};
        return &top_right_corner_blend;
    }

    if (mountain_bottom && mountain_left) {
        static TileTemplate bottom_left_corner_blend = { .subtiles = {
            {149, 1, 2},
            {165, 17, 18},
            {181, 182, 207}
        }};
        return &bottom_left_corner_blend;
    }

    if (mountain_bottom && mountain_right) {
        static TileTemplate bottom_right_corner_blend = { .subtiles = {
            {0, 1, 223},
            {16, 17, 188},
            {181, 182, 207}
        }};
        return &bottom_right_corner_blend;
    }

    // ↕ Vertical blend
    if (mountain_top && mountain_bottom) {
        static TileTemplate vertical_blend = { .subtiles = {
            {149, 198, 223},
            {16, 17, 18},
            {181, 182, 207}
        }};
        return &vertical_blend;
    }

    // ↔ Horizontal blend
    if (mountain_left && mountain_right) {
        static TileTemplate horizontal_blend = { .subtiles = {
            {149, 1, 223},
            {165, 17, 188},
            {181, 33, 207}
        }};
        return &horizontal_blend;
    }

    // Single-direction blends
    if (mountain_top) {
        static TileTemplate top_blend = { .subtiles = {
            {149, 198, 223},
            {16, 17, 18},
            {32, 33, 34}
        }};
        return &top_blend;
    }

    if (mountain_bottom) {
        static TileTemplate bottom_blend = { .subtiles = {
            {0, 1, 2},
            {16, 17, 18},
            {181, 182, 207}
        }};
        return &bottom_blend;
    }

    if (mountain_left) {
        static TileTemplate left_blend = { .subtiles = {
            {149, 1, 2},
            {165, 17, 18},
            {181, 33, 34}
        }};
        return &left_blend;
    }

    if (mountain_right) {
        static TileTemplate right_blend = { .subtiles = {
            {0, 1, 223},
            {16, 17, 188},
            {32, 33, 207}
        }};
        return &right_blend;
    }

    //TODO Prevent Hill-desert, Hill-road adjacency Adjacency (no Sprites!)

    // 💧 WATER adjacency                                   TODO left&right blend look bricked; ...
    bool water_left   = (context[1][0] == TERRAIN_WATER);
    bool water_right  = (context[1][2] == TERRAIN_WATER);
    bool water_top    = (context[0][1] == TERRAIN_WATER);
    bool water_bottom = (context[2][1] == TERRAIN_WATER);

    // 🎯 Fully surrounded by water
    if (water_left && water_right && water_top && water_bottom) {
        static TileTemplate water_encased_blend = { .subtiles = {
            {183, 184, 185},    // top row (needs vertical flip)
            {166, 235, 166},    // middle row (left 166 needs horizontal flip)
            {183, 184, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_encased_blend.vflip, 0, sizeof(water_encased_blend.vflip));
            memset(water_encased_blend.hflip, 0, sizeof(water_encased_blend.hflip));

            // Flip top row vertically
            water_encased_blend.vflip[0][0] = true;
            water_encased_blend.vflip[0][1] = true;
            water_encased_blend.vflip[0][2] = true;

            // Flip left subtile in middle row horizontally
            water_encased_blend.hflip[1][0] = true;

            initialized = true;
        }
        return &water_encased_blend;
    }

    // 🧩 3-flank water blends
    if (water_top && water_left && water_bottom && !water_right) {
        static TileTemplate water_three_flank_left = { .subtiles = {
            {183, 184, 185},    // top row (needs vertical flip)
            {166, 235, 236},    // middle row (left 166 needs horizontal flip)
            {183, 184, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_three_flank_left.vflip, 0, sizeof(water_three_flank_left.vflip));
            memset(water_three_flank_left.hflip, 0, sizeof(water_three_flank_left.hflip));

            // Flip top row vertically
            water_three_flank_left.vflip[0][0] = true;
            water_three_flank_left.vflip[0][1] = true;
            water_three_flank_left.vflip[0][2] = true;

            // Flip left subtile in middle row horizontally
            water_three_flank_left.hflip[1][0] = true;

            initialized = true;
        }
        return &water_three_flank_left;
    }

    if (water_top && water_right && water_bottom && !water_left) {
        static TileTemplate water_three_flank_right = { .subtiles = {
            {183, 184, 185},    // top row (needs vertical flip)
            {234, 235, 166},    // no flip
            {183, 184, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_three_flank_right.vflip, 0, sizeof(water_three_flank_right.vflip));
            memset(water_three_flank_right.hflip, 0, sizeof(water_three_flank_right.hflip));

            // Flip top row vertically
            water_three_flank_right.vflip[0][0] = true;
            water_three_flank_right.vflip[0][1] = true;
            water_three_flank_right.vflip[0][2] = true;

            initialized = true;
        }
        return &water_three_flank_right;
    }

    if (water_left && water_right && water_top && !water_bottom) {
        static TileTemplate water_three_flank_top = { .subtiles = {
            {183, 184, 185},    // top row (needs vertical flip)
            {166, 235, 166},    // middle row (left 166 needs horizontal flip)
            {183, 251, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_three_flank_top.vflip, 0, sizeof(water_three_flank_top.vflip));
            memset(water_three_flank_top.hflip, 0, sizeof(water_three_flank_top.hflip));

            // Flip top row vertically
            water_three_flank_top.vflip[0][0] = true;
            water_three_flank_top.vflip[0][1] = true;
            water_three_flank_top.vflip[0][2] = true;

            // Flip left subtile in middle row horizontally
            water_three_flank_top.hflip[1][0] = true;

            initialized = true;
        }
        return &water_three_flank_top;
    }

    if (water_left && water_right && water_bottom && !water_top) {
        static TileTemplate water_three_flank_bottom = { .subtiles = {
            {183, 219, 185},    // top row (183 and 185 needs vertical flip; 219 NOT!)
            {166, 235, 166},    // middle row (left 166 needs horizontal flip)
            {183, 184, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_three_flank_bottom.vflip, 0, sizeof(water_three_flank_bottom.vflip));
            memset(water_three_flank_bottom.hflip, 0, sizeof(water_three_flank_bottom.hflip));

            // Flip top row (183 and 185 only) vertically
            water_three_flank_bottom.vflip[0][0] = true;
            water_three_flank_bottom.vflip[0][2] = true;

            // Flip left subtile in middle row horizontally
            water_three_flank_bottom.hflip[1][0] = true;

            initialized = true;
        }
        return &water_three_flank_bottom;
    }

    // 🧩 Water corner edge cases (dual flanks)
    if (water_top && water_left) {
        static TileTemplate water_top_left_corner = { .subtiles = {
            {183, 184, 185},    // top row (needs vertical flip)
            {166, 235, 236},    // middle row (left 166 needs horizontal flip)
            {183, 251, 252}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_top_left_corner.vflip, 0, sizeof(water_top_left_corner.vflip));
            memset(water_top_left_corner.hflip, 0, sizeof(water_top_left_corner.hflip));

            // Flip top row vertically
            water_top_left_corner.vflip[0][0] = true;
            water_top_left_corner.vflip[0][1] = true;
            water_top_left_corner.vflip[0][2] = true;

            // Flip left subtile in middle row horizontally
            water_top_left_corner.hflip[1][0] = true;

            initialized = true;
        }
        return &water_top_left_corner;
    }

    if (water_top && water_right) {
        static TileTemplate water_top_right_corner = { .subtiles = {
            {183, 184, 185},    // top row (needs vertical flip)
            {234, 235, 166},    // no flip
            {250, 251, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_top_right_corner.vflip, 0, sizeof(water_top_right_corner.vflip));
            memset(water_top_right_corner.hflip, 0, sizeof(water_top_right_corner.hflip));

            // Flip top row vertically
            water_top_right_corner.vflip[0][0] = true;
            water_top_right_corner.vflip[0][1] = true;
            water_top_right_corner.vflip[0][2] = true;

            initialized = true;
        }
        return &water_top_right_corner;
    }

    if (water_bottom && water_left) {
        static TileTemplate water_bottom_left_corner = { .subtiles = {
            {183, 219, 220},    // top row (183 needs vertical flip)
            {166, 235, 236},    // middle row (left 166 needs horizontal flip)
            {183, 184, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_bottom_left_corner.vflip, 0, sizeof(water_bottom_left_corner.vflip));
            memset(water_bottom_left_corner.hflip, 0, sizeof(water_bottom_left_corner.hflip));

            // Flip top row vertically
            water_bottom_left_corner.vflip[0][0] = true;

            // Flip left subtile in middle row horizontally
            water_bottom_left_corner.hflip[1][0] = true;

            initialized = true;
        }
        return &water_bottom_left_corner;
    }

    if (water_bottom && water_right) {
        static TileTemplate water_bottom_right_corner = { .subtiles = {
            {218, 219, 185},    // top row (185 needs vertical flip)
            {234, 235, 166},    //
            {183, 184, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_bottom_right_corner.vflip, 0, sizeof(water_bottom_right_corner.vflip));
            memset(water_bottom_right_corner.hflip, 0, sizeof(water_bottom_right_corner.hflip));

            // Flip top row vertically
            water_bottom_right_corner.vflip[0][2] = true;

            initialized = true;
        }
        return &water_bottom_right_corner;
    }

    // 💧 Water blends
    if (water_top && water_bottom) {
        static TileTemplate water_vertical = { .subtiles = {
            {183, 184, 185},    // top row (needs vertical flip)
            {234, 235, 236},    //
            {183, 184, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_vertical.vflip, 0, sizeof(water_vertical.vflip));
            memset(water_vertical.hflip, 0, sizeof(water_vertical.hflip));

            // Flip top row vertically
            water_vertical.vflip[0][0] = true;
            water_vertical.vflip[0][1] = true;
            water_vertical.vflip[0][2] = true;

            initialized = true;
        }
        return &water_vertical;
    }

    if (water_left && water_right) {
        static TileTemplate water_horizontal = { .subtiles = {
            {183, 219, 185},    // top row (needs vertical flip, not 219)
            {166, 235, 166},    // middle row (left 166 needs horizontal flip)
            {183, 251, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_horizontal.vflip, 0, sizeof(water_horizontal.vflip));
            memset(water_horizontal.hflip, 0, sizeof(water_horizontal.hflip));

            // Flip top row vertically
            water_horizontal.vflip[0][0] = true;
            water_horizontal.vflip[0][2] = true;

            // Flip left subtile in middle row horizontally
            water_horizontal.hflip[1][0] = true;

            initialized = true;
        }
        return &water_horizontal;
    }

    if (water_top) {
        static TileTemplate water_top_blend = { .subtiles = {
            {183, 184, 185},    // top row (needs vertical flip)
            {234, 235, 236},    //
            {250, 251, 252}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_top_blend.vflip, 0, sizeof(water_top_blend.vflip));
            memset(water_top_blend.hflip, 0, sizeof(water_top_blend.hflip));

            // Flip top row vertically
            water_top_blend.vflip[0][0] = true;
            water_top_blend.vflip[0][1] = true;
            water_top_blend.vflip[0][2] = true;

            initialized = true;
        }
        return &water_top_blend;
    }

    if (water_bottom) {
        static TileTemplate water_bottom_blend = { .subtiles = {
            {218, 219, 220},    //
            {234, 235, 236},    //
            {183, 184, 199}     // bottom row (no flip)
        }};
        return &water_bottom_blend;
    }

    if (water_left) {
        static TileTemplate water_left_blend = { .subtiles = {
            {183, 219, 220},    // top row (183 needs vertical flip)
            {166, 235, 236},    // middle row (left 166 needs horizontal flip)
            {183, 251, 252}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_left_blend.vflip, 0, sizeof(water_left_blend.vflip));
            memset(water_left_blend.hflip, 0, sizeof(water_left_blend.hflip));

            // Flip top row vertically
            water_left_blend.vflip[0][0] = true;

            // Flip left subtile in middle row horizontally
            water_left_blend.hflip[1][0] = true;

            initialized = true;
        }
        return &water_left_blend;
    }

    if (water_right) {
        static TileTemplate water_right_blend = { .subtiles = {
            {218, 219, 185},    // top row (185 needs vertical flip)
            {234, 235, 166},    //
            {250, 251, 199}     // bottom row (no flip)
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(water_right_blend.vflip, 0, sizeof(water_right_blend.vflip));
            memset(water_right_blend.hflip, 0, sizeof(water_right_blend.hflip));

            // Flip top row vertically
            water_right_blend.vflip[0][2] = true;

            initialized = true;
        }
        return &water_right_blend;
    }
    // END
    return NULL;
}

// 🏜️ DESERT blend										TODO Looks bad; replace most 44 with WATER/desert hybrids.
const TileTemplate* get_desert_blend_template(TerrainType context[3][3]) {

	// 💧 WATER adjacency
	bool water_left   = (context[1][0] == TERRAIN_WATER);
	bool water_right  = (context[1][2] == TERRAIN_WATER);
	bool water_top    = (context[0][1] == TERRAIN_WATER);
	bool water_bottom = (context[2][1] == TERRAIN_WATER);

	// 🎯 Fully surrounded by water
	if (water_left && water_right && water_top && water_bottom) {
		static TileTemplate desert_water_encased = { .subtiles = {
			{119, 103, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{120, 44, 120},     // left 120 needs horizontal flip
			{119, 104, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_encased.vflip, 0, sizeof(desert_water_encased.vflip));
			memset(desert_water_encased.hflip, 0, sizeof(desert_water_encased.hflip));

			// Top row
			desert_water_encased.vflip[0][0] = true;  // 119 (top-left)
			desert_water_encased.hflip[0][0] = true;  // 119 (top-left)
			desert_water_encased.vflip[0][1] = true;  // 103 (top-center)
			desert_water_encased.vflip[0][2] = true;  // 119 (top-right)
			// Middle row
			desert_water_encased.hflip[1][0] = true;  // 120 (middle-left), 44 (middle-center) & 120 (middle-right) — no flip
			// Bottom row
			desert_water_encased.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_encased;
	}

	// 🧩 3-flank water blends
	if (water_top && water_left && water_bottom && !water_right) {
		static TileTemplate desert_water_three_flank_left = { .subtiles = {
			{119, 103, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{120, 44, 44},     // left 120 needs horizontal flip
			{119, 104, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_three_flank_left.vflip, 0, sizeof(desert_water_three_flank_left.vflip));
			memset(desert_water_three_flank_left.hflip, 0, sizeof(desert_water_three_flank_left.hflip));

			// Top row
			desert_water_three_flank_left.vflip[0][0] = true;  // 119 (top-left)
			desert_water_three_flank_left.hflip[0][0] = true;  // 119 (top-left)
			desert_water_three_flank_left.vflip[0][1] = true;  // 103 (top-center)
			desert_water_three_flank_left.vflip[0][2] = true;  // 119 (top-right)
			// Middle row
			desert_water_three_flank_left.hflip[1][0] = true;  // 120 (middle-left), 44 (middle-center) & 120 (middle-right) — no flip
			// Bottom row
			desert_water_three_flank_left.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_three_flank_left;
	}

	if (water_top && water_right && water_bottom && !water_left) {
		static TileTemplate desert_water_three_flank_right = { .subtiles = {
			{119, 103, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{44, 44, 120},     // left 120 needs horizontal flip
			{119, 104, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_three_flank_right.vflip, 0, sizeof(desert_water_three_flank_right.vflip));
			memset(desert_water_three_flank_right.hflip, 0, sizeof(desert_water_three_flank_right.hflip));

			// Top row
			desert_water_three_flank_right.vflip[0][0] = true;  // 119 (top-left)
			desert_water_three_flank_right.hflip[0][0] = true;  // 119 (top-left)
			desert_water_three_flank_right.vflip[0][1] = true;  // 103 (top-center)
			desert_water_three_flank_right.vflip[0][2] = true;  // 119 (top-right)
			// Bottom row
			desert_water_three_flank_right.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_three_flank_right;
	}

	if (water_left && water_right && water_top && !water_bottom) {
		static TileTemplate desert_water_three_flank_top = { .subtiles = {
			{119, 103, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{120, 44, 120},     // left 120 needs horizontal flip
			{119, 44, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_three_flank_top.vflip, 0, sizeof(desert_water_three_flank_top.vflip));
			memset(desert_water_three_flank_top.hflip, 0, sizeof(desert_water_three_flank_top.hflip));

			// Top row
			desert_water_three_flank_top.vflip[0][0] = true;  // 119 (top-left)
			desert_water_three_flank_top.hflip[0][0] = true;  // 119 (top-left)
			desert_water_three_flank_top.vflip[0][1] = true;  // 103 (top-center)
			desert_water_three_flank_top.vflip[0][2] = true;  // 119 (top-right)
			// Middle row
			desert_water_three_flank_top.hflip[1][0] = true;  // 120 (middle-left), 44 (middle-center) & 120 (middle-right) — no flip
			// Bottom row
			desert_water_three_flank_top.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_three_flank_top;
	}

	if (water_left && water_right && water_bottom && !water_top) {
		static TileTemplate desert_water_three_flank_bottom = { .subtiles = {
			{119, 44, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{120, 44, 120},     // left 120 needs horizontal flip
			{119, 104, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_three_flank_bottom.vflip, 0, sizeof(desert_water_three_flank_bottom.vflip));
			memset(desert_water_three_flank_bottom.hflip, 0, sizeof(desert_water_three_flank_bottom.hflip));

			// Top row
			desert_water_three_flank_bottom.vflip[0][0] = true;  // 119 (top-left)
			desert_water_three_flank_bottom.hflip[0][0] = true;  // 119 (top-left)
			desert_water_three_flank_bottom.vflip[0][2] = true;  // 119 (top-right)
			// Middle row
			desert_water_three_flank_bottom.hflip[1][0] = true;  // 120 (middle-left), 44 (middle-center) & 120 (middle-right) — no flip
			// Bottom row
			desert_water_three_flank_bottom.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_three_flank_bottom;
	}

	// 🧩 Water corner edge cases (dual flanks)
	if (water_top && water_left) {
		static TileTemplate desert_water_top_left_corner = { .subtiles = {
			{119, 103, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{120, 44, 44},     // left 120 needs horizontal flip
			{119, 44, 44}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_top_left_corner.vflip, 0, sizeof(desert_water_top_left_corner.vflip));
			memset(desert_water_top_left_corner.hflip, 0, sizeof(desert_water_top_left_corner.hflip));

			// Top row
			desert_water_top_left_corner.vflip[0][0] = true;  // 119 (top-left)
			desert_water_top_left_corner.hflip[0][0] = true;  // 119 (top-left)
			desert_water_top_left_corner.vflip[0][1] = true;  // 103 (top-center)
			desert_water_top_left_corner.vflip[0][2] = true;  // 119 (top-right)
			// Middle row
			desert_water_top_left_corner.hflip[1][0] = true;  // 120 (middle-left), 44 (middle-center) & 120 (middle-right) — no flip
			// Bottom row
			desert_water_top_left_corner.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_top_left_corner;
	}

	if (water_top && water_right) {
		static TileTemplate desert_water_top_right_corner = { .subtiles = {
			{119, 103, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{44, 44, 120},     // left 120 needs horizontal flip
			{44, 44, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_top_right_corner.vflip, 0, sizeof(desert_water_top_right_corner.vflip));
			memset(desert_water_top_right_corner.hflip, 0, sizeof(desert_water_top_right_corner.hflip));

			// Top row
			desert_water_top_right_corner.vflip[0][0] = true;  // 119 (top-left)
			desert_water_top_right_corner.hflip[0][0] = true;  // 119 (top-left)
			desert_water_top_right_corner.vflip[0][1] = true;  // 103 (top-center)
			desert_water_top_right_corner.vflip[0][2] = true;  // 119 (top-right)

			initialized = true;
		}
		return &desert_water_top_right_corner;
	}

	if (water_bottom && water_left) {
		static TileTemplate desert_water_bottom_left_corner = { .subtiles = {
			{119, 44, 44},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{120, 44, 44},     // left 120 needs horizontal flip
			{119, 104, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_bottom_left_corner.vflip, 0, sizeof(desert_water_bottom_left_corner.vflip));
			memset(desert_water_bottom_left_corner.hflip, 0, sizeof(desert_water_bottom_left_corner.hflip));

			// Top row
			desert_water_bottom_left_corner.vflip[0][0] = true;  // 119 (top-left)
			desert_water_bottom_left_corner.hflip[0][0] = true;  // 119 (top-left)
			// Middle row
			desert_water_bottom_left_corner.hflip[1][0] = true;  // 120 (middle-left), 44 (middle-center) & 120 (middle-right) — no flip
			// Bottom row
			desert_water_bottom_left_corner.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_bottom_left_corner;
	}

	if (water_bottom && water_right) {
		static TileTemplate desert_water_bottom_right_corner = { .subtiles = {
			{44, 44, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{44, 44, 120},     // left 120 needs horizontal flip
			{119, 104, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_bottom_right_corner.vflip, 0, sizeof(desert_water_bottom_right_corner.vflip));
			memset(desert_water_bottom_right_corner.hflip, 0, sizeof(desert_water_bottom_right_corner.hflip));

			// Top row
			desert_water_bottom_right_corner.vflip[0][2] = true;  // 119 (top-right)
			// Bottom row
			desert_water_bottom_right_corner.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_bottom_right_corner;
	}

	// 🧩 Straight water flanks
	if (water_top && water_bottom) {
		static TileTemplate desert_water_vertical = { .subtiles = {
			{119, 103, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{44, 44, 44},     // left 120 needs horizontal flip
			{119, 104, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_vertical.vflip, 0, sizeof(desert_water_vertical.vflip));
			memset(desert_water_vertical.hflip, 0, sizeof(desert_water_vertical.hflip));

			// Top row
			desert_water_vertical.vflip[0][0] = true;  // 119 (top-left)
			desert_water_vertical.hflip[0][0] = true;  // 119 (top-left)
			desert_water_vertical.vflip[0][1] = true;  // 103 (top-center)
			desert_water_vertical.vflip[0][2] = true;  // 119 (top-right)
			// Bottom row
			desert_water_vertical.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_vertical;
	}

	if (water_left && water_right) {
		static TileTemplate desert_water_horizontal = { .subtiles = {
			{119, 44, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{120, 44, 120},     // left 120 needs horizontal flip
			{119, 44, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_horizontal.vflip, 0, sizeof(desert_water_horizontal.vflip));
			memset(desert_water_horizontal.hflip, 0, sizeof(desert_water_horizontal.hflip));

			// Top row
			desert_water_horizontal.vflip[0][0] = true;  // 119 (top-left)
			desert_water_horizontal.hflip[0][0] = true;  // 119 (top-left)
			desert_water_horizontal.vflip[0][2] = true;  // 119 (top-right)
			// Middle row
			desert_water_horizontal.hflip[1][0] = true;  // 120 (middle-left), 44 (middle-center) & 120 (middle-right) — no flip
			// Bottom row
			desert_water_horizontal.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_horizontal;
	}

	if (water_top) {
		static TileTemplate desert_water_top_blend = { .subtiles = {
			{119, 103, 119},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{44, 44, 44},     // left 120 needs horizontal flip
			{44, 104, 44}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_top_blend.vflip, 0, sizeof(desert_water_top_blend.vflip));
			memset(desert_water_top_blend.hflip, 0, sizeof(desert_water_top_blend.hflip));

			// Top row
			desert_water_top_blend.vflip[0][0] = true;  // 119 (top-left)
			desert_water_top_blend.hflip[0][0] = true;  // 119 (top-left)
			desert_water_top_blend.vflip[0][1] = true;  // 103 (top-center)
			desert_water_top_blend.vflip[0][2] = true;  // 119 (top-right)

			initialized = true;
		}
		return &desert_water_top_blend;
	}

	if (water_bottom) {
		static TileTemplate desert_water_bottom_blend = { .subtiles = {
			{44, 44, 44},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{44, 44, 44},     // left 120 needs horizontal flip
			{119, 104, 119}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_bottom_blend.vflip, 0, sizeof(desert_water_bottom_blend.vflip));
			memset(desert_water_bottom_blend.hflip, 0, sizeof(desert_water_bottom_blend.hflip));

			// Bottom row
			desert_water_bottom_blend.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_bottom_blend;
	}

	if (water_left) {
		static TileTemplate desert_water_left_blend = { .subtiles = {
			{119, 44, 44},    // top row (left 119 double-flip: vertical & horizontal; 103 and 119 only vertical)
			{120, 44, 44},     // left 120 needs horizontal flip
			{119, 44, 44}     // left 119 needs horizontal flip
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_left_blend.vflip, 0, sizeof(desert_water_left_blend.vflip));
			memset(desert_water_left_blend.hflip, 0, sizeof(desert_water_left_blend.hflip));

			// Top row
			desert_water_left_blend.vflip[0][0] = true;  // 119 (top-left)
			desert_water_left_blend.hflip[0][0] = true;  // 119 (top-left)
			// Middle row
			desert_water_left_blend.hflip[1][0] = true;  // 120 (middle-left), 44 (middle-center) & 120 (middle-right) — no flip
			// Bottom row
			desert_water_left_blend.hflip[2][0] = true;  // 119 (bottom-left)

			initialized = true;
		}
		return &desert_water_left_blend;
	}

	if (water_right) {
		static TileTemplate desert_water_right_blend = { .subtiles = {
			{44, 44, 119},    // top row (119 only vertical)
			{44, 44, 120},    //
			{44, 44, 119}     //
		}};
		static bool initialized = false;
		if (!initialized) {
			memset(desert_water_right_blend.vflip, 0, sizeof(desert_water_right_blend.vflip));
			memset(desert_water_right_blend.hflip, 0, sizeof(desert_water_right_blend.hflip));

			// Top row
			desert_water_right_blend.vflip[0][2] = true;  // 119 (top-right)

			initialized = true;
		}
		return &desert_water_right_blend;
	}

    // 🛣️ ROAD adjacency                                      TODO: sieht ratten-zerfressen aus...
    bool road_left   = (context[1][0] == TERRAIN_ROAD);
    bool road_right  = (context[1][2] == TERRAIN_ROAD);
    bool road_top    = (context[0][1] == TERRAIN_ROAD);
    bool road_bottom = (context[2][1] == TERRAIN_ROAD);

    // 🎯 Fully surrounded by road
    if (road_left && road_right && road_top && road_bottom) {
        static TileTemplate road_encased_blend = { .subtiles = {
            {93, 131, 133},     // flip 131 and 133 down
            {132, 44, 132},     // flip left 132
            {93, 131, 133}      // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_encased_blend.vflip, 0, sizeof(road_encased_blend.vflip));
            memset(road_encased_blend.hflip, 0, sizeof(road_encased_blend.hflip));

            // Flip 131 and 133 vertically in top row
            road_encased_blend.vflip[0][1] = true;
            road_encased_blend.vflip[0][2] = true;

            // Flip left 132 horizontally in middle row
            road_encased_blend.hflip[1][0] = true;

            initialized = true;
        }
        return &road_encased_blend;
    }

    // 🧩 3-flank road blends
    if (road_top && road_left && road_bottom && !road_right) {
        static TileTemplate road_three_flank_left = { .subtiles = {
            {93, 131, 133},     // flip 131 and 133 down
            {132, 44, 44},      // flip left 132
            {93, 131, 133}      // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_three_flank_left.vflip, 0, sizeof(road_three_flank_left.vflip));
            memset(road_three_flank_left.hflip, 0, sizeof(road_three_flank_left.hflip));

            // Flip 131 and 133 vertically in top row
            road_three_flank_left.vflip[0][1] = true;
            road_three_flank_left.vflip[0][2] = true;

            // Flip left 132 horizontally in middle row
            road_three_flank_left.hflip[1][0] = true;

            initialized = true;
        }
        return &road_three_flank_left;
    }

    if (road_top && road_right && road_bottom && !road_left) {
        static TileTemplate road_three_flank_right = { .subtiles = {
            {93, 131, 133},     // flip 131 and 133 down
            {44, 44, 132},      //
            {93, 131, 133}      // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_three_flank_right.vflip, 0, sizeof(road_three_flank_right.vflip));
            memset(road_three_flank_right.hflip, 0, sizeof(road_three_flank_right.hflip));

            // Flip 131 and 133 vertically in top row
            road_three_flank_right.vflip[0][1] = true;
            road_three_flank_right.vflip[0][2] = true;

            initialized = true;
        }
        return &road_three_flank_right;
    }

    if (road_left && road_right && road_top && !road_bottom) {
        static TileTemplate road_three_flank_top = { .subtiles = {
            {93, 131, 133},     // flip 131 and 133 down
            {132, 44, 132},     // flip left 132
            {93, 44, 133}       // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_three_flank_top.vflip, 0, sizeof(road_three_flank_top.vflip));
            memset(road_three_flank_top.hflip, 0, sizeof(road_three_flank_top.hflip));

            // Flip 131 and 133 vertically in top row
            road_three_flank_top.vflip[0][1] = true;
            road_three_flank_top.vflip[0][2] = true;

            // Flip left 132 horizontally in middle row
            road_three_flank_top.hflip[1][0] = true;

            initialized = true;
        }
        return &road_three_flank_top;
    }

    if (road_left && road_right && road_bottom && !road_top) {
        static TileTemplate road_three_flank_bottom = { .subtiles = {
            {93, 44, 133},      // flip 133 down
            {132, 44, 132},     // flip left 132
            {93, 131, 133}      // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_three_flank_bottom.vflip, 0, sizeof(road_three_flank_bottom.vflip));
            memset(road_three_flank_bottom.hflip, 0, sizeof(road_three_flank_bottom.hflip));

            // Flip 133 vertically in top row
            road_three_flank_bottom.vflip[0][2] = true;

            // Flip left 132 horizontally in middle row
            road_three_flank_bottom.hflip[1][0] = true;

            initialized = true;
        }
        return &road_three_flank_bottom;
    }

    // 🧩 road corner edge cases (dual flanks)
    if (road_top && road_left) {
        static TileTemplate road_top_left_corner = { .subtiles = {
            {93, 131, 133},     // flip 131 and 133 down
            {132, 44, 44},      // flip left 132
            {93, 44, 44}        // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_top_left_corner.vflip, 0, sizeof(road_top_left_corner.vflip));
            memset(road_top_left_corner.hflip, 0, sizeof(road_top_left_corner.hflip));

            // Flip 131 and 133 vertically in top row
            road_top_left_corner.vflip[0][1] = true;
            road_top_left_corner.vflip[0][2] = true;

            // Flip left 132 horizontally in middle row
            road_top_left_corner.hflip[1][0] = true;

            initialized = true;
        }
        return &road_top_left_corner;
    }

    if (road_top && road_right) {
        static TileTemplate road_top_right_corner = { .subtiles = {
            {93, 131, 133},     // flip 131 and 133 down
            {44, 44, 132},     //
            {44, 44, 133}      // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_top_right_corner.vflip, 0, sizeof(road_top_right_corner.vflip));
            memset(road_top_right_corner.hflip, 0, sizeof(road_top_right_corner.hflip));

            // Flip 131 and 133 vertically in top row
            road_top_right_corner.vflip[0][1] = true;
            road_top_right_corner.vflip[0][2] = true;

            initialized = true;
        }
        return &road_top_right_corner;
    }

    if (road_bottom && road_left) {
        static TileTemplate road_bottom_left_corner = { .subtiles = {
            {93, 44, 44},       //
            {132, 44, 44},      // flip left 132
            {93, 131, 133}      // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_bottom_left_corner.vflip, 0, sizeof(road_bottom_left_corner.vflip));
            memset(road_bottom_left_corner.hflip, 0, sizeof(road_bottom_left_corner.hflip));

            // Flip left 132 horizontally in middle row
            road_bottom_left_corner.hflip[1][0] = true;

            initialized = true;
        }
        return &road_bottom_left_corner;
    }

    if (road_bottom && road_right) {
        static TileTemplate road_bottom_right_corner = { .subtiles = {
            {44, 44, 133},      // flip 133 down
            {44, 44, 132},      // flip left 132
            {93, 131, 133}      // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_bottom_right_corner.vflip, 0, sizeof(road_bottom_right_corner.vflip));
            memset(road_bottom_right_corner.hflip, 0, sizeof(road_bottom_right_corner.hflip));

            // Flip 131 and 133 vertically in top row
            road_bottom_right_corner.vflip[0][2] = true;

            initialized = true;
        }
        return &road_bottom_right_corner;
    }

    // 🛣️ road blends
    if (road_top && road_bottom) {
        static TileTemplate road_vertical = { .subtiles = {
            {93, 131, 133},     // flip 131 and 133 down
            {44, 44, 44},       //
            {93, 131, 133}      // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_vertical.vflip, 0, sizeof(road_vertical.vflip));
            memset(road_vertical.hflip, 0, sizeof(road_vertical.hflip));

            // Flip 131 and 133 vertically in top row
            road_vertical.vflip[0][1] = true;
            road_vertical.vflip[0][2] = true;

            initialized = true;
        }
        return &road_vertical;
    }

    if (road_left && road_right) {
        static TileTemplate road_horizontal = { .subtiles = {
            {93, 44, 133},      // flip 133 down
            {132, 44, 132},     // flip left 132
            {93, 44, 133}       // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_horizontal.vflip, 0, sizeof(road_horizontal.vflip));
            memset(road_horizontal.hflip, 0, sizeof(road_horizontal.hflip));

            // Flip 133 vertically in top row
            road_horizontal.vflip[0][2] = true;

            // Flip left 132 horizontally in middle row
            road_horizontal.hflip[1][0] = true;

            initialized = true;
        }
        return &road_horizontal;
    }

    if (road_top) {
        static TileTemplate road_top_blend = { .subtiles = {
            {93, 131, 133},     // flip 131 and 133 down
            {44, 44, 44},       //
            {44, 44, 44}        // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_top_blend.vflip, 0, sizeof(road_top_blend.vflip));
            memset(road_top_blend.hflip, 0, sizeof(road_top_blend.hflip));

            // Flip 131 and 133 vertically in top row
            road_top_blend.vflip[0][1] = true;
            road_top_blend.vflip[0][2] = true;

            initialized = true;
        }
        return &road_top_blend;
    }

    if (road_bottom) {
        static TileTemplate road_bottom_blend = { .subtiles = {
            {44, 44, 44},       //
            {44, 44, 44},       //
            {93, 131, 133}      //
        }};
        return &road_bottom_blend;
    }

    if (road_left) {
        static TileTemplate road_left_blend = { .subtiles = {
            {93, 44, 44},     //
            {132, 44, 44},     // flip left 132
            {93, 44, 44}      // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_left_blend.vflip, 0, sizeof(road_left_blend.vflip));
            memset(road_left_blend.hflip, 0, sizeof(road_left_blend.hflip));

            // Flip left 132 horizontally in middle row
            road_left_blend.hflip[1][0] = true;

            initialized = true;
        }
        return &road_left_blend;
    }

    if (road_right) {
        static TileTemplate road_right_blend = { .subtiles = {
            {44, 44, 133},     // flip 133 down
            {44, 44, 132},     //
            {44, 44, 133}      // no flip
        }};
        static bool initialized = false;
        if (!initialized) {
            memset(road_right_blend.vflip, 0, sizeof(road_right_blend.vflip));
            memset(road_right_blend.hflip, 0, sizeof(road_right_blend.hflip));

            // Flip 133 vertically in top row
            road_right_blend.vflip[0][2] = true;

            initialized = true;
        }
        return &road_right_blend;
    }

    // END
    return NULL;
}

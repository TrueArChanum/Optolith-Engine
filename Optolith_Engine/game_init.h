
//  game_init.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/*
TODO clean up all crap but:
void game_init(void);
void game_shutdown(void);
and put it into another "main game module..."
*/

#pragma once

#include "sprite_renderer.h"

typedef struct {
    //Hero
    SpriteSheet* hero_human_male_sheet;
    SpriteSheet* hero_human_female_sheet;
    SpriteSheet* hero_robot_binary_sheet;
    SpriteSheet* hero_robot_ternary_sheet;
    SpriteSheet* hero_robot_quantum_sheet;
    SpriteSheet* hero_mystic_primordial_sheet;
    SpriteSheet* hero_mystic_undefined_sheet;
    SpriteSheet* hero_mystic_transgender_sheet;

    SpriteSheet* bourbon_sheet;
    SpriteSheet* franz_sheet;
    SpriteSheet* priscilla_sheet;

    // Terrain
    SpriteSheet* terrain_sheet_0;
    SpriteSheet* terrain_sheet;
    SpriteSheet* house_sheet;
    SpriteSheet* cave_sheet;
    SpriteSheet* arrow_sheet;
    SpriteSheet* katana_sheet;
    SpriteSheet* flail_sheet;
    SpriteSheet* spear_sheet;
    SpriteSheet* fist_sheet;
    SpriteSheet* fangs_sheet;
    SpriteSheet* shuriken_sheet;
    SpriteSheet* skeleton_sheet;
    SpriteSheet* bat_sheet;
    SpriteSheet* succubus_sheet;
    SpriteSheet* boss_sheet;
    SpriteSheet* tentacle_1_sheet;
    SpriteSheet* tentacle_2_sheet;
    SpriteSheet* commands_sheet;
    SpriteSheet* commands2_sheet;
    SpriteSheet* blaze_sheet;
    SpriteSheet* freeze_sheet;
    SpriteSheet* dialog_box_frame;
    SpriteSheet* boulder_sheet;

    // Chess
    SpriteSheet* chess_white_king;
    SpriteSheet* chess_white_queen;
    SpriteSheet* chess_white_rook_K;
    SpriteSheet* chess_white_rook_Q;
    SpriteSheet* chess_white_bishop_K;
    SpriteSheet* chess_white_bishop_Q;
    SpriteSheet* chess_white_knight_K;
    SpriteSheet* chess_white_knight_Q;
    SpriteSheet* chess_white_pawn;  // 🥺 pawns don’t need variants

    SpriteSheet* chess_black_king;
    SpriteSheet* chess_black_queen;
    SpriteSheet* chess_black_rook_K;
    SpriteSheet* chess_black_rook_Q;
    SpriteSheet* chess_black_bishop_K;
    SpriteSheet* chess_black_bishop_Q;
    SpriteSheet* chess_black_knight_K;
    SpriteSheet* chess_black_knight_Q;
    SpriteSheet* chess_black_pawn;

    SpriteSheet* chess_arrow_head;

    //TODO Kingdom
    SpriteSheet* npc_grandma_sheet;
    SpriteSheet* npc_witch_sheet;
    SpriteSheet* npc_thief_sheet;
    SpriteSheet* npc_life_deleter_sheet;

    // Shaia
    SpriteSheet* shaia_sheet;

} SpriteSheets;

// Global for all Spritesheets
extern SpriteSheets g_sheets;
extern SpriteSheet* starter_cursor_sprite;

// 🪄 Magic: compatibility macros
#define hero_human_male_sheet           (g_sheets.hero_human_male_sheet)
#define hero_human_female_sheet         (g_sheets.hero_human_female_sheet)
#define hero_robot_binary_sheet         (g_sheets.hero_robot_binary_sheet)
#define hero_robot_ternary_sheet        (g_sheets.hero_robot_ternary_sheet)
#define hero_robot_quantum_sheet        (g_sheets.hero_robot_quantum_sheet)
#define hero_mystic_primordial_sheet    (g_sheets.hero_mystic_primordial_sheet)
#define hero_mystic_undefined_sheet     (g_sheets.hero_mystic_undefined_sheet)
#define hero_mystic_transgender_sheet   (g_sheets.hero_mystic_transgender_sheet)

#define bourbon_sheet          (g_sheets.bourbon_sheet)
#define franz_sheet            (g_sheets.franz_sheet)
#define priscilla_sheet        (g_sheets.priscilla_sheet)

#define terrain_sheet_0        (g_sheets.terrain_sheet_0)
#define terrain_sheet          (g_sheets.terrain_sheet)
#define house_sheet            (g_sheets.house_sheet)
#define cave_sheet             (g_sheets.cave_sheet)

#define arrow_sheet            (g_sheets.arrow_sheet)
#define katana_sheet           (g_sheets.katana_sheet)
#define flail_sheet            (g_sheets.flail_sheet)
#define spear_sheet            (g_sheets.spear_sheet)
#define fist_sheet             (g_sheets.fist_sheet)
#define fangs_sheet            (g_sheets.fangs_sheet)
#define shuriken_sheet         (g_sheets.shuriken_sheet)

#define skeleton_sheet         (g_sheets.skeleton_sheet)
#define bat_sheet              (g_sheets.bat_sheet)

#define succubus_sheet         (g_sheets.succubus_sheet)
#define boss_sheet             (g_sheets.boss_sheet)
#define tentacle_1_sheet       (g_sheets.tentacle_1_sheet)
#define tentacle_2_sheet       (g_sheets.tentacle_2_sheet)

#define commands_sheet         (g_sheets.commands_sheet)
#define commands2_sheet        (g_sheets.commands2_sheet)

#define blaze_sheet            (g_sheets.blaze_sheet)
#define freeze_sheet           (g_sheets.freeze_sheet)

#define dialog_box_frame       (g_sheets.dialog_box_frame)
#define boulder_sheet          (g_sheets.boulder_sheet)

// Chess
#define chess_white_king       (g_sheets.chess_white_king)
#define chess_white_queen      (g_sheets.chess_white_queen)
#define chess_white_rook_K     (g_sheets.chess_white_rook_K)
#define chess_white_rook_Q     (g_sheets.chess_white_rook_Q)
#define chess_white_bishop_K   (g_sheets.chess_white_bishop_K)
#define chess_white_bishop_Q   (g_sheets.chess_white_bishop_Q)
#define chess_white_knight_K   (g_sheets.chess_white_knight_K)
#define chess_white_knight_Q   (g_sheets.chess_white_knight_Q)
#define chess_white_pawn       (g_sheets.chess_white_pawn)

#define chess_black_king       (g_sheets.chess_black_king)
#define chess_black_queen      (g_sheets.chess_black_queen)
#define chess_black_rook_K     (g_sheets.chess_black_rook_K)
#define chess_black_rook_Q     (g_sheets.chess_black_rook_Q)
#define chess_black_bishop_K   (g_sheets.chess_black_bishop_K)
#define chess_black_bishop_Q   (g_sheets.chess_black_bishop_Q)
#define chess_black_knight_K   (g_sheets.chess_black_knight_K)
#define chess_black_knight_Q   (g_sheets.chess_black_knight_Q)
#define chess_black_pawn       (g_sheets.chess_black_pawn)

#define chess_arrow_head       (g_sheets.chess_arrow_head)

//TODO Kingdom
#define npc_grandma_sheet           (g_sheets.npc_grandma_sheet)
#define npc_witch_sheet             (g_sheets.npc_witch_sheet)
#define npc_thief_sheet             (g_sheets.npc_thief_sheet)
#define npc_life_deleter_sheet      (g_sheets.npc_life_deleter_sheet)
// Shaia
#define shaia_sheet                 (g_sheets.shaia_sheet)

//NOTE: more stuff in struct "RendererContext" -> OpenGL_context.h

//BEGIN keep that; remove everything else!
// 💰 load assets for all games
void game_init(void);
void game_shutdown(void);
//END keep that

// 🚀 General Setup
void load_all_sprite_sheets_gl(void);
void free_all_sprite_sheets(void);
void init_zonen(Kaempfer* k);

// 🧍 Hero
void initialize_player_unit(GameState* game);
void initialisiereHeld(GameState* state, int px, int py, bool assign_gear);

// 🧌 Enemy Setup
void initialisiereKaempfer(Kaempfer* k, const char* name, uint8_t kraft, uint8_t geschw, uint8_t wf, uint8_t konsti, Schadentyp typ);

// 🛍️ Vendors
void initialize_vendors(GameState* game, int base_x, int base_y);

// 🎭 Species-based Sprite
SpriteSheet* get_hero_sprite_sheet(int species, int gender);

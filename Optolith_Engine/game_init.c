
//  game_init.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "game_init.h"
#include "OpenGL_context.h"
#include "asset_manager.h"
#include "frame_time.h"
#include "game_state.h"
#include "gold_system.h"
#include "movement.h"
#include "rules.h"
#include "affiliation.h"
#include "sprite_draw.h"
#include "portrait.h"
#include "metzler_materials.h"

SpriteSheets g_sheets = {0};

SpriteSheet* starter_cursor_sprite = NULL;

static void init_shared_assets(void) {

    // Darkness / rect / overlay
    batch_init_gl(&darkness_batch_gl, g_white, 1024);
    darkness_batch_gl.batch.debug_name = "darkness_batch_gl";

    batch_init_gl(&rect_batch_gl, g_white, 16384);       // minimap needs more than: 1024; was 2048 but Metzler 2D map wants more...
    rect_batch_gl.batch.debug_name = "rect_batch_gl";

    // Text batch (used by draw_text_gl / chess)
    batch_init_gl(&text_batch_gl, g_white, 1024);
    text_batch_gl.batch.debug_name = "text_batch_gl";

    // Cursor batch
    batch_init_gl(&cursor_batch_gl, g_white, 1);
    cursor_batch_gl.batch.debug_name = "cursor_batch_gl";

}

static void init_main_game_assets(void) {

    starter_background_gl = asset_load_texture("starter_background.png");
    starter_cursor_sprite = create_atlas_sprite_gl(71);

    // Darkness Mask
    batch_init_gl(&overlay_batch_gl, g_white, 1024);
    overlay_batch_gl.batch.debug_name = "overlay_batch_gl";

    // Starter menu background (make sure starter_background_gl is a valid GLTexture)
    batch_init_gl(&menu_batch_gl, starter_background_gl, 1);
    menu_batch_gl.batch.debug_name = "menu_batch_gl";

    // Solid white batch (preview bars, etc.)
    GLTexture white_tex = gl_create_white_1x1();
    batch_init_gl(&solid_batch_gl, white_tex, 256);
    solid_batch_gl.batch.debug_name = "solid_batch_gl";

    batch_init_gl(&hud_batch_gl, g_white, 64);
    hud_batch_gl.batch.debug_name = "hud_batch_gl";

    // Effects / projectiles / units / terrain / water batches
    batch_init_gl(&effects_batch_gl, atlas_units_texture, 256);
    effects_batch_gl.batch.debug_name = "effects_batch_gl";

    batch_init_gl(&projectiles_batch_gl, atlas_units_texture, 256);
    projectiles_batch_gl.batch.debug_name = "projectiles_batch_gl";

    batch_init_gl(&units_batch_gl, atlas_units_texture, 2048);
    units_batch_gl.batch.debug_name = "units_batch_gl";

    batch_init_gl(&terrain_batch_gl, atlas_terrain_texture, 8192);
    terrain_batch_gl.batch.debug_name = "terrain_batch_gl";

    batch_init_gl(&water_batch_gl, atlas_terrain_texture, 8192);
    water_batch_gl.batch.debug_name = "water_batch_gl";

    // UI command batches (used by draw_sprite_gl and menus/chess UI)
    batch_init_gl(&ui_batch_commands,  commands_sheet->gltex,  1024);
    ui_batch_commands.batch.debug_name = "ui_batch_commands";

    batch_init_gl(&ui_batch_commands2, commands2_sheet->gltex, 1024);
    ui_batch_commands2.batch.debug_name = "ui_batch_commands2";

    // Boss batches
    batch_init_gl(&boss_batch_succubus,  succubus_sheet->gltex,  256);
    boss_batch_succubus.batch.debug_name = "boss_batch_succubus";

    batch_init_gl(&boss_batch_kraken,    boss_sheet->gltex,      256);
    boss_batch_kraken.batch.debug_name = "boss_batch_kraken";

    batch_init_gl(&boss_batch_tentacle1, tentacle_1_sheet->gltex, 256);
    boss_batch_tentacle1.batch.debug_name = "boss_batch_tentacle1";

    batch_init_gl(&boss_batch_tentacle2, tentacle_2_sheet->gltex, 256);
    boss_batch_tentacle2.batch.debug_name = "boss_batch_tentacle2";

    batch_init_gl(&portraits_batch_gl, g_white, 128);
    portraits_batch_gl.batch.debug_name = "portraits_batch_gl";

    g_portrait_sheet1 = asset_load_texture("Assets/Portraits_1.png");
    g_portrait_sheet2 = asset_load_texture("Assets/Portraits_2.png");

    g_portrait_frame  = asset_load_texture("Assets/Style_Frame.png");
}

static void init_shaia_assets(void) {

    // Ruin Runners Shaia
    batch_init_gl(&shaia_batch_gl, g_white, 256);       // NOTE: OpenGL_context.h -> typedef struct { SpriteBatchGL shaia; ...} RendererContext;
    shaia_batch_gl.batch.debug_name = "shaia_batch_gl";
    batch_init_gl(&shaia_bg_left_batch_gl,   g_white, 64);
    shaia_bg_left_batch_gl.batch.debug_name   = "shaia_bg_left";
    batch_init_gl(&shaia_bg_center_batch_gl, g_white, 64);
    shaia_bg_center_batch_gl.batch.debug_name = "shaia_bg_center";
    batch_init_gl(&shaia_bg_right_batch_gl,  g_white, 64);
    shaia_bg_right_batch_gl.batch.debug_name  = "shaia_bg_right";
    batch_init_gl(&shaia_bg_portcullis_batch_gl,  g_white, 64);
    shaia_bg_portcullis_batch_gl.batch.debug_name  = "shaia_bg_portcullis_batch_gl";
    batch_init_gl(&shaia_tile_batch,  g_white, 1024);
    shaia_tile_batch.batch.debug_name  = "shaia_tile_batch";
    batch_init_gl(&shaia_hud_batch_gl,  g_white, 64);
    shaia_hud_batch_gl.batch.debug_name = "shaia_hud_batch_gl";
    batch_init_gl(&shaia_face_batch_gl,  g_white, 64);
    shaia_face_batch_gl.batch.debug_name = "shaia_face_batch_gl";

}

static void init_clanker_assets(void) {
    // Clanker
    tex_goldpile_gl = asset_load_texture("Assets/GoldPile.png");

    clanker_white_tex = gl_create_white_1x1();
    batch_init_gl(&clanker_bg_batch,    (GLTexture){0},          256);
    clanker_bg_batch.batch.debug_name = "clanker_bg_batch";
    batch_init_gl(&clanker_solid_batch, clanker_white_tex,      2048);
    clanker_solid_batch.batch.debug_name = "clanker_solid_batch";
}

static void init_slots_assets(void) {
    // Slotmachine
    if (!tex_symbols.id) {
        tex_symbols = asset_load_texture("Assets/symbols2.png");
    }
    tex_chassis     = asset_load_texture("Assets/slotmachine2.png");
    tex_lever       = asset_load_texture("Assets/lever.png");
    tex_currency    = asset_load_texture("Assets/currency.png");
}

static void init_wurm_assets(void) {
    // Wurm
    worm_texture = asset_load_texture("Assets/atlas_worm.png");

    if (!tex_symbols.id) {
        tex_symbols = asset_load_texture("Assets/symbols2.png");
    }

    batch_init_gl(&wurm_bg_batch_gl, g_white, 64);
    wurm_bg_batch_gl.batch.debug_name = "wurm_bg_batch_gl";

    batch_init_gl(&wurm_food_batch_gl, tex_symbols, 256);
    wurm_food_batch_gl.batch.debug_name = "wurm_food_batch_gl";

    batch_init_gl(&wurm_hud_batch_gl, tex_symbols, 12);
    wurm_hud_batch_gl.batch.debug_name = "wurm_hud_batch_gl";

    batch_init_gl(&wurm_terrain_batch_gl, worm_texture, 4096); //was 2048
    wurm_terrain_batch_gl.batch.debug_name = "wurm_terrain_batch_gl";

    batch_init_gl(&wurm_flash_batch_gl, g_white, 1);
    wurm_flash_batch_gl.batch.debug_name = "wurm_flash_batch_gl";

    batch_init_gl(&wurm_marker_batch_gl, g_white, 32);
    wurm_marker_batch_gl.batch.debug_name = "wurm_marker_batch_gl";

    batch_init_gl(&wurm_glow_batch_gl, g_white, 1024);
    wurm_glow_batch_gl.batch.debug_name = "wurm_glow_batch_gl";

    batch_init_gl(&wurm_worm_batch_gl, worm_texture, 1024);
    wurm_worm_batch_gl.batch.debug_name = "wurm_worm_batch_gl";

    batch_init_gl(&wurm_particle_batch_gl, g_white, 512);
    wurm_particle_batch_gl.batch.debug_name = "wurm_particle_batch_gl";
}

void game_init(void) {

    // NOTE: Load all sprite sheets (fills atlas_units_texture, atlas_terrain_texture,
    // commands_sheet, commands2_sheet, boss sheets, etc.)
    load_all_sprite_sheets_gl();   // shared atlases

    init_shared_assets();
    init_main_game_assets();
    init_shaia_assets();
    init_clanker_assets();
    init_slots_assets();
    init_wurm_assets();
    Materials_Init(); // NOTE: "Death Metzler" Game
}

void game_shutdown(void) {

    // Batches
    batch_free_gl(&shaia_batch_gl);
    batch_free_gl(&shaia_bg_left_batch_gl);
    batch_free_gl(&shaia_bg_center_batch_gl);
    batch_free_gl(&shaia_bg_right_batch_gl);
    batch_free_gl(&shaia_bg_portcullis_batch_gl);
    batch_free_gl(&shaia_tile_batch);

    batch_free_gl(&shaia_hud_batch_gl);
    batch_free_gl(&shaia_face_batch_gl);

    batch_free_gl(&darkness_batch_gl);
    batch_free_gl(&rect_batch_gl);
    batch_free_gl(&overlay_batch_gl);
    batch_free_gl(&hud_batch_gl);
    batch_free_gl(&text_batch_gl);

    batch_free_gl(&cursor_batch_gl);

    batch_free_gl(&ui_batch_commands);
    batch_free_gl(&ui_batch_commands2);
    batch_free_gl(&boss_batch_succubus);
    batch_free_gl(&boss_batch_kraken);
    batch_free_gl(&boss_batch_tentacle1);
    batch_free_gl(&boss_batch_tentacle2);
    batch_free_gl(&units_batch_gl);
    batch_free_gl(&menu_batch_gl);
    batch_free_gl(&effects_batch_gl);
    batch_free_gl(&projectiles_batch_gl);
    batch_free_gl(&terrain_batch_gl);
    batch_free_gl(&water_batch_gl);
    batch_free_gl(&portraits_batch_gl);
    // Wurm
    batch_free_gl(&wurm_bg_batch_gl);
    batch_free_gl(&wurm_food_batch_gl);
    batch_free_gl(&wurm_hud_batch_gl);
    batch_free_gl(&wurm_terrain_batch_gl);
    batch_free_gl(&wurm_flash_batch_gl);
    batch_free_gl(&wurm_marker_batch_gl);
    batch_free_gl(&wurm_glow_batch_gl);
    batch_free_gl(&wurm_worm_batch_gl);
    batch_free_gl(&wurm_particle_batch_gl);
    // Sprite sheets
    free_sprite_sheet_gl(&commands_sheet);
    free_sprite_sheet_gl(&commands2_sheet);
    free_sprite_sheet_gl(&succubus_sheet);
    free_sprite_sheet_gl(&boss_sheet);
    free_sprite_sheet_gl(&tentacle_1_sheet);
    free_sprite_sheet_gl(&tentacle_2_sheet);

    free_sprite_sheet_gl(&hero_human_male_sheet);
    free_sprite_sheet_gl(&hero_human_female_sheet);
    free_sprite_sheet_gl(&hero_robot_binary_sheet);
    free_sprite_sheet_gl(&hero_robot_ternary_sheet);
    free_sprite_sheet_gl(&hero_robot_quantum_sheet);
    free_sprite_sheet_gl(&hero_mystic_primordial_sheet);
    free_sprite_sheet_gl(&hero_mystic_undefined_sheet);
    free_sprite_sheet_gl(&hero_mystic_transgender_sheet);

    free_sprite_sheet_gl(&skeleton_sheet);
    free_sprite_sheet_gl(&bat_sheet);

    free_sprite_sheet_gl(&bourbon_sheet);
    free_sprite_sheet_gl(&franz_sheet);
    free_sprite_sheet_gl(&priscilla_sheet);

    free_sprite_sheet_gl(&boulder_sheet);

    free_sprite_sheet_gl(&arrow_sheet);
    free_sprite_sheet_gl(&fangs_sheet);
    free_sprite_sheet_gl(&fist_sheet);
    free_sprite_sheet_gl(&flail_sheet);
    free_sprite_sheet_gl(&katana_sheet);
    free_sprite_sheet_gl(&spear_sheet);
    free_sprite_sheet_gl(&shuriken_sheet);

    free_sprite_sheet_gl(&blaze_sheet);
    free_sprite_sheet_gl(&freeze_sheet);

    free_sprite_sheet_gl(&dialog_box_frame);

    //Chess
    free_sprite_sheet_gl(&chess_white_king);
    free_sprite_sheet_gl(&chess_white_queen);
    free_sprite_sheet_gl(&chess_white_rook_Q);
    free_sprite_sheet_gl(&chess_white_rook_K);
    free_sprite_sheet_gl(&chess_white_bishop_Q);
    free_sprite_sheet_gl(&chess_white_bishop_K);
    free_sprite_sheet_gl(&chess_white_knight_Q);
    free_sprite_sheet_gl(&chess_white_knight_K);
    free_sprite_sheet_gl(&chess_white_pawn);

    free_sprite_sheet_gl(&chess_black_king);
    free_sprite_sheet_gl(&chess_black_queen);
    free_sprite_sheet_gl(&chess_black_rook_Q);
    free_sprite_sheet_gl(&chess_black_rook_K);
    free_sprite_sheet_gl(&chess_black_bishop_Q);
    free_sprite_sheet_gl(&chess_black_bishop_K);
    free_sprite_sheet_gl(&chess_black_knight_Q);
    free_sprite_sheet_gl(&chess_black_knight_K);
    free_sprite_sheet_gl(&chess_black_pawn);
    free_sprite_sheet_gl(&chess_arrow_head);

    //Kingdom TODO
    free_sprite_sheet_gl(&npc_grandma_sheet);
    free_sprite_sheet_gl(&npc_witch_sheet);
    free_sprite_sheet_gl(&npc_thief_sheet);
    free_sprite_sheet_gl(&npc_life_deleter_sheet);
    //Shaia
    free_sprite_sheet_gl(&shaia_sheet);

    // Gold resources in gold_system.c
    free_gold_resources();

    // Standalone GL textures
    if (g_white.id) {
        glDeleteTextures(1, &g_white.id);
        g_white.id = 0;
    }
    if (clanker_white_tex.id) {
        glDeleteTextures(1, &clanker_white_tex.id);
        clanker_white_tex.id = 0;
    }
    if (tex_goldpile_gl.id) {
        glDeleteTextures(1, &tex_goldpile_gl.id);
        tex_goldpile_gl.id = 0;
    }

    if (atlas_terrain_texture.id) {
        glDeleteTextures(1, &atlas_terrain_texture.id);
        atlas_terrain_texture.id = 0;
    }
    if (starter_background_gl.id) {
        glDeleteTextures(1, &starter_background_gl.id);
        starter_background_gl.id = 0;
    }
    if (atlas_units_texture.id) {
        glDeleteTextures(1, &atlas_units_texture.id);
        atlas_units_texture.id = 0;
    }

    if (worm_texture.id) {
        glDeleteTextures(1, &worm_texture.id);
        worm_texture.id = 0;
    }

    if (tex_chassis.id) {
        glDeleteTextures(1, &tex_chassis.id);
        tex_chassis.id = 0;
    }

    if (tex_lever.id) {
        glDeleteTextures(1, &tex_lever.id);
        tex_lever.id = 0;
    }

    if (tex_currency.id) {
        glDeleteTextures(1, &tex_currency.id);
        tex_currency.id = 0;
    }

    if (g_portrait_sheet1.id) {
        glDeleteTextures(1, &g_portrait_sheet1.id);
        g_portrait_sheet1.id = 0;
    }

    if (g_portrait_sheet2.id) {
        glDeleteTextures(1, &g_portrait_sheet2.id);
        g_portrait_sheet2.id = 0;
    }

    if (g_portrait_frame.id) {
        glDeleteTextures(1, &g_portrait_frame.id);
        g_portrait_frame.id = 0;
    }
}

void load_all_sprite_sheets_gl(void) {

    SpriteSheet* cursor = create_atlas_sprite_gl(58);
    set_main_cursor_sprite(cursor);

    hero_human_male_sheet         = create_atlas_sprite_gl(0);
    hero_human_female_sheet       = create_atlas_sprite_gl(147);
    hero_robot_binary_sheet       = create_atlas_sprite_gl(25);
    hero_robot_ternary_sheet      = create_atlas_sprite_gl(9);
    hero_robot_quantum_sheet      = create_atlas_sprite_gl(148);
    hero_mystic_primordial_sheet  = create_atlas_sprite_gl(43);
    hero_mystic_undefined_sheet   = create_atlas_sprite_gl(63);
    hero_mystic_transgender_sheet = create_atlas_sprite_gl(11);

    skeleton_sheet                = create_atlas_sprite_gl(102);
    bat_sheet                     = create_atlas_sprite_gl(152);

    bourbon_sheet                 = create_atlas_sprite_gl(67);
    franz_sheet                   = create_atlas_sprite_gl(64);
    priscilla_sheet               = create_atlas_sprite_gl(15);

    boulder_sheet                 = create_atlas_sprite_gl(179);

    arrow_sheet                   = create_atlas_sprite_gl(178);
    fangs_sheet                   = create_atlas_sprite_gl(177);
    fist_sheet                    = create_atlas_sprite_gl(176);
    flail_sheet                   = create_atlas_sprite_gl(175);
    katana_sheet                  = create_atlas_sprite_gl(174);
    spear_sheet                   = create_atlas_sprite_gl(173);

    shuriken_sheet                = create_atlas_sprite_gl(172);

    blaze_sheet                   = create_atlas_sprite_gl(58);
    freeze_sheet                  = create_atlas_sprite_gl(59);

    atlas_terrain_texture         = load_terrain_atlas_gl();

    commands_sheet  = load_sprite_sheet_gl("Assets/Commands.png", 24, 24);
    commands2_sheet = load_sprite_sheet_gl("Assets/Commands2.png", CMD2_SPRITE_WIDTH, CMD2_SPRITE_HEIGHT);
    // NOTE: (16, 24), we only use the upper half of the SpriteSheet!

    succubus_sheet   = load_sprite_sheet_gl("Assets/succubus.png",       65, 65);

    boss_sheet       = load_sprite_sheet_gl("Assets/Kraken_Boss.png",    64, 96);
    tentacle_1_sheet = load_sprite_sheet_gl("Assets/tentacle_1.png",     64, 96);
    tentacle_2_sheet = load_sprite_sheet_gl("Assets/tentacle_2.png",     64, 96);

    // Menu Border
    dialog_box_frame      = create_atlas_sprite_gl(167);

    // NOTE: CHESS PIECES
    // White
    chess_white_king      = create_atlas_sprite_gl(65);
    chess_white_queen     = create_atlas_sprite_gl(86);

    chess_white_rook_Q    = create_atlas_sprite_gl(39);
    chess_white_rook_K    = create_atlas_sprite_gl(55);

    chess_white_bishop_Q  = create_atlas_sprite_gl(44);
    chess_white_bishop_K  = create_atlas_sprite_gl(46);

    chess_white_knight_Q  = create_atlas_sprite_gl(2);
    chess_white_knight_K  = create_atlas_sprite_gl(5);

    chess_white_pawn      = create_atlas_sprite_gl(69);

    // Black
    chess_black_king      = create_atlas_sprite_gl(151);
    chess_black_queen     = create_atlas_sprite_gl(147);

    chess_black_rook_Q    = create_atlas_sprite_gl(106);
    chess_black_rook_K    = create_atlas_sprite_gl(111);

    chess_black_bishop_Q  = create_atlas_sprite_gl(127);
    chess_black_bishop_K  = create_atlas_sprite_gl(126);

    chess_black_knight_Q  = create_atlas_sprite_gl(120);
    chess_black_knight_K  = create_atlas_sprite_gl(108);

    chess_black_pawn      = create_atlas_sprite_gl(101);

    chess_arrow_head      = create_atlas_sprite_gl(168);

    //TODO kingdom game NPCs
    npc_grandma_sheet           = create_atlas_sprite_gl(74);
    npc_witch_sheet             = create_atlas_sprite_gl(12);
    npc_thief_sheet             = create_atlas_sprite_gl(28);
    npc_life_deleter_sheet      = create_atlas_sprite_gl(150);
    // Shaia
    shaia_sheet                 = create_atlas_sprite_gl(158);
}

SpriteSheet* get_hero_sprite_sheet(int species, int gender) {
    switch (species) {
        case SPECIES_HUMAN:
            return (gender == GENDER_MALE) ? hero_human_male_sheet : hero_human_female_sheet;

        case SPECIES_ROBOT:
            if (gender == GENDER_BINARY) return hero_robot_binary_sheet;
            if (gender == GENDER_TERNARY) return hero_robot_ternary_sheet;
            return hero_robot_quantum_sheet;

        case SPECIES_MYSTIC:
            if (gender == GENDER_PRIMORDIAL)  return hero_mystic_primordial_sheet;
            if (gender == GENDER_UNDEFINED)   return hero_mystic_undefined_sheet;
            return hero_mystic_transgender_sheet;

        default:
            return NULL;
    }
}

void init_zonen(Kaempfer* k) {
    for (int i = 0; i < TZ_COUNT; ++i) {
        k->zonenZustand[i] = C_UNVERLETZT;
        k->zonenEffekt[i] = E_OK;
    }
}

void initialize_player_unit(GameState* game) {

    game->player->id = 0;  // Reserved ID for player

    // NOTE: Many stats are set here "hero_creation.c"
    game->player_unit.movement = calloc(1, sizeof(Movement));
    if (!game->player_unit.movement) {
        SDL_Log("❌ Failed to allocate movement for player");
        return;
    }

    movement_init(game->player_unit.movement,
                  game->player->position.x / TILE_SIZE,
                  game->player->position.y / TILE_SIZE,
                  NULL, NULL);

    game->player_unit.movement->owner = &game->player_unit;
    // 🧜‍♀️ Sync movement mode from Kaempfer to Movement 🛸
    game->player_unit.movement->mode = game->player->movementMode;

    int px = game->player->position.x;
    int py = game->player->position.y;

    game->player_unit.movement->render_x = game->player_unit.movement->target_x = px;
    game->player_unit.movement->render_y = game->player_unit.movement->target_y = py;

    game->player_unit.sprite_sheet = get_hero_sprite_sheet(
        game->player->species,
        game->player->gender
    );

    game->player_unit.kaempfer_ptr = game->player;

    init_affiliation_matrix(game->player->affiliations, game->player->species);
    game->player->alignment = ALIGNMENT_TRUE_NEUTRAL;  // 🧍 Default starting alignment TODO let player choose one in hero_creation!
    game->player->faction = FACTION_PLAYER;
    apply_alignment_bias(game->player->affiliations, game->player->alignment);

    game->player_unit.state        = UNIT_STATE_IDLE;
    game->player_unit.anim_state   = STATE_IDLE;
    game->player_unit.direction    = DOWN;
    game->player_unit.current_frame = 0;

    game->player_unit.last_frame_time = g_frame_time.ticks;
    game->player_unit.frameDuration   = 200;

    game->player_unit.anim_offset = rng_next(&world_rng) % 1000;

    game->player_unit.baseSpriteIndices[DOWN]  = 0;
    game->player_unit.baseSpriteIndices[LEFT]  = 2;
    game->player_unit.baseSpriteIndices[RIGHT] = 2;
    game->player_unit.baseSpriteIndices[UP]    = 4;

    game->player_unit.frameToDraw = game->player_unit.baseSpriteIndices[DOWN];

    game->player_unit.owns_movement = true;
}

// Hero starting gear
void initialisiereHeld(GameState* state, int px, int py, bool assign_gear) {

    Kaempfer* p = get_game_state()->player;

    p->position.x = px * TILE_SIZE;
    p->position.y = py * TILE_SIZE;

    p->active = true;
    p->istTot = false;

    // 🎲 Seed hero's personal RNG stream
    uint32_t seed = worldSeed ^ 0xDEADBEEF; // or use px/py, species, etc.
    rng_seed(&p->rng, seed);

    if (assign_gear) {
        // 🎲 Randomize starting weapon (excluding Fist at index 0)
        int weapon_index = 2 + rng_range(&p->rng, numWaffen - 2);  // Skip index 0 (Fist) & 1 (Fangs)

        p->waehlteWaffe = waffen[weapon_index];
        p->currentWeaponPtr = &waffen[weapon_index];
        p->owns_weapon = false;  // ✅ static/global weapon

        // 🎒 Add weapon to backpack
        if (state->backpack_count < MAX_BACKPACK_ITEMS) {
            Item starter_item;
            memset(&starter_item, 0, sizeof(Item));
            strncpy(starter_item.name, waffen[weapon_index].name, MAX_ITEM_NAME_LEN - 1);
            starter_item.name[MAX_ITEM_NAME_LEN - 1] = '\0';
            starter_item.weapon_ptr = &waffen[weapon_index];
            starter_item.sprite_index = starter_item.weapon_ptr->sprite_index;
            starter_item.id = weapon_index;
            starter_item.price = 100;
            starter_item.is_sold = false;
            starter_item.type = ITEM_TYPE_WEAPON;

            state->backpack[state->backpack_count++] = starter_item;
        }

        // 🛡️ 50% chance to start with armor (equipped only)
        // NOTE: If we ever add armor to backpack instead of auto-equip, set item->type = ITEM_TYPE_ARMOUR to avoid validation errors
        if (rng_bool(&p->rng)) {
            int armour_index = rng_range(&p->rng, numRuestung);
            const RuestungsElement* r = &ruestungsteile[armour_index];

            p->ruestung[0] = *r;
            p->ruestung_ptr[0] = r;
            p->owns_ruestung[0] = false;  // ✅ static/global armor
            p->ruestungAnzahl = 1;
        } else {
            p->ruestungAnzahl = 0;
        }
    }
}

// 🧑‍🤝‍🧑 Generic Vendor init
static void init_vendor(GameState* game, int index, const char* name,
                 VendorType type, SpriteSheet* sheet, int x, int y,
                 Gender gender) {

    InteractableNPC* npc = &game->interactables[index];
    npc->active = true;
    npc->type = INTERACTABLE_VENDOR;
    npc->vendor_type = type;
    npc->sprite_sheet = sheet;

    uint32_t vendor_seed =
    worldSeed ^
    ((uint32_t)(index & 0xFF) << 16) ^
    ((uint32_t)(x     & 0xFF) << 8)  ^
    ((uint32_t)(y     & 0xFF));

    rng_seed(&npc->rng, vendor_seed);

    npc->ambient_sound_count = 2;
    npc->ambient_sounds[0] = "npc_mumble_female";
    npc->ambient_sounds[1] = "npc_mumble_male";
    npc->lastAmbientSoundTime = 0;
    npc->ambientCooldownMs = 8000 + rng_range(&npc->rng, 4000); // 8–12s

    Kaempfer* k = &npc->npc;

    uint8_t kraft            = rng_range(&npc->rng, 8);
    uint8_t geschwindigkeit  = rng_range(&npc->rng, 9);
    uint8_t waffenfertigkeit = rng_range(&npc->rng, 8);
    uint8_t konstitution     = 1 + rng_range(&npc->rng, 20);

    initialisiereKaempfer(k, name, kraft, geschwindigkeit, waffenfertigkeit, konstitution, ST_TRAUMA);

    k->owns_self = false;  // ✅ Vendor Kaempfer is stack-allocated

    k->id = 160 + index;
    k->gold = 500 + rng_range(&npc->rng, 1111); // TODO Link this with clanker coin "market"
    k->xp_reward = k->level * 50;
    k->movementDelayFactor = 1 + rng_range(&npc->rng, 3);
    k->baseAiDelay = 6 + rng_range(&npc->rng, 6);
    k->pushCooldown = 30;

    init_affiliation_matrix(k->affiliations, SPECIES_HUMAN);
    k->alignment = ALIGNMENT_TRUE_NEUTRAL;
    k->faction = FACTION_VENDOR_GUILD;
    apply_alignment_bias(k->affiliations, k->alignment);
    init_zonen(k);

    k->position.x = x * TILE_SIZE;
    k->position.y = y * TILE_SIZE;
    k->active = true;

    k->gender = gender;

    if (gender == GENDER_FEMALE) {
        npc->ambient_sound_count = 1;
        npc->ambient_sounds[0] = "npc_mumble_female";
    } else {
        npc->ambient_sound_count = 1;
        npc->ambient_sounds[0] = "npc_mumble_male";
    }

    // 🎯 Weapon assignment with fallback
    int weapon_index = rng_range(&npc->rng, numWaffen);
    if (weapon_index < 0 || weapon_index >= numWaffen || waffen[weapon_index].diceType == 0) {
        SDL_Log("⚠️ Vendor '%s' assigned invalid weapon index %d — using fallback", name, weapon_index);
        weapon_index = 2;
    }

    Waffe* weapon_copy = malloc(sizeof(Waffe));     // BUG Memory leak?
    if (weapon_copy) {
        memcpy(weapon_copy, &waffen[weapon_index], sizeof(Waffe));
        k->currentWeaponPtr = weapon_copy;
        k->waehlteWaffe = *weapon_copy;
        k->owns_weapon = true;
    }

    // 🎽 Optional armor
    if (rng_bool(&npc->rng)) {
        int armour_index = rng_range(&npc->rng, numRuestung);
        const RuestungsElement* r = &ruestungsteile[armour_index];
        k->ruestung[0] = *r;
        k->ruestung_ptr[0] = r;
        k->ruestungAnzahl = 1;
    } else {
        k->ruestungAnzahl = 0;
    }

    k->movementMode = MOVE_MODE_DEFAULT;

    Unit* u = &npc->unit;
    u->type = UNIT_TYPE_VENDOR;
    u->sprite_sheet = sheet;
    u->kaempfer_ptr = k;
    u->state = UNIT_STATE_IDLE;
    u->anim_state = STATE_IDLE;
    u->direction = DOWN;
    u->current_frame = 0;

    u->last_frame_time = g_frame_time.ticks;
    u->frameDuration = 500;
    u->anim_offset = rng_next(&npc->rng) % 1000;

    u->baseSpriteIndices[DOWN]  = 0;
    u->baseSpriteIndices[LEFT]  = 2;
    u->baseSpriteIndices[RIGHT] = 2;
    u->baseSpriteIndices[UP]    = 4;
    u->frameToDraw = u->baseSpriteIndices[u->direction] + u->current_frame;

    u->movement = calloc(1, sizeof(Movement));

    movement_init(u->movement, x, y, NULL, NULL);
    u->movement->owner = u;
    u->movement->mode = k->movementMode;
    apply_default_defense(k);

    u->isOversized = false;
    u->movement->queued_dash = false;

    u->movement->render_x = u->movement->target_x = x * TILE_SIZE;
    u->movement->render_y = u->movement->target_y = y * TILE_SIZE;

    u->owns_movement = true;
    u->owns_kaempfer = true;

    printf("🛍️ Vendor '%s' initialized with weapon '%s' (diceType=%d)\n", name, k->waehlteWaffe.name, k->waehlteWaffe.diceType);
}

void initialize_vendors(GameState* game, int base_x, int base_y) {
    init_vendor(game, 0, "Bourbon",   VENDOR_TYPE_WEAPON,    bourbon_sheet,   base_x - 5, base_y + 2, GENDER_MALE); // BUG memory leak?
    init_vendor(game, 1, "Franz",     VENDOR_TYPE_ARMOUR,    franz_sheet,     base_x - 1, base_y + 2, GENDER_MALE);
    init_vendor(game, 2, "Priscilla", VENDOR_TYPE_ALCHEMIST, priscilla_sheet, base_x + 3, base_y + 2, GENDER_FEMALE);
}

// used for e.g. monster_spawner.c
void initialisiereKaempfer(Kaempfer* k, const char* name, uint8_t kraft, uint8_t geschw, uint8_t wf, uint8_t konsti, Schadentyp typ) {
    if (!k) return;

    // 🎲 Seed personal RNG stream first
    uint32_t seed = worldSeed ^ (uintptr_t)k;
    rng_seed(&k->rng, seed);

    // Ensure valid bools
    memset(k->personallyHostileTo, 0, sizeof(k->personallyHostileTo));

    // 🎵 Initialize ambient timers after seeding
    k->lastAmbientSoundTime = g_frame_time.ticks;
    k->ambientCooldownMs = 5000 + rng_range(&k->rng, 5000);

    k->aiCooldown = 0;
    k->name = name;
    k->owns_name = false;

    k->Kraft = kraft;
    k->Geschwindigkeit = geschw;
    k->Waffenfertigkeit = wf;
    k->Konstitution = konsti;
    k->schadentyp = typ;

    k->ruestungAnzahl = 0;

    memset(k->ruestung, 0, sizeof(k->ruestung));

    for (int i = 0; i < MAX_RUESTUNGEN; i++) {
        k->ruestung_ptr[i] = NULL;
        k->owns_ruestung[i] = false;
    }

    k->istBewusstlos = false;
    k->istTot = false;
    k->attackCooldown = 0;
    k->movementMode = MOVE_MODE_DEFAULT;
    k->active = true;
    k->xp = 0;
    k->level = 1;
    k->gold = 0;
    k->plasmaResistance = 0;

    k->currentWeaponPtr = NULL;
    k->owns_weapon = false;
    memset(&k->waehlteWaffe, 0, sizeof(Waffe));

    k->equippedAccessory = NULL;

    for (int i = 0; i < MAX_EFFECTS_PER_TYPE; i++) {
        k->sharedSpellCooldowns[i] = 0;
    }

    k->isDashing = false;
    k->dash_on_cooldown = false;
    k->dash_active_until = 0;
    k->dash_cooldown_until = 0;
    k->canCrawlOnLand = false;

    k->isCaster = false;
    k->maxSpellLevel = 0;
    for (int i = 0; i < 3; i++) {
        memset(&k->spells[i], 0, sizeof(Spell));
        k->spellCooldowns[i] = 0;
    }

    init_zonen(k);
}


//  sprite_renderer.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "game_state.h"  // for VendorNPC definition
#include "OpenGL_sprite_batch.h"
#include "OpenGL_texture.h"

enum {  SPRITE_ELEVATION_Y = 8  };    // 🧩 Elevate sprite for fake 3D effect

typedef struct {
    // Terrain
    SpriteBatchGL terrain;
    SpriteBatchGL water;
    int terrain_width;
    int terrain_height;

    // Units
    SpriteBatchGL units;
    int units_width;
    int units_height;

    // UI
    SpriteBatchGL ui;
    SpriteBatchGL ui_commands;
    SpriteBatchGL ui_commands2;
    int ui_width;
    int ui_height;

    // Bosses
    SpriteBatchGL boss_succubus;
    SpriteBatchGL boss_kraken;
    SpriteBatchGL boss_tentacle1;
    SpriteBatchGL boss_tentacle2;

    // Effects
    SpriteBatchGL effects;
    SpriteBatchGL projectiles;

    // Misc
    SpriteBatchGL overlay;

    // Atlas textures
    GLTexture atlas_units;
    GLTexture atlas_terrain;

    //Portraits
    SpriteBatchGL portraits;

} RendererBatches;

extern RendererBatches g_batches;

// 🔮 macro magic
#define terrain_batch_gl      (g_batches.terrain)
#define water_batch_gl        (g_batches.water)
#define units_batch_gl        (g_batches.units)
#define ui_batch_gl           (g_batches.ui)
#define ui_batch_commands     (g_batches.ui_commands)
#define ui_batch_commands2    (g_batches.ui_commands2)
#define overlay_batch_gl      (g_batches.overlay)
#define boss_batch_succubus   (g_batches.boss_succubus)
#define boss_batch_kraken     (g_batches.boss_kraken)
#define boss_batch_tentacle1  (g_batches.boss_tentacle1)
#define boss_batch_tentacle2  (g_batches.boss_tentacle2)
#define effects_batch_gl      (g_batches.effects)
#define projectiles_batch_gl  (g_batches.projectiles)

#define atlas_terrain_width   (g_batches.terrain_width)
#define atlas_terrain_height  (g_batches.terrain_height)
#define atlas_units_width     (g_batches.units_width)
#define atlas_units_height    (g_batches.units_height)
#define atlas_ui_width        (g_batches.ui_width)
#define atlas_ui_height       (g_batches.ui_height)

#define atlas_units_texture   (g_batches.atlas_units)
#define atlas_terrain_texture (g_batches.atlas_terrain)

#define portraits_batch_gl    (g_batches.portraits)

typedef struct SpriteSheet {
    GLTexture gltex;  // replaces SDL_Texture*
    // atlas bookkeeping
    int frame_width, frame_height, frame_count, rows, spritesPerRow;
    int atlas_index, atlas_row, atlas_col;
    bool is_from_atlas;
} SpriteSheet;

// Sprite sheet lifecycle
SpriteSheet* load_sprite_sheet_gl(const char* path, int frame_width, int frame_height);
void free_sprite_sheet_gl(SpriteSheet** psheet);

void draw_dialog_frame(int x, int y, int w, int h);

// Unit rendering
void render_unit_gl(Unit* unit);

void render_ground_tile_gl(int terrain_type,
                           int screen_x,
                           int screen_y,
                           int tile_x,
                           int tile_y);


// Animation updates
void update_unit_animation(Unit* unit, uint32_t current_time);

void update_all_unit_animations(Unit* player,
                                Unit* enemies,
                                int enemy_count,
                                InteractableNPC* interactables,
                                int interactable_count,
                                Boulder* boulders,
                                int boulder_count,
                                BossUnit* bosses,
                                int boss_count);

// Sprite Atlas
void set_atlas_sprite_info(SpriteSheet* sheet, int atlas_index);

SpriteSheet* create_atlas_sprite_gl(int atlas_index);

GLTexture load_terrain_atlas_gl(void);

void render_composed_tile_gl(SpriteSheet* sheet,
                             int frame_index,
                             int x, int y,
                             bool flip_horizontal);

void set_main_cursor_sprite(SpriteSheet* sheet);

bool get_main_cursor_uv(GLTexture* out_tex,
                        float* u0, float* v0,
                        float* u1, float* v1,
                        float* out_size);


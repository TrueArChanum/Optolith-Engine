
//  sprite_renderer.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "sprite_renderer.h"
#include "SDL_colors.h"
#include "asset_manager.h"
#include "camera.h"
#include "frame_time.h"
#include "game_init.h"
#include "movement.h"
#include "terrain_render.h"
#include "boulder.h"
#include "memguard.h"
#include "OpenGL_texture.h"
#include "OpenGL_sprite_batch.h"

// Clearing the struct to zero
RendererBatches g_batches = {0};

static SpriteSheet* g_main_cursor_sprite = NULL;

SpriteSheet* load_sprite_sheet_gl(const char* path, int frame_width, int frame_height) {
    SpriteSheet* sheet = malloc(sizeof(SpriteSheet));
    if (!sheet) return NULL;
    memset(sheet, 0, sizeof(SpriteSheet));

    // Strip "Assets/" prefix if present
    if (strncmp(path, "Assets/", 7) == 0)
        path += 7;

    // Load from asset pack
    GLTexture tex = asset_load_texture(path);
    if (!tex.id) {
        SDL_Log("❌ Failed to load sprite sheet: %s", path);
        free(sheet);
        return NULL;
    }

    sheet->gltex         = tex;
    sheet->frame_width   = frame_width;
    sheet->frame_height  = frame_height;
    sheet->frame_count   = tex.width  / frame_width;
    sheet->rows          = tex.height / frame_height;
    sheet->spritesPerRow = tex.width  / SUBTILE_SIZE;

    sheet->is_from_atlas = false;
    sheet->atlas_row     = 0;
    sheet->atlas_col     = 0;

    return sheet;
}

void free_sprite_sheet_gl(SpriteSheet** psheet) {
    if (!psheet || !*psheet) return;
    SpriteSheet* sheet = *psheet;

    if (!sheet->is_from_atlas && sheet->gltex.id) {
        glDeleteTextures(1, &sheet->gltex.id);
    }

    free(sheet);
    *psheet = NULL;
}

static void draw_dialog_subtile(SpriteBatchGL* batch,
                                SpriteSheet* sheet,
                                int subtile_index,   // 0..8
                                int x, int y,
                                int w, int h,
                                SDL_Color tint) {

    if (!sheet || !sheet->is_from_atlas) return;

    int padding = 1;
    int unit_x = sheet->atlas_col * (TILE_SIZE * 6 + padding);
    int unit_y = sheet->atlas_row * (TILE_SIZE + padding);

    int row = subtile_index / 3;
    int col = subtile_index % 3;

    int src_x = unit_x + col * SUBTILE_SIZE;
    int src_y = unit_y + row * SUBTILE_SIZE;
    int src_w = SUBTILE_SIZE;
    int src_h = SUBTILE_SIZE;

    float u0 = src_x / (float)atlas_units_width;
    float v0 = src_y / (float)atlas_units_height;
    float u1 = (src_x + src_w) / (float)atlas_units_width;
    float v1 = (src_y + src_h) / (float)atlas_units_height;

    batch_add_quad_gl(batch,
                      (float)x, (float)y,
                      (float)w, (float)h,
                      u0, v0, u1, v1,
                      tint);
}

void draw_dialog_frame(int x, int y, int w, int h) {

    SDL_Color white = COLOR_WHITE;

    const int corner_w = SUBTILE_SIZE;
    const int corner_h = SUBTILE_SIZE;

    int inner_w = w - 2 * corner_w;
    int inner_h = h - 2 * corner_h;

    // Corners: 1,3,7,9 → indices 0,2,6,8
    draw_dialog_subtile(&units_batch_gl, dialog_box_frame, 0,
                        x, y,
                        corner_w, corner_h, white); // top-left

    draw_dialog_subtile(&units_batch_gl, dialog_box_frame, 2,
                        x + w - corner_w, y,
                        corner_w, corner_h, white); // top-right

    draw_dialog_subtile(&units_batch_gl, dialog_box_frame, 6,
                        x, y + h - corner_h,
                        corner_w, corner_h, white); // bottom-left

    draw_dialog_subtile(&units_batch_gl, dialog_box_frame, 8,
                        x + w - corner_w, y + h - corner_h,
                        corner_w, corner_h, white); // bottom-right

    // Top edge: 2 → index 1, stretched horizontally
    draw_dialog_subtile(&units_batch_gl, dialog_box_frame, 1,
                        x + corner_w, y,
                        inner_w, corner_h, white);

    // Bottom edge: 8 → index 7
    draw_dialog_subtile(&units_batch_gl, dialog_box_frame, 7,
                        x + corner_w, y + h - corner_h,
                        inner_w, corner_h, white);

    // Left edge: 4 → index 3, stretched vertically
    draw_dialog_subtile(&units_batch_gl, dialog_box_frame, 3,
                        x, y + corner_h,
                        corner_w, inner_h, white);

    // Right edge: 6 → index 5
    draw_dialog_subtile(&units_batch_gl, dialog_box_frame, 5,
                        x + w - corner_w, y + corner_h,
                        corner_w, inner_h, white);

    // Optional center fill: 5 → index 4
    // draw_dialog_subtile(&units_batch_gl, dialog_box_frame, 4,
    //                     x + corner_w, y + corner_h,
    //                     inner_w, inner_h, white);
}

static void render_sprite_frame_gl(SpriteBatchGL* batch,
                                   SpriteSheet* sheet,
                                   int frame_index, int row,
                                   int x, int y,
                                   float scale,
                                   bool flip_h,
                                   SDL_Color tint) {

    if (!sheet || sheet->gltex.id == 0) return;

    int src_x = frame_index * sheet->frame_width;
    int src_y = row * sheet->frame_height;
    int src_w = sheet->frame_width;
    int src_h = sheet->frame_height;

    int scaled_w = (int)(src_w * scale);
    int scaled_h = (int)(src_h * scale);

    float u0 = src_x / (float)sheet->gltex.width;
    float v0 = src_y / (float)sheet->gltex.height;
    float u1 = (src_x + src_w) / (float)sheet->gltex.width;
    float v1 = (src_y + src_h) / (float)sheet->gltex.height;
    if (flip_h) { float tmp = u0; u0 = u1; u1 = tmp; }

    batch_add_quad_gl(batch,
                      (float)x, (float)y,
                      (float)scaled_w, (float)scaled_h,
                      u0, v0, u1, v1,
                      tint);
}

static const int subtile_offsets[9][2] = {
    {0, 0}, {8, 0}, {16, 0},
    {0, 8}, {8, 8}, {16, 8},
    {0,16}, {8,16}, {16,16}
};
// used for effects now, e.g. Blaze Spell
void render_composed_tile_gl(SpriteSheet* sheet,
                             int frame_index,
                             int x, int y,
                             bool flip_horizontal) {

    if (!sheet || sheet->gltex.id == 0) return;

    static const int flip_index_map[9] = { 2,1,0, 5,4,3, 8,7,6 };

    for (int i = 0; i < 9; i++) {
        int tile_i = flip_horizontal ? flip_index_map[i] : i;

        int row = tile_i / 3;
        int col = frame_index * 3 + (tile_i % 3);

        int src_x, src_y;
        if (sheet->is_from_atlas) {
            int padding = 1;
            int unit_x = sheet->atlas_col * (TILE_SIZE * 6 + padding);
            int unit_y = sheet->atlas_row * (TILE_SIZE + padding);
            src_x = unit_x + col * SUBTILE_SIZE;
            src_y = unit_y + row * SUBTILE_SIZE;
        } else {
            src_x = (col % sheet->spritesPerRow) * SUBTILE_SIZE;
            src_y = (row % sheet->rows) * SUBTILE_SIZE;
        }

        int offset_x = subtile_offsets[tile_i][0];
        int offset_y = subtile_offsets[tile_i][1];
        if (flip_horizontal) {
            offset_x = TILE_SIZE - offset_x - SUBTILE_SIZE;
        }

        // Normalized UVs
        float u0 = (float)src_x / sheet->gltex.width;
        float v0 = (float)src_y / sheet->gltex.height;
        float u1 = (float)(src_x + SUBTILE_SIZE) / sheet->gltex.width;
        float v1 = (float)(src_y + SUBTILE_SIZE) / sheet->gltex.height;

        SDL_Color white = COLOR_WHITE;
        batch_add_quad_gl(&effects_batch_gl,
                          (float)(x + offset_x),
                          (float)(y + offset_y),
                          (float)SUBTILE_SIZE,
                          (float)SUBTILE_SIZE,
                          u0, v0, u1, v1,
                          white);
    }
}

void render_ground_tile_gl(int terrain_type,
                           int screen_x,
                           int screen_y,
                           int tile_x,
                           int tile_y) {
    render_tile_gl(terrain_type, screen_x, screen_y, tile_x, tile_y);
}

//  OpenGL_sprite.c  (GPU-camera version)
void render_unit_gl(Unit* unit) {

    if (!unit || !unit->sprite_sheet || !unit->movement || is_poisoned_ptr(unit->movement)) {
        return;
    }

    // WORLD-SPACE position (no camera offset)
    int world_x = unit->movement->render_x;
    int world_y = unit->movement->render_y - SPRITE_ELEVATION_Y;

    // WORLD-SPACE CULLING using camera
    float cam_x = camera_get_x();
    float cam_y = camera_get_y();

    int cam_left   = (int)(-cam_x);
    int cam_top    = (int)(-cam_y);
    int cam_right  = cam_left + WINDOW_WIDTH;
    int cam_bottom = cam_top  + WINDOW_HEIGHT;

    if (world_x + TILE_SIZE < cam_left  ||
        world_x > cam_right             ||
        world_y + TILE_SIZE < cam_top   ||
        world_y > cam_bottom)
    {
        return;
    }

    SDL_Color tint = COLOR_WHITE;
    if (unit->flash_timer > 0) {
        bool pulse = (unit->flash_timer % 8) < 4;
        tint.r = pulse ? 255 : 180;
        tint.g = 64;
        tint.b = 64;
    }

    bool flip_h = (unit->direction == RIGHT);

    // BOSSES (non-atlas sprites)
    if (!unit->sprite_sheet->is_from_atlas) {
        SpriteBatchGL* batch = NULL;
        if (unit->sprite_sheet == succubus_sheet)      batch = &boss_batch_succubus;
        else if (unit->sprite_sheet == boss_sheet)     batch = &boss_batch_kraken;
        else if (unit->sprite_sheet == tentacle_1_sheet) batch = &boss_batch_tentacle1;
        else if (unit->sprite_sheet == tentacle_2_sheet) batch = &boss_batch_tentacle2;

        if (batch) {
            int rx = world_x;
            int ry = world_y;
            float scale = 1.0f;

            if (unit->sprite_sheet == succubus_sheet) {
                rx -= 4;
                ry -= 8;
                scale = 0.5f;
            } else if (unit->isOversized) {
                rx -= TILE_SIZE;
                ry -= TILE_SIZE * 3;
            }

            render_sprite_frame_gl(batch, unit->sprite_sheet,
                                   unit->frameToDraw, 0,
                                   rx, ry, scale, flip_h, tint);
        }
        return;
    }

    // ATLAS SPRITES
    int padding = 1;
    int unit_x = unit->sprite_sheet->atlas_col * (TILE_SIZE * 6 + padding);
    int unit_y = unit->sprite_sheet->atlas_row * (TILE_SIZE + padding);

    SDL_Rect src;
    src.x = unit_x + unit->frameToDraw * TILE_SIZE;
    src.y = unit_y;
    src.w = TILE_SIZE;
    src.h = TILE_SIZE;

    float u0 = src.x / (float)atlas_units_width;
    float v0 = src.y / (float)atlas_units_height;
    float u1 = (src.x + src.w) / (float)atlas_units_width;
    float v1 = (src.y + src.h) / (float)atlas_units_height;

    if (flip_h) { float tmp = u0; u0 = u1; u1 = tmp; }

    // WORLD-SPACE quad
    batch_add_quad_gl(&units_batch_gl,
                      (float)world_x, (float)world_y,
                      (float)src.w, (float)src.h,
                      u0, v0, u1, v1, tint);
}

void update_unit_animation(Unit* unit, uint32_t current_time) {
    static const Uint32 durations[] = {
        [STATE_IDLE]   = 500,
        [STATE_MOVING] = 250,
        [STATE_SLOWED] = 1000,
        [STATE_FROZEN] = UINT32_MAX
    };

    if (!unit || !unit->movement || is_poisoned_ptr(unit->movement)) return;

    bool is_moving = (unit->movement->render_x != unit->movement->target_x ||
    unit->movement->render_y != unit->movement->target_y);

    if (unit->anim_state != STATE_FROZEN) {
        unit->anim_state = is_moving ? STATE_MOVING : STATE_IDLE;
    }

    if (unit->anim_state < 0 || unit->anim_state >= sizeof(durations) / sizeof(durations[0])) {
        unit->anim_state = STATE_IDLE;
    }

    if (unit->type != UNIT_TYPE_BOSS || unit->sprite_sheet == succubus_sheet) {
        unit->frameDuration = durations[unit->anim_state];
    }

    if (unit->flash_timer > 0) {
        unit->flash_timer--;
    }

    if (unit->anim_state == STATE_FROZEN) return;

    uint32_t effective_time = current_time + unit->anim_offset;

    // 🧙‍♀️ Succubus uses directional 2-frame animation
    if (unit->sprite_sheet == succubus_sheet) {
        if (effective_time - unit->last_frame_time >= unit->frameDuration) {
            unit->current_frame = (unit->current_frame + 1) % 2;
            unit->last_frame_time = effective_time;
            unit->frameToDraw = unit->baseSpriteIndices[unit->direction] + unit->current_frame;
        }
        return;
    }

    // 🐙 Boss units: 6-frame loop
    if (unit->type == UNIT_TYPE_BOSS) {
        uint32_t adjusted_duration = unit->frameDuration;
        if (is_moving) adjusted_duration /= 2;
        unit->frameToDraw = (effective_time / adjusted_duration) % 6;
        return;
    }

    // ✅ Normal units: 2-frame loop
    if (effective_time - unit->last_frame_time >= unit->frameDuration) {
        unit->current_frame = (unit->current_frame + 1) % 2;
        unit->last_frame_time = effective_time;
        unit->frameToDraw = unit->baseSpriteIndices[unit->direction] + unit->current_frame;
    }
}

void update_all_unit_animations(Unit* player,
                                Unit* enemies,
                                int enemy_count,
                                InteractableNPC* interactables,
                                int interactable_count,
                                Boulder* boulders,
                                int boulder_count,
                                BossUnit* bosses,
                                int boss_count) {

    Uint32 now = g_frame_time.ticks;

    if (player && player->movement) {
        movement_update(player->movement);
        update_unit_animation(player, now);
    }

    for (int i = 0; i < enemy_count; i++) {
        if (enemies[i].movement) {
            movement_update(enemies[i].movement);
            update_unit_animation(&enemies[i], now);
        }
    }

    for (int i = 0; i < interactable_count; i++) {
        InteractableNPC* npc = &interactables[i];
        if (!npc->active || !npc->unit.movement) continue;

        movement_update(npc->unit.movement);
        update_unit_animation(&npc->unit, now);
    }

    for (int i = 0; i < boulder_count; i++) {
        if (boulders[i].active && boulders[i].render_unit.movement) {
            movement_update(boulders[i].render_unit.movement);
            update_unit_animation(&boulders[i].render_unit, now);
        }
    }

    for (int i = 0; i < boss_count; i++) {
        if (bosses[i].active && bosses[i].unit.movement) {
            movement_update(bosses[i].unit.movement);
            update_unit_animation(&bosses[i].unit, now);
        }
    }
}

void set_atlas_sprite_info(SpriteSheet* sheet, int atlas_index) {
    int units_per_column = 30; // 30 rows
    int frames_per_unit = 6;

    int col = atlas_index / units_per_column;
    int row = atlas_index % units_per_column;

    sheet->atlas_index = atlas_index;
    sheet->atlas_row = row;
    sheet->atlas_col = col;
    sheet->is_from_atlas = true;

    sheet->frame_width = TILE_SIZE;
    sheet->frame_height = TILE_SIZE;
    sheet->frame_count = frames_per_unit;
    sheet->rows = 1;
    sheet->spritesPerRow = frames_per_unit;
}

SpriteSheet* create_atlas_sprite_gl(int atlas_index) {
    static bool atlas_loaded = false;

    if (!atlas_loaded) {

        atlas_units_texture = asset_load_texture("Assets/atlas_units.png");

        atlas_units_width  = atlas_units_texture.width;
        atlas_units_height = atlas_units_texture.height;

        printf("🍸 atlas_units id=%u size=%dx%d\n",
               atlas_units_texture.id,
               atlas_units_texture.width,
               atlas_units_texture.height);

        atlas_loaded = true;
        printf("🍸 Units atlas loaded (%dx%d)\n", atlas_units_width, atlas_units_height);
    }

    SpriteSheet* sheet = malloc(sizeof(SpriteSheet));
    memset(sheet, 0, sizeof(SpriteSheet));
    sheet->gltex = atlas_units_texture;
    sheet->is_from_atlas = true;
    set_atlas_sprite_info(sheet, atlas_index);

    return sheet;
}

GLTexture load_terrain_atlas_gl(void) {
    static bool terrain_loaded = false;
    if (terrain_loaded) return atlas_terrain_texture;

    atlas_terrain_texture = asset_load_texture("Assets/atlas_terrain.png");

    if (!atlas_terrain_texture.id) {
        printf("❌ Failed to load terrain atlas\n");
        return atlas_terrain_texture;
    }

    atlas_terrain_width  = atlas_terrain_texture.width;
    atlas_terrain_height = atlas_terrain_texture.height;

    printf("✅ Terrain atlas loaded successfully (%dx%d).\n",
           atlas_terrain_width, atlas_terrain_height);

    terrain_loaded = true;
    return atlas_terrain_texture;
}

void set_main_cursor_sprite(SpriteSheet* sheet) {
    g_main_cursor_sprite = sheet;
}

bool get_main_cursor_uv(GLTexture* out_tex,
                        float* u0, float* v0,
                        float* u1, float* v1,
                        float* out_size) {

    if (!g_main_cursor_sprite || g_main_cursor_sprite->gltex.id == 0)
        return false;

    SpriteSheet* s = g_main_cursor_sprite;

    int src_x = s->atlas_col * (TILE_SIZE * 6 + 1);
    int src_y = s->atlas_row * (TILE_SIZE + 1);
    int src_w = TILE_SIZE;
    int src_h = TILE_SIZE;

    float texW = (float)s->gltex.width;
    float texH = (float)s->gltex.height;

    *u0 = src_x / texW;
    *v0 = src_y / texH;
    *u1 = (src_x + src_w) / texW;
    *v1 = (src_y + src_h) / texH;

    *out_tex  = s->gltex;
    *out_size = TILE_SIZE;

    return true;
}


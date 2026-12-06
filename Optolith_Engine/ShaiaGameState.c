
//  ShaiaGameState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "ShaiaGameState.h"
#include "LightingSystem.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "SDL.h"
#include "ShadowSystem.h"
#include "asset_manager.h"
#include "frame_time.h"
#include "shaia_HUD.h"
#include "shaia_game.h"
#include "shaia_gameover_state.h"
#include "GameStateManager.h"
#include "shaia_map.h"
#include "shaia_tile_renderer.h"
#include <stdlib.h>

// 🕯️ Dungeon Lights
typedef struct {
    float x;
    float y;
} CandlePos;

CandlePos candleBase[3] = {
    {  80.0f, 240.0f },
    { 280.0f, 170.0f },
    { 510.0f, 175.0f }
};

// Forward declaration
static void shaia_render_gl(ShaiaGameWrapper* w);

// STATE FINISHED CHECK
static bool shaia_is_finished(GameStateInterface* self) {
    return self->finished && !self->has_been_popped;
}

// EVENT HANDLING (NO SDL_PollEvent HERE — MANAGER DOES THAT)
static void handle_event(GameStateInterface* self, SDL_Event* e) {
    ShaiaGameWrapper* w = (ShaiaGameWrapper*)self;
    if (!w) return;

    if (e->type == SDL_QUIT) {
        w->game.running = false;
        self->finished = true;
    }

    if (e->type == SDL_KEYDOWN) {

        if (e->key.keysym.sym == SDLK_ESCAPE) {
            // Mark the main game as finished
            self->finished = true;

            // Push Game Over
            push_state(w->manager, create_shaia_gameover_state());
            return;
        }
    }

    // Optional: discrete key events here
}

static bool shaia_handle_player_death(GameStateInterface* self,
                                      ShaiaGameWrapper* w,
                                      Entity* p,
                                      float dt)
{
    if (p->state != STATE_DEATH)
        return false;

    // Accumulate death time
    p->death_timer += dt;

    // After 4 seconds → transition
    if (p->death_timer >= 4.0f) {
        printf("➡️  Shaia has fallen. Transitioning to Game Over...\n");
        self->finished = true;
        push_state(w->manager, create_shaia_gameover_state());
    }

    // IMPORTANT: do NOT return true here
    // We want the game to continue updating normally
    return false;
}

// UPDATE (USE ENGINE TIMING)
static void update(GameStateInterface* self, Uint32 delta_ms) {
    (void)delta_ms;

    ShaiaGameWrapper* w = (ShaiaGameWrapper*)self;
    ShaiaGame* game = &w->game;

    if (!game->running) {
        self->finished = true;
        return;
    }

    float dt = g_frame_time.delta_s;

    // Get player
    Entity* p = game->players[0];

    // Handle player death  → GameOver
    shaia_handle_player_death(self, w, p, dt);

    // ENEMY HUD
    for (int i = 0; i < game->entity_count; i++) {
        Entity* e = &game->entities[i];

        if (!e->is_player && e->show_enemy_hud) {
            e->enemy_hud_timer -= dt;
            if (e->enemy_hud_timer <= 0.0f) {
                e->show_enemy_hud = false;
            }
        }
    }



    // Door cooldown
    if (game->door_cooldown > 0.0f)
        game->door_cooldown -= dt;

    // Input
    game->keyboard_state = SDL_GetKeyboardState(NULL);

    shaia_tiles_update(dt); // update tile logic (crumble/respawn)
    update_input(game, dt);
    update_states(game, dt);

    shaia_update_portrait(p, dt);   // player

    for (int i = 0; i < game->entity_count; i++) {
        Entity* e = &game->entities[i];
        if (!e->is_player) {
            shaia_update_portrait(e, dt);   // enemies
        }
    }

    update_physics(game, dt);
    ensure_not_inside_entities(game, p);
    handle_entity_physical_collisions(game);
    shaia_update_hurtboxes_for_state_all_entities(game);
    handle_collisions(game);
    update_doors(game);
    update_camera(game, dt);

    // SPEED BOOSTER LOOP
    if (p->speed_booster_active) {
        p->speedbooster_sound_timer -= dt;
        if (p->speedbooster_sound_timer <= 0.0f) {
            play_sound("speed_booster_start");  //placeholder
            //play_sound("speed_booster_loop"); //TODO
            p->speedbooster_sound_timer = 1.2f; // repeat interval
        }
    } else {
        p->speedbooster_sound_timer = 0.0f;
    }

    // SHINESPARK LOOP
    if (p->shine_active) {
        p->shinespark_sound_timer -= dt;
        if (p->shinespark_sound_timer <= 0.0f) {
            play_sound("shine_launch"); //placeholder
            //play_sound("shine_loop"); //TODO
            p->shinespark_sound_timer = 1.0f;
        }
    } else {
        p->shinespark_sound_timer = 0.0f;
    }
}

// RENDER
static void render(GameStateInterface* self) {
    ShaiaGameWrapper* w = (ShaiaGameWrapper*)self;
    shaia_render_gl(w);
}

// ON ENTER
static GLuint g_shaia_tileset_tex = 0;

static void shaia_on_enter(GameStateInterface* self) {
    ShaiaGameWrapper* w = (ShaiaGameWrapper*)self;

    preload_all_sounds();
    preload_all_music();

    init_game(&w->game);

    // 🔹 Init tile renderer (once per state enter)
    if (g_shaia_tileset_tex == 0) {
        g_shaia_tileset_tex =
        asset_load_texture("Assets/background/sprites_dungeon/shaia_atlas_tile.png").id;

        // OLD: 16x16 grid for 32×32 tiles
        // NEW: cols/rows no longer matter, but keep API stable
        shaia_tiles_init(g_shaia_tileset_tex, 16, 16);

        // ⭐ NEW: initialize fake‑3D face UVs
        shaia_tiles_init_faces();
    }

    // Set map AFTER faces are initialized
    shaia_tiles_set_map(&w->game.tilemap);

    play_music_endless("night_of_the_streets");
}

// ON EXIT
static void shaia_on_exit(GameStateInterface* self) {
    ShaiaGameWrapper* w = (ShaiaGameWrapper*)self;
    ShaiaGame* game = &w->game;

    shaia_free_animations();
    shaia_free_portraits();

    SDL_PauseAudio(1);
    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    clear_text_cache();
    clear_text_batches();

    // free background textures
    glDeleteTextures(1, &game->bg_left.id);
    glDeleteTextures(1, &game->bg_center.id);
    glDeleteTextures(1, &game->bg_right.id);

    // ⭐ FREE TILEMAP (fixes LeakSanitizer)
    if (game->tilemap.tiles) {
        free(game->tilemap.tiles);
        game->tilemap.tiles = NULL;
    }

    free(w);
}

// FACTORY
GameStateInterface* create_shaia_game_state(void) {
    ShaiaGameWrapper* w = calloc(1, sizeof(ShaiaGameWrapper));
    if (!w) return NULL;

    w->base.type         = STATE_MAIN_GAME;
    w->base.handle_event = handle_event;
    w->base.update       = update;
    w->base.render       = render;
    w->base.on_enter     = shaia_on_enter;
    w->base.on_exit      = shaia_on_exit;
    w->base.is_finished  = shaia_is_finished;

    return (GameStateInterface*)w;
}

void shaia_game_set_manager(GameStateInterface* state, GameStateManager* mgr) {
    ShaiaGameWrapper* w = (ShaiaGameWrapper*)state;
    w->manager = mgr;
}

static void Shaia_RenderBackground(ShaiaGame* game, float time_s, float resx, float resy) {

    // Safety: ensure no zero-sized textures ever cause infinite loops
    int left_w   = (game->bg_left.width   > 0) ? game->bg_left.width   : 1;
    int left_h   = (game->bg_left.height  > 0) ? game->bg_left.height  : 1;
    int center_w = (game->bg_center.width > 0) ? game->bg_center.width : 1;
    int center_h = (game->bg_center.height> 0) ? game->bg_center.height: 1;
    int right_w  = (game->bg_right.width  > 0) ? game->bg_right.width  : 1;
    int right_h  = (game->bg_right.height > 0) ? game->bg_right.height : 1;

    batch_clear_gl(&shaia_bg_left_batch_gl);
    batch_clear_gl(&shaia_bg_center_batch_gl);
    batch_clear_gl(&shaia_bg_right_batch_gl);

    float bg_parallax_y = -game->camera.y * 0.20f;
    float bg_offset_y = (game->tilemap.height > 12) ? 64.0f : 0.0f;
    float bg_y = bg_parallax_y + bg_offset_y;

    float map_width_px = game->tilemap.width * TILE_SIZE;

    // LEFT BG
    batch_set_texture_gl(&shaia_bg_left_batch_gl, game->bg_left.id);
    batch_add_quad_gl(&shaia_bg_left_batch_gl,
                      -game->camera.x,
                      bg_y,
                      left_w,
                      left_h,
                      0,0,1,1,
                      (SDL_Color){255,255,255,255});

    float x = left_w;

    // CENTER BG — repeat until we reach map width
    batch_set_texture_gl(&shaia_bg_center_batch_gl, game->bg_center.id);

    // Safety: prevent infinite loop if center_w == 0 (should never happen now)
    if (center_w < 1) center_w = 1;

    while (x < map_width_px - right_w) {
        batch_add_quad_gl(&shaia_bg_center_batch_gl,
                          x - game->camera.x,
                          bg_y,
                          center_w,
                          center_h,
                          0,0,1,1,
                          (SDL_Color){255,255,255,255});
        x += center_w;
    }

    // RIGHT BG — placed at the end
    batch_set_texture_gl(&shaia_bg_right_batch_gl, game->bg_right.id);

    float right_x = map_width_px - right_w;

    batch_add_quad_gl(&shaia_bg_right_batch_gl,
                      right_x - game->camera.x,
                      bg_y,
                      right_w,
                      right_h,
                      0,0,1,1,
                      (SDL_Color){255,255,255,255});

    // FLUSH
    batch_flush_gl(&shaia_bg_left_batch_gl,   g_programs[SHADER_BASIC], 0,0,time_s,resx,resy);
    batch_flush_gl(&shaia_bg_center_batch_gl, g_programs[SHADER_BASIC], 0,0,time_s,resx,resy);
    batch_flush_gl(&shaia_bg_right_batch_gl,  g_programs[SHADER_BASIC], 0,0,time_s,resx,resy);

    // PORTCULLIS
    if ((game->current_stage == DUNGEON_STAGE_001 ||
        game->current_stage == FOREST_STAGE_000) &&
        game->portcullis_frames[0].id)
    {
        float t = game->portcullis_progress;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;

        int frame_index = (int)(t * (PORTCULLIS_FRAME_COUNT - 1));
        GLTexture tex = game->portcullis_frames[frame_index];

        int pw = (tex.width  > 0) ? tex.width  : 1;
        int ph = (tex.height > 0) ? tex.height : 1;

        batch_clear_gl(&shaia_bg_portcullis_batch_gl);
        batch_set_texture_gl(&shaia_bg_portcullis_batch_gl, tex.id);

        const ShaiaMapData* map = shaia_load_stage(game->current_stage);
        float center_px = map->spawn_center_tx * TILE_SIZE;
        float center_x = center_px - game->camera.x;

        float px = center_x + PORTCULLIS_X;
        float py = PORTCULLIS_Y + bg_y;

        batch_add_quad_gl(&shaia_bg_portcullis_batch_gl,
                          px,
                          py,
                          pw,
                          ph,
                          0.0f, 0.0f, 1.0f, 1.0f,
                          (SDL_Color){255,255,255,255});

        batch_flush_gl(&shaia_bg_portcullis_batch_gl,
                       g_programs[SHADER_BASIC],
                       0, 0,
                       time_s, resx, resy);
    }
}

// TODO BUG (Shadow + Slopes):
// The current shadow logic scans downward using tile indices derived from feet_y.
// This works for flat tiles but breaks on slopes because feet_y often lies in the
// upper half of a slope tile, causing (int)(feet_y / TILE_SIZE) to reference the
// flat tile ABOVE the slope instead of the slope tile itself.
//
// Result:
// - When entering a slope from above, the shadow "drops" to the flat tile below.
// - When walking up/down multi-part slopes, the shadow snaps at tile boundaries.
// - Shadow does not follow the continuous slope surface like the physics does.
//
// Fix (future):
// - Shadow system must use the same slope-surface sampling as resolve_floor().
// - Instead of scanning by tile rows, compute the exact slope surface Y at feet_x.
// - If the tile below is a slope, use slope_height() immediately (no downward scan).
// - Only fall back to downward scanning when both current and below tiles are empty.
//
// This requires refactoring the shadow code to be slope-aware in the same way
// the physics grounding system is, using continuous height instead of tile rows.
static void Shaia_RenderShadows(ShaiaGame* game) {

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    ShaiaTileMap* map = &game->tilemap;

    for (int i = 0; i < game->entity_count; ++i) {

        const Entity* e = &game->entities[i];
        if (!e->current_anim) continue;

        float feet_x = e->position.x + e->position.width * 0.5f;
        float feet_y = e->position.y + e->position.height;

        int tx = (int)(feet_x / TILE_SIZE);
        int ty = (int)(feet_y / TILE_SIZE);

        bool found_ground = false;
        float shadow_world_y = 0.0f;

        //
        // Scan downward for first solid-ish tile
        //
        for (; ty < map->height; ++ty) {

            ShaiaTile* tile = get_tile_shaia(map, tx, ty);
            if (!tile) continue;

            // Tiles that count as ground for shadows
            if (tile->type == TILE_SOLID ||
                tile->type == TILE_CRUMBLE ||
                tile->type == TILE_SLASHABLE ||
                tile->type == TILE_BASHABLE ||
                tile->type == TILE_RESPAWN ||
                tile->type == TILE_SLOPE_L1 ||
                tile->type == TILE_SLOPE_L2 ||
                tile->type == TILE_SLOPE_R1 ||
                tile->type == TILE_SLOPE_R2)
            {
                shadow_world_y = ty * TILE_SIZE;
                found_ground = true;
                break;
            }

        }

        if (!found_ground) {
            // ⭐ No ground below → drop shadow into the void
            shadow_world_y = feet_y + 2000.0f;
        }

        float height = shadow_world_y - feet_y;
        if (height < 0.0f) height = 0.0f;

        float shadow_x = feet_x - game->camera.x;
        float shadow_y = shadow_world_y - game->camera.y;

        ShadowSystem_DrawShadow(shadow_x, shadow_y, height);
    }
}

static void Shaia_RenderLights(
    ShaiaGame* game,
    float* out_shaia_x,
    float* out_shaia_y,
    float candle_x[6],
    float candle_y[6],
    int* out_candle_count)
{
    LightingSystem_Begin();

    float shaia_x = 0.0f;
    float shaia_y = 0.0f;

    // PLAYER LIGHT
    for (int i = 0; i < game->entity_count; ++i) {

        const Entity* e = &game->entities[i];
        if (!e->current_anim) continue;

        float feet_world_x = e->position.x + e->position.width * 0.5f;
        float body_world_y = e->position.y + e->position.height * 0.6f;

        // screen-space (top-left)
        float sx = feet_world_x - game->camera.x;
        float sy = body_world_y - game->camera.y;

        // bottom-left for shader
        float sy_gl = (float)g_off.height - sy;

        if (e->is_player) {
            float bubble_x = sx;
            float bubble_y = sy + 40.0f;

            float bubble_y_gl = (float)g_off.height - bubble_y;

            shaia_x = bubble_x;
            shaia_y = bubble_y_gl;

            LightSource torch = LightSource_Make(
                sx, sy_gl,
                300.0f,
                1.0f, 0.85f, 0.7f,
                0.12f
            );
            LightingSystem_AddLight(&torch);
        }
    }

    // STATIC CANDLES
    int candle_count = 0;

    for (int i = 0; i < 3; i++) {
        float wxL = candleBase[i].x;
        float wyL = candleBase[i].y;

        float wxR = 1024.0f + (512.0f - candleBase[i].x);
        float wyR = candleBase[i].y;

        float wx[2] = { wxL, wxR };
        float wy[2] = { wyL, wyR };

        for (int side = 0; side < 2; side++) {

            float sx = wx[side] - game->camera.x;
            float sy = wy[side] - game->camera.y;

            float sy_gl = (float)g_off.height - sy;

            if (candle_count < 6) {
                candle_x[candle_count] = sx;
                candle_y[candle_count] = sy_gl;   // HACK FIX
                candle_count++;
            }

            // HACK to fix the visual glitch BUG: The shader uses bottom‑left pixel coordinates
            // but game logic originally used top‑left pixel coordinates

            float flicker   = (rand() % 100) / 2000.0f;
            float intensity = 0.03f + flicker * 0.5f;

            LightSource candle = LightSource_Make(
                sx, sy_gl,
                180.0f,
                1.0f, 0.78f, 0.55f,
                intensity
            );

            LightingSystem_AddLight(&candle);
        }
    }

    LightingSystem_End();

    *out_shaia_x = shaia_x;
    *out_shaia_y = shaia_y;
    *out_candle_count = candle_count;
}


/*  // visual glitch BUG?
static void Shaia_RenderLights(
    ShaiaGame* game,
    float* out_shaia_x,
    float* out_shaia_y,
    float candle_x[6],
    float candle_y[6],
    int* out_candle_count) {

    LightingSystem_Begin();

    float shaia_x = 0.0f;
    float shaia_y = 0.0f;

    // SHAIA HOLY AURA GLOW
    for (int i = 0; i < game->entity_count; ++i) {

        const Entity* e = &game->entities[i];
        if (!e->current_anim) continue;

        float feet_world_x = e->position.x + e->position.width * 0.5f;
        float body_world_y = e->position.y + e->position.height * 0.6f;

        float sx = feet_world_x - game->camera.x;
        float sy = body_world_y - game->camera.y;

        float bubble_x = sx;
        float bubble_y = sy + 40.0f;
        float bubble_y_gl = (float)g_off.height - bubble_y;

        float lx = sx;
        float ly = (float)g_off.height - sy;

        // ⭐ Only the real player defines the holy aura center
        if (e->is_player) {
            shaia_x = bubble_x;
            shaia_y = bubble_y_gl;

            LightSource torch = LightSource_Make(
                lx, ly,
                300.0f,
                1.0f, 0.85f, 0.7f,
                0.12f
            );
            LightingSystem_AddLight(&torch);
        } else {
            // Optional: give the clone a weaker / darker light, or none at all.
            // Uncomment if you want a faint shadow glow: needs a SHADER tweak as well?
            //LightSource clone_light = LightSource_Make(
            //    lx, ly,
            //    100.0f,
            //    0.4f, 0.2f, 0.6f,
            //    0.05f
            //);
            //LightingSystem_AddLight(&clone_light);
        }
    }

    // STATIC CANDLES
    float leftOffset  = 0.0f;
    float rightOffset = 1024.0f;
    float texWidth    = 512.0f;

    int candle_count = 0;

    for (int i = 0; i < 3; i++) {

        float lx = leftOffset + candleBase[i].x;
        float ly = candleBase[i].y;

        float rx = rightOffset + (texWidth - candleBase[i].x);
        float ry = candleBase[i].y;

        float worldX[2] = { lx, rx };
        float worldY[2] = { ly, ry };

        for (int side = 0; side < 2; side++) {

            float wx = worldX[side];
            float wy = worldY[side];

            float sx = wx - game->camera.x;
            float sy = wy - game->camera.y;

            float lx_gl = sx;
            float ly_gl = (float)g_off.height - sy;

            if (candle_count < 6) {
                candle_x[candle_count] = lx_gl;
                candle_y[candle_count] = ly_gl;
                candle_count++;
            }

            float flicker   = (rand() % 100) / 2000.0f;
            float intensity = 0.03f + flicker * 0.5f;

            LightSource candle = LightSource_Make(
                lx_gl, ly_gl,
                180.0f,
                1.0f, 0.78f, 0.55f,
                intensity
            );

            LightingSystem_AddLight(&candle);
        }
    }

    LightingSystem_End();

    *out_shaia_x = shaia_x;
    *out_shaia_y = shaia_y;
    *out_candle_count = candle_count;
}
*/

static void Shaia_RenderDarkness(
    float shaia_x, float shaia_y,
    float candle_x[6], float candle_y[6],
    int candle_count) {

    LightingSystem_DrawDarknessShaia(
        0.9f,
        shaia_x, shaia_y,
        candle_x, candle_y,
        candle_count
    );
}

static void Shaia_RenderShinesparkEffect(
    const Entity* e,
    float draw_x,
    float draw_y,
    const ShaiaFrame* f,
    float u0, float v0, float u1, float v1) {

    // Show afterimages during:
    // 1) Speed Booster active
    // 2) Shinespark active
    // 3) Shinespark READY (buff)
    if (!e->speed_booster_active &&
        e->state != STATE_SHINESPARK &&
        !e->shine_ready)
    {
        return;
    }

    // Aura when Shinespark is READY (buff)
    if (e->shine_ready && !e->shine_active)
    {
        SDL_Color aura = {255, 240, 120, 140};
        batch_add_quad_gl(&shaia_batch_gl,
                          draw_x - 10,
                          draw_y - 10,
                          f->width + 20,
                          f->height + 20,
                          u0, v0, u1, v1,
                          aura);
    }

    // How many ghosts?
    int ghost_count = (e->state == STATE_SHINESPARK) ? 8 : 4;
    int spacing     = (e->state == STATE_SHINESPARK) ? 2 : 4;
    // NOTE: ghost_count = 8 and spacing = 2 -> 16 frames of history (8×2); history buffer is 32 frames.

    for (int g = 1; g <= ghost_count; g++) {

        int index = (e->history_index - g * spacing + AFTERIMAGE_HISTORY) % AFTERIMAGE_HISTORY;

        // world-space history position
        float hx = e->history_x[index];
        float hy = e->history_y[index];

        // convert to screen-space relative to current draw_x/draw_y
        float gx = draw_x + (hx - e->position.x);
        float gy = draw_y + (hy - e->position.y);

        // small vertical jitter
        float jitter = sinf((e->shine_anim_phase + g) * 3.0f) * 2.0f;

        // fade with distance
        float t = (float)g / (float)ghost_count;
        float fade = 1.0f - t;

        SDL_Color c = {
            (Uint8)(180 * fade),
            (Uint8)(200 * fade),
            255,
            (Uint8)(200 * fade)
        };

        batch_add_quad_gl(&shaia_batch_gl,
                          gx,
                          gy + jitter,
                          (float)f->width,
                          (float)f->height,
                          u0, v0, u1, v1,
                          c);
    }
}

/* NOTE: unused
#define SHAIA_DEBUG_HITBOXES 0
// DE-BUG; shows HIT- & HURT-BOXES
static void Shaia_DebugDrawRect(const ShaiaGame* game,
                                const Rect* r_world,
                                SDL_Color color) {

    float cam_x = game->camera.x;
    float cam_y = game->camera.y;

    int sx = (int)(r_world->x - cam_x);
    int sy = (int)(r_world->y - cam_y);
    int sw = (int)r_world->width;
    int sh = (int)r_world->height;

    draw_rect_gl(sx, sy, sw, sh, color);
}*/

static void Shaia_RenderEntities(ShaiaGame* game, float time_s, float resx, float resy) {
    batch_clear_gl(&shaia_batch_gl);

    GLuint current_tex = 0;

    for (int i = 0; i < game->entity_count; ++i) {

        const Entity* e = &game->entities[i];
        if (!e->current_anim)
            continue;

        ShaiaFrame* f = &e->current_anim->frames[e->anim_frame];
        GLuint tex_id = f->tex.id;

        // 🔹 If texture changes, flush current batch and start a new one
        if (tex_id != current_tex) {
            if (shaia_batch_gl.batch.vertex_count > 0) {
                batch_flush_gl(&shaia_batch_gl,
                               g_programs[SHADER_BASIC],
                               0, 0, time_s, resx, resy);
                batch_clear_gl(&shaia_batch_gl);
            }
            current_tex = tex_id;
            batch_set_texture_gl(&shaia_batch_gl, current_tex);
        }

        // ⭐ SPRITE ANCHORING
        // Align sprite CENTER to collision CENTER
        // Align sprite BOTTOM to collision BOTTOM
        float draw_x =
        (e->position.x - game->camera.x)
        + (e->position.width * 0.5f)
        - (f->width * 0.5f);

        float draw_y =
        (e->position.y - game->camera.y)
        + e->position.height
        - f->height
        + SHAIA_SPRITE_Y_OFFSET + 6.0f;  // <-- push sprite down to match tile visuals

        // UVs
        float u0 = f->u0;
        float v0 = f->v0;
        float u1 = f->u1;
        float v1 = f->v1;

        if (!e->facing_right)
        {
            float tmp = u0;
            u0 = u1;
            u1 = tmp;
        }

        // ⭐ AFTERIMAGES (uses aligned draw_x/draw_y)
        Shaia_RenderShinesparkEffect(
            e,
            draw_x,
            draw_y,
            f,
            u0, v0, u1, v1);

        // ⭐ MAIN SHAIA DRAW WITH TINTING
        SDL_Color tint = (SDL_Color){255,255,255,255};

        // 🐙 Enemy tint
        if (!e->is_player) {
            switch (e->type) {

                case ENTITY_CLONE:
                    // purple-ish shadow clone
                    tint.r = 80;
                    tint.g = 40;
                    tint.b = 120;
                    break;

                case ENTITY_SKELETON:
                    // darkish, desaturated skeleton
                    tint.r = 200;
                    tint.g = 200;
                    tint.b = 200;
                    break;

                default:
                    // fallback for future enemies
                    tint.r = 255;
                    tint.g = 255;
                    tint.b = 255;
                    break;
            }
        }

        // 1) SPEED BOOSTER CHARGING
        if (e->speed_booster_charging &&
            !e->speed_booster_active &&
            e->state != STATE_SHINESPARK)
        {
            float pulse = (sinf(time_s * 10.0f) * 0.5f + 0.5f);
            tint.r = 40 + pulse * 30;
            tint.g = 40 + pulse * 30;
            tint.b = 255;
        }
        // 2) SPEED BOOSTER ACTIVE
        else if (e->speed_booster_active &&
            e->state != STATE_SHINESPARK)
        {
            tint = (SDL_Color){150, 200, 255, 255};
        }
        // 3) SHINESPARK READY
        else if (e->shine_ready && !e->shine_active)
        {
            float pulse = (sinf(time_s * 12.0f) * 0.5f + 0.5f);
            tint.r = 255;
            tint.g = 255 - (pulse * 80);
            tint.b = 120 + (pulse * 80);
        }
        // 4) SHINESPARK ACTIVE
        else if (e->state == STATE_SHINESPARK)
        {
            float pulse = (sinf(time_s * 20.0f) * 0.5f + 0.5f);
            tint.r = 255;
            tint.g = 255 - (pulse * 55);
            tint.b = 200 + (pulse * 55);
        }

        batch_add_quad_gl(&shaia_batch_gl,
                          draw_x,
                          draw_y,
                          (float)f->width,
                          (float)f->height,
                          u0, v0, u1, v1,
                          tint);

        #if SHAIA_DEBUG_HITBOXES
        {
            float sprite_offset_y = SHAIA_SPRITE_Y_OFFSET;

            Rect upper = get_world_rect(e->position, e->hurtbox_upper_rel);
            Rect lower = get_world_rect(e->position, e->hurtbox_lower_rel);
            Rect hit   = get_world_rect(e->position, e->hitbox_rel);

            // physics box
            Rect push  = e->position;

            // Apply the same visual offset used for the sprite
            upper.y += sprite_offset_y;
            lower.y += sprite_offset_y;
            hit.y   += sprite_offset_y;
            push.y  += sprite_offset_y;

            SDL_Color col_upper = (SDL_Color){255, 155, 155,  96}; // light red
            SDL_Color col_lower = (SDL_Color){250,  35,  35,  96}; // dark red
            SDL_Color col_hit   = (SDL_Color){  0, 255,   0, 128}; // green
            SDL_Color col_push  = (SDL_Color){ 50, 100, 255,  32}; // blue

            Shaia_DebugDrawRect(game, &upper, col_upper);
            Shaia_DebugDrawRect(game, &lower, col_lower);
            Shaia_DebugDrawRect(game, &hit,   col_hit);
            Shaia_DebugDrawRect(game, &push,  col_push);
        }
        #endif
    }

    // Final flush
    if (shaia_batch_gl.batch.vertex_count > 0)
    {
        batch_flush_gl(&shaia_batch_gl, g_programs[SHADER_BASIC],
                       0, 0, time_s, resx, resy);
    }
}

static void shaia_render_gl(ShaiaGameWrapper* w) {

    ShaiaGame* game = &w->game;

    float time_s = g_frame_time.ticks * 0.001f;
    float resx   = (float)g_off.width;
    float resy   = (float)g_off.height;

    // 1) Background
    Shaia_RenderBackground(game, time_s, resx, resy);

    // 2) Tilemap
    shaia_tiles_render(&shaia_tile_batch,
                       game->camera.x,
                       game->camera.y,
                       resx, resy);

    // 3) Shadows
    Shaia_RenderShadows(game);

    // 4) Lights + darkness
    float shaia_x, shaia_y;
    float candle_x[6], candle_y[6];
    int candle_count = 0;

    Shaia_RenderLights(game, &shaia_x, &shaia_y, candle_x, candle_y, &candle_count);
    Shaia_RenderDarkness(shaia_x, shaia_y, candle_x, candle_y, candle_count);   // BUG ? Does this cause visual glitches?

    // 5) Entities
    Shaia_RenderEntities(game, time_s, resx, resy);

    // 5.5) DE-BUG Hit-&Hurtboxes
    if (rect_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&rect_batch_gl,
                       g_programs[SHADER_BASIC],
                       0, 0, time_s, resx, resy);
        batch_clear_gl(&rect_batch_gl);
    }

    // 6) Text
    flush_text_batches(g_programs[SHADER_BASIC], 0, 0, time_s, resx, resy);

    // 7.1) HUD
    // Draw player HUD
    Entity* player = game->players[0];
    shaia_draw_hud_gl(player);
    // Draw HUD for the enemy whose HUD is active
    for (int i = 0; i < game->entity_count; i++) {
        Entity* e = &game->entities[i];
        if (!e->is_player && e->show_enemy_hud) {
            shaia_draw_enemy_hud_right_gl(e);
            break; // only show one enemy HUD
        }
    }

    // 7.2) Draw Faces / HUD

    // Hero portrait (left)
    shaia_render_portrait_gl(player, 2, 2);

    // Enemy portrait (right)
    for (int i = 0; i < game->entity_count; i++) {
        Entity* e = &game->entities[i];
        if (!e->is_player && e->show_enemy_hud) {

            int px = WINDOW_WIDTH - 64 - 2;  // right side
            int py = 2;                      // top

            shaia_render_portrait_gl(e, px, py);
            break;
        }
    }
}

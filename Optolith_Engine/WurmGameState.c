
// WurmGameState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/*
 * ===============================================================
 * 🖱️ MOUSE → TILE COORDINATE SYSTEM NOTE
 * ===============================================================
 *
 * The game uses THREE different coordinate spaces:
 *
 * 1) WINDOW SPACE (mouse input)
 *   - SDL_GetMouseState() returns (mx, my) in window pixels.
 *   - Range: 0..WINDOW_WIDTH, 0..WINDOW_HEIGHT.
 *   - This is BEFORE any scaling or camera movement.
 *
 * 2) FRAMEBUFFER SPACE (offscreen render target)
 *   - The game world is first rendered into g_off (e.g. 384x216).
 *   - Then it is upscaled by g_cfg.scale (usually 5x).
 *   - The upscaled framebuffer is centered inside the window.
 *   - This is why we subtract offsetX/offsetY:
 *         offsetX = (fbW - gameW) / 2
 *         offsetY = (fbH - gameH) / 2
 *     to convert mouse → framebuffer coordinates.
 *
 * 3) WORLD SPACE (actual game world)
 *   - The wurm, walls, food, etc. are rendered in WORLD PIXELS.
 *   - One tile = w->cell_px pixels (NOT g_cfg.tile_size).
 *       Small maps: 24 px
 *       Large maps: 16 px
 *       FRESSER:    12 px
 *   - The camera shifts the world by (cam_x, cam_y) pixels.
 *   - Rendering formula:
 *         screen_x = world_x + cam_x
 *         screen_y = world_y + cam_y
 *
 * ---------------------------------------------------------------
 * INVERSE MAPPING (mouse → tile)
 * ---------------------------------------------------------------
 *
 * To convert mouse → tile, we must undo ALL transforms:
 *
 * 1) Convert mouse → framebuffer:
 *       gx = mx_raw - offsetX
 *       gy = my_raw - offsetY
 *
 * 2) Undo camera movement (scaled because framebuffer is upscaled):
 *       gx -= cam_x * g_cfg.scale
 *       gy -= cam_y * g_cfg.scale
 *
 * 3) Convert framebuffer pixels → tile index:
 *       framebuffer_tile_px = w->cell_px * g_cfg.scale
 *       tx = gx / framebuffer_tile_px
 *       ty = gy / framebuffer_tile_px
 *
 * This gives correct tile coordinates for:
 *   - 24px tiles (small maps)
 *   - 16px tiles (large maps)
 *   - 12px tiles (FRESSER)
 *   - camera ON or OFF
 *   - centered or scrolling maps
 *
 * If this ever breaks again:
 *   → check w->cell_px
 *   → check cam_x/cam_y
 *   → check g_cfg.scale
 *   → check framebuffer centering offsets
 * ===============================================================
 */

#include "WurmGameState.h"
#include "NEATTrainingState.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "frame_time.h"
#include "SDL_colors.h"
#include "steam_wrapper.h"
#include "wurm_game.h"

extern GameStateManager* wurm_gsm;
GameStateInterface* create_wurm_menu_state(void);

// Worm atlas layout
// atlas_worm.png: 144x144, 24x24 tiles → 6x6 grid
#define WORM_ATLAS_SIZE      144.0f
#define WORM_TILE_SIZE       24.0f
#define WORM_TILES_PER_ROW   6

typedef enum {
    WORM_ROW_HEAD_IDLE  = 0,
    WORM_ROW_HEAD_PANIC = 1,
    WORM_ROW_BODY_EVEN  = 2,
    WORM_ROW_BODY_ODD   = 3,
    WORM_ROW_TAIL       = 4,
    WORM_ROW_TERRAIN    = 5
} WormRow;

typedef enum {
    WORM_DIR_UP = 0,
    WORM_DIR_RIGHT,
    WORM_DIR_DOWN,
    WORM_DIR_LEFT,
    WORM_DIR_COUNT
} WormDir;

// Column indices for DOWN/LEFT/RIGHT/UP base frames (pair per dir)
static const int WORM_HEAD_BASE_COL[WORM_DIR_COUNT] = {
    [WORM_DIR_DOWN]  = 0, // DOWN_1 at col 0, DOWN_2 at col 1
    [WORM_DIR_LEFT]  = 2, // LEFT_1 at col 2, LEFT_2 at col 3
    [WORM_DIR_RIGHT] = 2, // mirror LEFT in shader or by UV
    [WORM_DIR_UP]    = 4  // UP_1 at col 4, UP_2 at col 5
};

static int wurm_stage_wall_variant(WurmStage stage) {
    switch (stage) {
        case WURM_STAGE_01: return 0;
        case WURM_STAGE_03: return 3;
        case WURM_STAGE_05: return 4;
        case WURM_STAGE_07: return 1;
        case WURM_STAGE_09: return 2;
        case WURM_STAGE_11: return 3;
        case WURM_STAGE_13: return 0;
        case WURM_STAGE_15: return 1;
        case WURM_STAGE_17: return 2;
        case WURM_STAGE_19: return 4;
        default:             return 0;
    }
}

typedef struct {
    float x, y;       // position
    float vx, vy;     // velocity
    float life;       // remaining life (seconds)
    SDL_Color color;  // particle color
    int type;         // 0 = death explosion, 1 = boost spark
} WurmParticle;

enum {  MAX_WURM_PARTICLES = 512   };
static WurmParticle particles[MAX_WURM_PARTICLES];

void explode_segment(WurmCell cell, const WurmGameWrapper* w) {
    // Center of the cell (world-space)
    float cx = cell.x * w->cell_px + w->cell_px * 0.5f;
    float cy = cell.y * w->cell_px + w->cell_px * 0.5f;

    for (int i = 0; i < MAX_WURM_PARTICLES; i++) {

        if (particles[i].life <= 0.0f) {

            particles[i].type = 0; // 0 = death explosion

            // Start at the center of the exploded segment
            particles[i].x = cx;
            particles[i].y = cy;

            // Random angle 0..2π
            float randf = (rng_next(wurm_get_rng(w->game)) / 4294967296.0f);
            float angle = randf * 6.2831853f;

            // Speed: 40–80 px/sec
            float speed = 40.0f + (float)rng_range(wurm_get_rng(w->game), 40);

            particles[i].vx = cosf(angle) * speed;
            particles[i].vy = sinf(angle) * speed;

            // Lifetime: 0.5–1.0 seconds
            particles[i].life = 0.5f + randf * 0.5f;

            // Crisp red pixel chunk
            particles[i].color = COLOR_RED;
            particles[i].color.a = 255;

            break;
        }
    }
}

static SDL_Color boost_flash_color(float t);

static void spawn_boost_spark(float head_x_world,
                       float head_y_world,
                       float dir_x,
                       float dir_y,
                       const WurmGameWrapper* w) {

    for (int i = 0; i < MAX_WURM_PARTICLES; ++i) {
        if (particles[i].life <= 0.0f) {

            particles[i].type = 1; // boost spark

            // Start slightly behind the head center (world-space)
            float back_offset = w->cell_px * 0.5f; // ~1/2 tile behind
            particles[i].x = head_x_world - dir_x * back_offset;
            particles[i].y = head_y_world - dir_y * back_offset;

            // Small random perpendicular jitter so it doesn't form a perfect line
            float jitter = ((int)rng_range(wurm_get_rng(w->game), 200) - 100) / 100.0f; // -1..1
            float nx = -dir_y; // perpendicular
            float ny =  dir_x;

            float base_speed = 90.0f;
            float rand_speed = 40.0f;
            float speed = base_speed + (float)rng_range(wurm_get_rng(w->game), (int)rand_speed);

            // Mostly backwards, plus a bit of sideways jitter
            float vx_dir = -dir_x + nx * (jitter * 1.00f); // 0.25f
            float vy_dir = -dir_y + ny * (jitter * 1.00f);

            float len = sqrtf(vx_dir*vx_dir + vy_dir*vy_dir);
            if (len > 0.0001f) {
                vx_dir /= len;
                vy_dir /= len;
            }

            particles[i].vx = vx_dir * speed;
            particles[i].vy = vy_dir * speed;

            particles[i].life = 0.25f + (rng_next(wurm_get_rng(w->game)) / 4294967296.0f) * 0.15f;

            SDL_Color c = boost_flash_color(w->elapsed_time);
            c.a = 220;
            particles[i].color = c;

            break;
        }
    }
}

static void update_particles(float dt) {

    for (int i = 0; i < MAX_WURM_PARTICLES; i++) {
        if (particles[i].life > 0.0f) {
            particles[i].life -= dt;
            if (particles[i].life <= 0.0f)
                continue;

            particles[i].x += particles[i].vx * dt;
            particles[i].y += particles[i].vy * dt;

            if (particles[i].type == 1) {
                // boost spark: short life fade
                float alpha_t = particles[i].life / 0.3f;
                if (alpha_t < 0.0f) alpha_t = 0.0f;
                if (alpha_t > 1.0f) alpha_t = 1.0f;
                particles[i].color.a = (Uint8)(255 * alpha_t);
            } else {
                // death explosion: longer fade
                float alpha_t = particles[i].life / 1.0f;
                if (alpha_t < 0.0f) alpha_t = 0.0f;
                if (alpha_t > 1.0f) alpha_t = 1.0f;
                particles[i].color.a = (Uint8)(255 * alpha_t);
            }
        }
    }
}

static void render_particles_world(const WurmGameWrapper* w,
                                   SpriteBatchGL* particle_batch) {

    for (int i = 0; i < MAX_WURM_PARTICLES; i++) {

        if (particles[i].life > 0.0f) {

            float size = (particles[i].type == 1)
            ? w->cell_px * 0.10f   // tiny boost spark
            : w->cell_px * 0.20f;  // death chunk

            float x = particles[i].x - size * 0.5f;
            float y = particles[i].y - size * 0.5f;

            batch_add_quad_gl(particle_batch,
                              x, y,
                              size, size,
                              0,0,1,1,
                              particles[i].color);
        }
    }
}

//  ☀️ SHADER_LAZER & ⚡ SHADER_LIGHTNING
static Vec2f wurm_cell_to_px(const WurmGameWrapper* w, WurmCell c) {
    float world_x = (c.x + 0.5f) * w->cell_px;
    float world_y = (c.y + 0.5f) * w->cell_px;

    // convert world → screen, same as everything else you draw
    float screen_x = world_x + w->cam_x;
    float screen_y = world_y + w->cam_y;

    return (Vec2f){ screen_x, screen_y };
}

static void spawn_beam_between_heads(WurmGameWrapper* w,
                                     BeamEffect* beam,
                                     WurmCell from,
                                     WurmCell to,
                                     float thickness,
                                     Vec3f color,
                                     float duration) {

    beam->active = true;
    beam->start  = wurm_cell_to_px(w, from);
    beam->end    = wurm_cell_to_px(w, to);

    beam->thickness = thickness;
    beam->color = color;
    beam->start_time = g_frame_time.ticks * 0.001f;
    beam->duration = duration;


}

void krieg_apply_lightning(WurmGameWrapper* w, WurmCell from, WurmCell to) {

    spawn_beam_between_heads(
        w,
        &w->lightning,
        from,
        to,
        6.0f,
        (Vec3f){0.4f, 0.6f, 1.0f},
                             0.18f
    );

    krieg_apply_speed_modifier(w->game, to, 0.5f, 8.0f);
}

void krieg_apply_lazer(WurmGameWrapper* w, WurmCell from, WurmCell to) {

    spawn_beam_between_heads(
        w,
        &w->lazer,
        from,
        to,
        8.0f,
        (Vec3f){1.0f, 0.2f, 0.1f},
                             0.18f
    );

    krieg_apply_speed_modifier(w->game, to, 1.5f, 8.0f);
}

WurmGame* wurm_state_get_game(GameStateInterface* state) {
    WurmGameWrapper* w = (WurmGameWrapper*)state;
    return w->game;
}

void wurm_update_music_for_stage(WurmGame* game) {

    if (!game || wurm_game_is_training(game))
        return;  // 🔇 no music in training

    WurmStageType type = wurm_stage_get_type(wurm_game_get_stage(game));

    switch (type) {

        case WURM_STAGE_TYPE_KRIEG:
            play_music_endless("night_of_the_streets");
            break;

        case WURM_STAGE_TYPE_FRESSA:
            play_music("boss_battle_2_intro");
            wurm_game_set_fresser_intro_start(game, g_frame_time.ticks);
            wurm_game_set_fresser_intro_playing(game, true);
            break;

        case WURM_STAGE_TYPE_BOSS:
            play_music_endless("boss_battle_5");
            break;

        default:
            play_music_endless("leap");
            break;
    }
}

static void show_ai_error(WurmGameWrapper* w, const char* msg) {
    snprintf(w->ai_error_msg, sizeof(w->ai_error_msg), "%s", msg);
    w->ai_error_timer = 2.0f;   // show for 2 seconds
}

static void toggle_ai(WurmGameWrapper* w, WurmAIType requested) {
    // If pressing the same AI → turn OFF
    if (w->ai_mode == requested) {
        w->ai_mode = WURM_AI_OFF;
    } else {
        w->ai_mode = requested;
    }

    wurm_game_set_ai_mode(w->game, w->ai_mode);
    // Reset display timer
    w->ai_display_timer = 1.0f; // show for 1 second
}

//  Simple CRT collapse helper (500ms)
static bool wurm_crt_active = false;
static float wurm_crt_timer = 0.0f;

static void wurm_trigger_crt(void) {
    wurm_crt_active = true;
    wurm_crt_timer = 0.0f;
    g_post_shader_override = SHADER_CRT_COLLAPSE;
    play_sound("power_off");
    Mix_HaltMusic();
}

static bool wurm_update_crt(float dt) {
    if (!wurm_crt_active) {
        g_crt_progress = -1.0f;
        return false;
    }

    wurm_crt_timer += dt;

    float t = wurm_crt_timer / 0.5f;
    if (t > 1.0f) t = 1.0f;

    g_crt_progress = t;

    return (wurm_crt_timer >= 0.5f);
}


static void handle_event(GameStateInterface* self, SDL_Event* e) {
    WurmGameWrapper* w = (WurmGameWrapper*)self;
    if (!w->game) return;

    // KEYBOARD EVENTS
    if (e->type == SDL_KEYDOWN && e->key.repeat == 0) {

        SDL_Keycode key = e->key.keysym.sym;

        // GAMEPLAY MODE
        if (w->mode == WURM_MODE_PLAY) {

            switch (key) {

                // EXIT / CANCEL
                case SDLK_ESCAPE:
                    if (wurm_game_is_training(w->game)) {
                        neat_cancel_requested = true;
                        break;
                    }
                    wurm_trigger_crt();
                    break;

                    // AI TOGGLES
                case SDLK_F1:
                    toggle_ai(w, WURM_AI_GREEDY);
                    wurm_game_set_greedy_player_flag(
                        w->game,
                        wurm_game_get_ai_mode(w->game) == WURM_AI_GREEDY
                    );
                    break;

                case SDLK_F2:
                    toggle_ai(w, WURM_AI_PATH);
                    break;

                case SDLK_F3:
                    toggle_ai(w, WURM_AI_RESTORATION);
                    break;

                case SDLK_F4: {
                    if (w->ai_mode == WURM_AI_NEAT) {
                        toggle_ai(w, WURM_AI_NEAT);
                        break;
                    }

                    if (neat_load_best(NEAT_SAVE_PATH)) {
                        printf("Loaded NEAT best genome.\n");
                        toggle_ai(w, WURM_AI_NEAT);
                    } else {
                        printf("No NEAT best genome found (%s)\n", NEAT_SAVE_PATH);
                        show_ai_error(w, "No NEAT best genome found!");
                    }
                } break;

                // TRAINING
                case SDLK_F5:
                    if (wurm_game_is_training(w->game)) {
                        neat_cancel_requested = true;
                    } else {
                        neat_cancel_requested = false;
                        push_state(get_wurm_gsm(), create_neat_training_state(200));
                    }
                    break;

                    // NOTE CHEAT: Skip stage
                case SDLK_F8:
                    wurm_game_force_stage02(w->game);
                    wurm_update_music_for_stage(w->game);
                    wurm_game_set_highscore(w->game, 0);
                    wurm_game_set_pending_calories(w->game, 0);
                    wurm_game_set_drip_active(w->game, false);
                    break;
            }
        }

        // GAME OVER MODE (keyboard)
        else if (w->mode == WURM_MODE_GAME_OVER) {

            if (key == SDLK_RETURN) {

                // 🔥 Reset highscore ONLY when starting a new run
                wurm_game_set_highscore(w->game, 0);
                wurm_game_set_pending_calories(w->game, 0);
                wurm_game_set_drip_active(w->game, false);

                // Reset stage + game
                wurm_game_set_stage(w->game, WURM_STAGE_00);
                wurm_game_reset(w->game);

                // Reset defeat sound flag
                w->defeat_sound_played = false;

                w->mode = WURM_MODE_PLAY;
            }
            else if (key == SDLK_ESCAPE) {
                wurm_trigger_crt();
            }
        }
    }

    // CONTROLLER EVENTS
    if (e->type == SDL_CONTROLLERBUTTONDOWN) {

        switch (e->cbutton.button) {

            // A → ENTER / Confirm
            case SDL_CONTROLLER_BUTTON_A:
                if (w->mode == WURM_MODE_GAME_OVER) {

                    wurm_game_set_highscore(w->game, 0);
                    wurm_game_set_pending_calories(w->game, 0);
                    wurm_game_set_drip_active(w->game, false);

                    wurm_game_set_stage(w->game, WURM_STAGE_00);
                    wurm_game_reset(w->game);

                    w->defeat_sound_played = false;
                    w->mode = WURM_MODE_PLAY;
                }
                break;

                // B → ESC / Cancel
            case SDL_CONTROLLER_BUTTON_B:
                if (wurm_game_is_training(w->game)) {
                    neat_cancel_requested = true;
                } else {
                    wurm_trigger_crt();
                }
                break;

                // X → AI Restoration
            case SDL_CONTROLLER_BUTTON_X:
                toggle_ai(w, WURM_AI_RESTORATION);
                break;

                // Y → AI Greedy
            case SDL_CONTROLLER_BUTTON_Y:
                toggle_ai(w, WURM_AI_GREEDY);
                wurm_game_set_greedy_player_flag(
                    w->game,
                    wurm_game_get_ai_mode(w->game) == WURM_AI_GREEDY
                );
                break;

                // L1 → AI Path
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                toggle_ai(w, WURM_AI_PATH);
                break;

                // R1 → AI NEAT
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                toggle_ai(w, WURM_AI_NEAT);
                break;

            case SDL_CONTROLLER_BUTTON_START:
                break;

            default:
                break;
        }
    }

    // MOUSE EVENTS (independent of keyboard/controller)
    if (w->mode == WURM_MODE_GAME_OVER) {

        int mx, my;
        Uint32 mouse = SDL_GetMouseState(&mx, &my);
        bool mouse_down = (mouse & SDL_BUTTON(SDL_BUTTON_LEFT));
        bool mouse_clicked = mouse_down && !w->mouse_was_down;
        w->mouse_was_down = mouse_down;

        if (mouse_clicked) {

            // Restart game (same as ENTER)
            wurm_game_set_highscore(w->game, 0);
            wurm_game_set_pending_calories(w->game, 0);
            wurm_game_set_drip_active(w->game, false);

            wurm_game_set_stage(w->game, WURM_STAGE_00);
            wurm_game_reset(w->game);

            w->defeat_sound_played = false;
            w->mode = WURM_MODE_PLAY;
        }
    }
}

static void update_player_interp(WurmGameWrapper* w, float dt) {

    int len = 0;
    const WurmCell* cells = wurm_game_get_wurm_cells(w->game, &len);

    if (len > MAX_WURM_CELLS)
        len = MAX_WURM_CELLS;

    bool first_snapshot = (w->curr_count == 0);
    bool stepped = false;

    if (!first_snapshot) {
        if (len == w->curr_count) {
            if (len > 0 &&
                memcmp(w->curr_cells, cells, sizeof(WurmCell) * len) != 0)
            {
                stepped = true;
            }
        } else {
            stepped = true;
        }
    }

    if (first_snapshot) {
        if (len > 0) {
            memcpy(w->curr_cells, cells, sizeof(WurmCell) * len);
            memcpy(w->prev_cells, cells, sizeof(WurmCell) * len);
        }
        w->curr_count = len;
        w->prev_count = len;
        w->step_accum = 0.0f;
    }
    else if (stepped) {
        if (w->curr_count > 0) {
            memmove(w->prev_cells, w->curr_cells,
                    sizeof(WurmCell) * w->curr_count);
            w->prev_count = w->curr_count;
        }
        if (len > 0) {
            memcpy(w->curr_cells, cells, sizeof(WurmCell) * len);
        }
        w->curr_count = len;
        w->step_accum = 0.0f;
    }
    else {
        w->step_accum += dt;
    }
}

static void update_boss_interp(WurmGameWrapper* w, int boss_index, float dt) {

    int boss_len = 0;
    const WurmCell* boss_cells =
    wurm_game_get_boss_cells(w->game, boss_index, &boss_len);

    if (boss_len > MAX_WURM_CELLS)
        boss_len = MAX_WURM_CELLS;

    bool boss_first_snapshot = (w->boss_curr_count[boss_index] == 0);
    bool boss_stepped = false;

    if (!boss_first_snapshot) {
        if (boss_len == w->boss_curr_count[boss_index]) {
            if (boss_len > 0 &&
                memcmp(w->boss_curr_cells[boss_index], boss_cells,
                       sizeof(WurmCell) * boss_len) != 0)
            {
                boss_stepped = true;
            }
        } else {
            boss_stepped = true;
        }
    }

    if (boss_first_snapshot) {
        if (boss_len > 0) {
            memcpy(w->boss_curr_cells[boss_index], boss_cells,
                   sizeof(WurmCell) * boss_len);
            memcpy(w->boss_prev_cells[boss_index], boss_cells,
                   sizeof(WurmCell) * boss_len);
        }
        w->boss_curr_count[boss_index] = boss_len;
        w->boss_prev_count[boss_index] = boss_len;
        w->boss_step_accum[boss_index] = 0.0f;
    }
    else if (boss_stepped) {
        if (w->boss_curr_count[boss_index] > 0) {
            memmove(w->boss_prev_cells[boss_index],
                    w->boss_curr_cells[boss_index],
                    sizeof(WurmCell) * w->boss_curr_count[boss_index]);
            w->boss_prev_count[boss_index] = w->boss_curr_count[boss_index];
        }
        if (boss_len > 0) {
            memcpy(w->boss_curr_cells[boss_index], boss_cells,
                   sizeof(WurmCell) * boss_len);
        }
        w->boss_curr_count[boss_index] = boss_len;
        w->boss_step_accum[boss_index] = 0.0f;
    }
    else {
        w->boss_step_accum[boss_index] += dt;
    }
}

// 🔍 ZOOM level basically
static void wurm_refresh_stage_settings(WurmGameWrapper* w) {

    WurmStage stage = w->last_stage;

    // Update wall variant
    w->terrain_wall_variant = wurm_stage_wall_variant(stage);

    // Refresh grid size
    w->grid_w = wurm_game_get_grid_w(w->game);
    w->grid_h = wurm_game_get_grid_h(w->game);

    WurmStageType type = wurm_stage_get_type(stage);

    // FRESSER OVERRIDE: always 12px tiles
    if (type == WURM_STAGE_TYPE_FRESSA) {
        w->cell_px = 12;
        w->cam_follow_enabled = true;
        return;
    }

    // Normal logic: small boards scale to screen
    if (w->grid_w <= 20 && w->grid_h <= 14) {
        w->cell_px = WINDOW_HEIGHT / w->grid_h;
        w->cam_follow_enabled = false;
    } else {
        w->cell_px = 16;  // normal TILE_SIZE = 24
        w->cam_follow_enabled = true;
    }
}

// 🖱️ Mouse Controll via Greedy AI
static bool mouse_to_tile(WurmGameWrapper* w, int* out_tx, int* out_ty) {

    int mx_raw, my_raw;
    SDL_GetMouseState(&mx_raw, &my_raw);

    // Framebuffer size
    int fbW, fbH;
    SDL_GL_GetDrawableSize(g_app.window, &fbW, &fbH);

    // Game render size
    int gameW = g_off.width  * g_cfg.scale;
    int gameH = g_off.height * g_cfg.scale;

    // Center offset
    int offsetX = (fbW - gameW) / 2;
    int offsetY = (fbH - gameH) / 2;

    // Convert to game-space
    int gx = mx_raw - offsetX;
    int gy = my_raw - offsetY;

    if (gx < 0 || gy < 0 || gx >= gameW || gy >= gameH)
        return false;

    // ⭐ Correct: subtract camera offset (scaled)
    gx -= (int)(w->cam_x * g_cfg.scale);
    gy -= (int)(w->cam_y * g_cfg.scale);

    // ⭐ Correct divisor: actual tile size in framebuffer
    int framebuffer_tile_px = g_cfg.scale * w->cell_px;

    int tx = gx / framebuffer_tile_px;
    int ty = gy / framebuffer_tile_px;

    *out_tx = tx;
    *out_ty = ty;
    return true;
}

static void update(GameStateInterface* self, Uint32 delta_ms) {

    (void)delta_ms;

    WurmGameWrapper* w = (WurmGameWrapper*)self;
    if (!w->game) return;

    float dt = g_frame_time.delta_s;

    // 🔥 Drive collapse animation
    if (wurm_update_crt(dt)) {
        self->finished = true;
        return;
    }

    if (w->mode == WURM_MODE_PLAY) {

        // 🎼 FRESSER MUSIC intro → loop
        WurmGame* g = w->game;
        Uint32 now = g_frame_time.ticks;

        if (!wurm_game_is_training(g) && wurm_game_is_fresser_intro_playing(g)) {
            Uint32 start = wurm_game_get_fresser_intro_start(g);

            if (now - start >= 26000) {
                wurm_game_set_fresser_intro_playing(g, false);
                play_music_endless("boss_battle_2_loop");
            }
        }

        if (w->ai_error_timer > 0.0f) {
            w->ai_error_timer -= dt;
        }

        if (w->ai_display_timer > 0.0f) {
            w->ai_display_timer -= dt;
        }

        // -2. Stage change: update wall variant + grid + camera mode
        WurmStage stage_now = wurm_game_get_stage(w->game);

        if (stage_now != w->last_stage) {
            w->last_stage = stage_now;
            wurm_refresh_stage_settings(w);
        }

        // -1. update particles
        update_particles(dt);

        // 0. spawn explosion particles for new death segment (PLAYER)
        int seg_idx = wurm_game_get_death_segment_index(w->game);

        if (seg_idx >= 0) {
            w->segment_explode_time[seg_idx] = w->elapsed_time;

            int count = 0;
            const WurmCell* cells = wurm_game_get_wurm_cells(w->game, &count);

            if (seg_idx < count) {
                for (int k = 0; k < 12; ++k)
                    explode_segment(cells[seg_idx], w);

                if (!wurm_game_is_training(w->game))
                    play_sound_on_channel("crit", -1);
            }

            wurm_game_clear_death_segment_index(w->game);
        }

        // 0b. spawn explosion particles for bosses (multi‑boss)
        int boss_count = wurm_game_get_boss_count(w->game);

        for (int b = 0; b < boss_count; ++b) {

            int boss_idx = wurm_game_get_boss_explode_index(w->game, b);

            if (boss_idx >= 0) {
                int count = w->boss_curr_count[b];
                if (boss_idx < count) {
                    for (int k = 0; k < 12; ++k)
                        explode_segment(w->boss_curr_cells[b][boss_idx], w);

                    play_sound_on_channel("crit", -1);
                }

                w->boss_segment_explode_time[b][boss_idx] = w->elapsed_time;
                wurm_game_clear_boss_explode_index(w->game, b);
            }
        }

        // 1. Get head position BEFORE update (for footsteps sound only)
        int before_x = 0, before_y = 0;
        wurm_game_get_head_position(w->game, &before_x, &before_y);

        //BEGIN 🖱️
        // 1.9 Mouse Controll via Greedy AI
        int tile_x, tile_y;
        bool inside = mouse_to_tile(w, &tile_x, &tile_y);

        w->mouse_tile_valid = inside;
        // Marker
        if (inside) {
            w->mouse_tile_x = tile_x;
            w->mouse_tile_y = tile_y;
        }

        Uint32 mouse = SDL_GetMouseState(NULL, NULL);
        bool lmb = mouse & SDL_BUTTON(SDL_BUTTON_LEFT);
        bool rmb = mouse & SDL_BUTTON(SDL_BUTTON_RIGHT);

        // LMB: mouse-driven greedy AI
        if (inside && lmb)
        {
            // Activate mouse AI
            wurm_game_set_mouse_ai(w->game, true);
            wurm_game_set_mouse_target(w->game, tile_x, tile_y);

            // If player did NOT enable greedy manually (F1),
            // temporarily enable greedy for mouse control
            if (!wurm_game_get_greedy_player_flag(w->game) &&
                wurm_game_get_ai_mode(w->game) == WURM_AI_OFF)
            {
                wurm_game_set_ai_mode(w->game, WURM_AI_GREEDY);
            }
        }
        else
        {
            // Mouse released → disable mouse AI
            wurm_game_set_mouse_ai(w->game, false);

            // If greedy was enabled ONLY by the mouse,
            // restore AI mode back to OFF
            if (!wurm_game_get_greedy_player_flag(w->game) &&
                wurm_game_get_ai_mode(w->game) == WURM_AI_GREEDY)
            {
                wurm_game_set_ai_mode(w->game, WURM_AI_OFF);
            }
        }

        // RMB: boost
        wurm_game_set_mouse_boost(w->game, rmb);
        //END 🖱️

        // 2. Update wurm logic
        wurm_game_update(w->game, dt);
        w->frame_count++;
        w->elapsed_time += dt;

        // ⭐ 2.1) handle KRIEG powerup event
        KriegEvent* ev = wurm_game_get_krieg_event(g);

        if (ev->active) {

            if (ev->type == 0) {
                krieg_apply_lightning(w, ev->eater, ev->target);
                if (!wurm_game_is_training(g))
                    play_sound("lightning_strike");
            } else {
                krieg_apply_lazer(w, ev->eater, ev->target);
                if (!wurm_game_is_training(g))
                    play_sound("lazer");
            }

            ev->active = false;
        }

        // 🔄 Sync interpolation step_time with game logic (handles boost)
        w->step_time = wurm_game_get_step_time(w->game);

        // Sprite animation timers (player)
        float head_interval = wurm_game_is_in_panic(w->game) ? 0.125f : 0.250f;
        w->worm_anim_accum += dt;
        while (w->worm_anim_accum >= head_interval) {
            w->worm_anim_accum -= head_interval;
            w->worm_anim_frame ^= 1; // toggle 0/1
        }

        // Boss animation: use any boss panic state to drive shared frame
        WurmStageType st_type = wurm_stage_get_type(wurm_game_get_stage(w->game));

        if (st_type == WURM_STAGE_TYPE_BOSS ||
            st_type == WURM_STAGE_TYPE_KRIEG ||
            st_type == WURM_STAGE_TYPE_FRESSA) {

            bool any_boss_panic = false;
            for (int b = 0; b < boss_count; ++b) {
                if (wurm_game_is_boss_in_panic(w->game, b)) {
                    any_boss_panic = true;
                    break;
                }
            }

            float boss_interval = any_boss_panic ? 0.125f : 0.250f;
            w->boss_anim_accum += dt;
            while (w->boss_anim_accum >= boss_interval) {
                w->boss_anim_accum -= boss_interval;
                w->boss_anim_frame ^= 1;
            }
        }

        // 3. Get head position AFTER update (for sound only)
        int after_x = 0, after_y = 0;
        wurm_game_get_head_position(w->game, &after_x, &after_y);

        if (before_x != after_x || before_y != after_y) {
            if (!wurm_game_is_training(w->game))
                play_sound_on_channel("footsteps", -1);
        }

        // 4. PLAYER interpolation bookkeeping
        update_player_interp(w, dt);

        // ⭐ REAL HEAD WORLD-SPACE POSITION + DIRECTION FOR TRAILS
        if (w->curr_count > 0 && w->prev_count > 0) {
            float hx_curr = (float)w->curr_cells[0].x;
            float hy_curr = (float)w->curr_cells[0].y;
            float hx_prev = (float)w->prev_cells[0].x;
            float hy_prev = (float)w->prev_cells[0].y;

            w->head_prev_x = hx_curr * w->cell_px + w->cell_px * 0.5f;
            w->head_prev_y = hy_curr * w->cell_px + w->cell_px * 0.5f;

            float dx = hx_curr - hx_prev;
            float dy = hy_curr - hy_prev;

            float len_dir = sqrtf(dx*dx + dy*dy);
            if (len_dir > 0.0001f) {
                dx /= len_dir;
                dy /= len_dir;
            } else {
                dx = 1.0f;
                dy = 0.0f;
            }

            w->head_prev_dx = dx;
            w->head_prev_dy = dy;
        }

        // 🔍 Compute interpolated head position for camera
        if (w->prev_count > 0 && w->curr_count > 0 && w->step_time > 0.0f) {
            float t = w->step_accum / w->step_time;
            if (t > 1.0f) t = 1.0f;

            float hx0 = (float)w->prev_cells[0].x;
            float hy0 = (float)w->prev_cells[0].y;
            float hx1 = (float)w->curr_cells[0].x;
            float hy1 = (float)w->curr_cells[0].y;

            w->interp_head_x = hx0 + (hx1 - hx0) * t;
            w->interp_head_y = hy0 + (hy1 - hy0) * t;
        } else {
            int hx = 0, hy = 0;
            wurm_game_get_head_position(w->game, &hx, &hy);
            w->interp_head_x = (float)hx;
            w->interp_head_y = (float)hy;
        }

        // 4b. BOSS interpolation bookkeeping (multi‑boss)
        for (int b = 0; b < boss_count; ++b)
            update_boss_interp(w, b, dt);

        // 5. Check for death
        if (wurm_game_is_game_over(w->game)) {

            if (w->mode != WURM_MODE_GAME_OVER) {
                // ⭐ FIRST FRAME entering GAME OVER
                w->mode = WURM_MODE_GAME_OVER;
                w->mouse_was_down = false;

                if (!w->defeat_sound_played && !wurm_game_is_training(w->game)) {
                    play_sound_on_channel("defeat_1", -1);
                    w->defeat_sound_played = true;
                }

                // ⭐ STEAM HOOK "LEADERBOARD"
                // ⭐ Upload score to Steam
                if (!wurm_game_is_training(w->game)) {
                    int score = wurm_game_get_highscore(w->game);
                    steam_upload_score(score);
                }
            }
        }
    }
}

// 🔍 camera
static bool wurm_camera_should_follow(const WurmGameWrapper* w) {
    float world_w = w->grid_w * w->cell_px;
    float world_h = w->grid_h * w->cell_px;

    // If the board is significantly larger than the window, allow follow
    return (world_w > WINDOW_WIDTH  * 1.2f) ||
    (world_h > WINDOW_HEIGHT * 1.2f);
}

static void wurm_update_camera(WurmGameWrapper* w) {

    WurmGame* game = w->game;
    WurmStageType st = wurm_stage_get_type(wurm_game_get_stage(game));

    // If camera follow is disabled, center the board
    if (!w->cam_follow_enabled) {
        float world_w = w->grid_w * w->cell_px;
        float world_h = w->grid_h * w->cell_px;

        w->cam_x = (WINDOW_WIDTH  - world_w) * 0.5f;
        w->cam_y = (WINDOW_HEIGHT - world_h) * 0.5f;
        return;
    }

    float head_px, head_py;
    // NOTE: smooth FRESSER camera now!
    if (st == WURM_STAGE_TYPE_FRESSA)
    {
        // FRESSER: use continuous center position for smooth camera
        float fress_px = wurm_game_get_fress_px(game); // in TILE_SIZE space, center-based
        float fress_py = wurm_game_get_fress_py(game);

        // Convert FRESSER pixels (TILE_SIZE) → tile coords
        float tile_x = fress_px / (float)TILE_SIZE;
        float tile_y = fress_py / (float)TILE_SIZE;

        // Then to render pixels
        head_px = tile_x * (float)w->cell_px;
        head_py = tile_y * (float)w->cell_px;
    }
    else
    {
        // Normal wurm: follow interpolated head
        head_px = w->interp_head_x * (float)w->cell_px;
        head_py = w->interp_head_y * (float)w->cell_px;
    }

    // Smooth camera centering
    float target_x = WINDOW_WIDTH  * 0.5f - head_px;
    float target_y = WINDOW_HEIGHT * 0.5f - head_py;

    const float lerp = 0.15f;
    w->cam_x += (target_x - w->cam_x) * lerp;
    w->cam_y += (target_y - w->cam_y) * lerp;

    // Clamp to world bounds
    float world_w = w->grid_w * w->cell_px;
    float world_h = w->grid_h * w->cell_px;

    float min_x = WINDOW_WIDTH  - world_w;
    float min_y = WINDOW_HEIGHT - world_h;

    if (world_w > WINDOW_WIDTH) {
        if (w->cam_x < min_x) w->cam_x = min_x;
        if (w->cam_x > 0.0f)  w->cam_x = 0.0f;
    }

    if (world_h > WINDOW_HEIGHT) {
        if (w->cam_y < min_y) w->cam_y = min_y;
        if (w->cam_y > 0.0f)  w->cam_y = 0.0f;
    }
}

// Forward declaration: GL render helper
static void wurm_render_gl(WurmGameWrapper* w);

static void render(GameStateInterface* self) {
    WurmGameWrapper* w = (WurmGameWrapper*)self;

    float time_s = g_frame_time.ticks * 0.001f;
    float resx   = (float)g_off.width;
    float resy   = (float)g_off.height;

    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&wurm_food_batch_gl);
    batch_clear_gl(&wurm_glow_batch_gl);
    batch_clear_gl(&wurm_hud_batch_gl);
    batch_clear_gl(&wurm_terrain_batch_gl);
    batch_clear_gl(&wurm_flash_batch_gl);
    batch_clear_gl(&wurm_marker_batch_gl);
    batch_clear_gl(&wurm_worm_batch_gl);
    batch_clear_gl(&wurm_particle_batch_gl);

    clear_text_batches();

    // 💥 Screen Shake (during death explosion)
    float shake_x = 0.0f;
    float shake_y = 0.0f;

    if (wurm_game_is_in_death_anim(w->game)) {
        float t = wurm_game_get_death_timer(w->game); // 1 → 0
        float intensity = t * 8.0f;

        shake_x = ((int)rng_range(wurm_get_rng(w->game), 5) - 2) * intensity;
        shake_y = ((int)rng_range(wurm_get_rng(w->game), 5) - 2) * intensity;
    }

    // 🔍 Update local camera (sets w->cam_x / w->cam_y)
    wurm_update_camera(w);

    // World rendering (uses rect_batch_gl + internal batches)
    wurm_render_gl(w);

    // Game over overlay text (screen-space)
    if (w->mode == WURM_MODE_GAME_OVER) {

        char buf[128];

        draw_text_gl("You have just killed your worm!", 60, 60, COLOR_RED);

        snprintf(buf, sizeof(buf), "    Your score was %d points.", wurm_game_get_score(w->game));
        draw_text_gl(buf, 40, 90, COLOR_GOLD);

        snprintf(buf, sizeof(buf),
                 "    Your highscore was %d points.",
                 wurm_game_get_highscore(w->game));
        draw_text_gl(buf, 40, 110, COLOR_GREEN);

        draw_text_gl("Press <ENTER> to try again.", 60, 160, COLOR_GREY);
        draw_text_gl("   Press <ESC> to quit.", 60, 180, COLOR_DRAWGRAY);
    }

    // Victory!
    if (wurm_game_is_victory_freeze(w->game))
    {
        const char* msg = wurm_game_get_victory_message(w->game);

        float t = g_frame_time.ticks * 0.001f;
        float pulse = (sinf(t * 4.0f) * 0.5f) + 0.5f;

        SDL_Color col = {
            (Uint8)(200 + 55 * pulse),
            (Uint8)(180 + 75 * pulse),
            0,
            255
        };

        // Center text (roughly)
        int x = (g_off.width  / 2 - (strlen(msg) * 6)) - 30 ;
        int y = g_off.height / 2 - 10;

        draw_text_bigger_gl(msg, x, y, col);
    }

    // ✅ World batch: camera + shake
    if (rect_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&rect_batch_gl,
                       g_programs[SHADER_BASIC],
                       w->cam_x + shake_x,
                       w->cam_y + shake_y,
                       time_s,
                       resx,
                       resy);
    }

    // ✅ Text is screen-space → no camera, no shake
    flush_text_batches(g_programs[SHADER_TEXT_RAINBOW],
                       0.0f, 0.0f,
                       time_s,
                       resx,
                       resy);

    // Cursor + effects (screen-space)
    render_cursor_gl_wurm();
    // old effects_batch_gl  wurm_food_batch_gl
    if (wurm_food_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&wurm_food_batch_gl, g_programs[SHADER_BASIC],
                       0.0f, 0.0f,
                       time_s,
                       resx,
                       resy);
    }
}

static void wurm_on_enter(GameStateInterface* self) {
    WurmGameWrapper* w = (WurmGameWrapper*)self;

    // RESET CRT collapse state
    wurm_crt_active = false;
    wurm_crt_timer = 0.0f;
    g_crt_progress = -1.0f;

    g_post_shader_override = SHADER_CRT; // NOTE: activate CRT FBO Shader only for WurmGame

    w->cam_follow_enabled = wurm_camera_should_follow(w);
    wurm_update_music_for_stage(w->game);
}

static void wurm_on_exit(GameStateInterface* self) {
    WurmGameWrapper* w = (WurmGameWrapper*)self;

    // NOTE: Hack to resume main game music
    SDL_PauseAudio(1);
    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    if (w->game) {
        wurm_game_destroy(w->game);
        w->game = NULL;
    }

    clear_text_cache();
    clear_text_batches();

    g_post_shader_override = SHADER_PRESENT;    // reset FBO shader

    free(w);

    if (wurm_crt_active) {
        push_state(wurm_gsm, create_wurm_menu_state());
    }
}

static bool is_finished(GameStateInterface* self) {
    if (self->has_been_popped) return false;
    return self->finished;
}

bool wurm_game_finished(GameStateInterface* state) {
    return ((WurmGameWrapper*)state)->base.finished;
}

GameStateInterface* create_wurm_game_state(void) {

    WurmGameWrapper* w = (WurmGameWrapper*)calloc(1, sizeof(WurmGameWrapper));
    if (!w) return NULL;

    memset(w, 0, sizeof(*w));

    // Shader beams
    w->lightning.active = false;
    w->lazer.active     = false;

    WurmGameConfig cfg = {
        .grid_width  = STAGE_WIDTH,
        .grid_height = STAGE_HEIGHT,
        .step_time   = BASE_PLAYER_STEP_TIME,
        .initial_length = 4,
        .rng_seed    = 0,
    };

    w->worm_anim_accum = 0.0f;
    w->worm_anim_frame = 0;

    w->boss_anim_accum = 0.0f;
    w->boss_anim_frame = 0;

    w->terrain_wall_variant = 0;


    w->game = wurm_game_create(&cfg);
    if (!w->game) {
        free(w);
        return NULL;
    }

    w->mode = WURM_MODE_PLAY;

    // Small boards: scale to screen, no camera follow
    // Large boards: fixed tile size + camera follow
    wurm_refresh_stage_settings(w);

    w->color_wurm  = COLOR_PINK;
    w->color_food   = COLOR_YELLOW;
    w->color_border = COLOR_XP_GREEN;

    w->frame_count = 0;
    w->elapsed_time = 0.0f;

    w->step_time = cfg.step_time;
    w->step_accum = 0.0f;
    w->prev_count = 0;
    w->curr_count = 0;

    for (int i = 0; i < 512; i++)
        w->segment_explode_time[i] = -1.0f;

    // Multi‑boss interpolation + explosion buffers
    for (int b = 0; b < MAX_WURM_BOSSES; b++)
    {
        w->boss_curr_count[b] = 0;
        w->boss_prev_count[b] = 0;
        w->boss_step_accum[b] = 0.0f;

        for (int i = 0; i < MAX_WURM_CELLS; i++)
        {
            w->boss_segment_explode_time[b][i] = -1.0f;
            w->boss_curr_cells[b][i].x = 0;
            w->boss_curr_cells[b][i].y = 0;
            w->boss_prev_cells[b][i].x = 0;
            w->boss_prev_cells[b][i].y = 0;
        }
    }

    w->base.type = STATE_UNKNOWN;
    w->base.handle_event = handle_event;
    w->base.update       = update;
    w->base.render       = render;
    w->base.on_enter     = wurm_on_enter;
    w->base.on_exit      = wurm_on_exit;
    w->base.is_finished  = is_finished;
    w->base.finished     = false;
    w->base.pause_when_covered = false;
    w->base.has_been_popped    = false;
    w->base.has_started        = false;

    w->mouse_tile_x = 0;
    w->mouse_tile_y = 0;
    w->mouse_tile_valid        = false;

    w->cam_x = 0.0f;
    w->cam_y = 0.0f;

    w->ai_mode = WURM_AI_OFF;
    w->ai_cooldown = 0.18f;
    w->ai_timer = 0.0f;

    w->ai_display_timer = 0.0f;

    w->defeat_sound_played = false;

    return (GameStateInterface*)w;
}

//  Wurm GL Rendering
static SDL_Color blend_color(SDL_Color base, float f) {
    // f = 0 → head, f = 1 → tail
    // 0.25f: higher value = darker tail
    float fade = 1.0f - (f * 0.25f);

    SDL_Color out;
    out.r = (Uint8)(base.r * fade);
    out.g = (Uint8)(base.g * fade);
    out.b = (Uint8)(base.b * fade);
    out.a = 255;

    return out;
}

static void wurm_draw_border(const WurmGameWrapper* w) {

    float gw = w->grid_w * w->cell_px;
    float gh = w->grid_h * w->cell_px;

    SDL_Color c = w->color_border;

    // top
    batch_add_quad_gl(&rect_batch_gl,
                      0, 0, gw, 1,
                      0,0,1,1, c);

    // bottom
    batch_add_quad_gl(&rect_batch_gl,
                      0, gh - 1, gw, 1,
                      0,0,1,1, c);

    // left
    batch_add_quad_gl(&rect_batch_gl,
                      0, 0, 1, gh,
                      0,0,1,1, c);

    // right
    batch_add_quad_gl(&rect_batch_gl,
                      gw - 1, 0, 1, gh,
                      0,0,1,1, c);

}

static void get_food_uv(Food sym,
                        float *u0, float *v0,
                        float *u1, float *v1) {

    int row = 0, col = 0;
    switch (sym) {
        case SYM_ORANGE:   row = 0; col = 2; break;
        case SYM_PLUM:     row = 0; col = 3; break;
        case SYM_CHERRY:   row = 1; col = 0; break;
        case SYM_CHERRY_2: row = 1; col = 1; break;
        case SYM_CHERRY_3: row = 1; col = 2; break;
        case SYM_LEMON:    row = 2; col = 3; break;
        case SYM_BATTERY:  row = 2; col = 1; break;
        case SYM_FUELCAN:  row = 2; col = 0; break;
        default:           row = 0; col = 0; break;
    }

    const int stride = FOOD_ATLAS_STRIDE;
    const int pad    = FOOD_ATLAS_PAD;

    float atlasW = (float)(stride * FOOD_ATLAS_COLS);
    float atlasH = (float)(stride * FOOD_ATLAS_ROWS);

    float px0 = (float)(col * stride + pad);
    float py0 = (float)(row * stride + pad);
    float px1 = (float)(col * stride + stride - pad);
    float py1 = (float)(row * stride + stride - pad);

    *u0 = px0 / atlasW;
    *v0 = py0 / atlasH;
    *u1 = px1 / atlasW;
    *v1 = py1 / atlasH;
}

static void draw_food_gl_batched(SpriteBatchGL* sb,
                                 const WurmGameWrapper* w,
                                 int gx, int gy,
                                 Food sym) {

    if (!tex_symbols.id) return;

    float u0, v0, u1, v1;
    get_food_uv(sym, &u0, &v0, &u1, &v1);

    float margin = 0.0f;
    float sz = w->cell_px;

    float world_x = gx * w->cell_px + margin;
    float world_y = gy * w->cell_px + margin;

    batch_add_quad_gl(sb,
                      world_x, world_y,
                      sz, sz,
                      u0, v0, u1, v1,
                      COLOR_WHITE);
}

static void draw_food_gl_scaled_batched(SpriteBatchGL* sb,
                                        float px, float py,
                                        float sx, float sy,
                                        Food sym) {

    if (!tex_symbols.id) return;

    float u0, v0, u1, v1;
    get_food_uv(sym, &u0, &v0, &u1, &v1);

    batch_add_quad_gl(sb,
                      px, py,
                      sx, sy,
                      u0, v0, u1, v1,
                      COLOR_WHITE);
}

static void wrap_brackets(char* dst, size_t dst_size, const char* src) {

    if (dst_size < 3) { // need at least "[x]"
        if (dst_size > 0) dst[0] = '\0';
        return;
    }

    dst[0] = '[';

    // copy src inside brackets, clamped
    size_t max_copy = dst_size - 3; // '[' + src + ']' + '\0'
    size_t src_len = strlen(src);
    if (src_len > max_copy) src_len = max_copy;

    memcpy(dst + 1, src, src_len);

    dst[1 + src_len] = ']';
    dst[2 + src_len] = '\0';
}

static SDL_Color darken(SDL_Color c, float factor) {
    // factor = 1.0 → no change
    // factor = 0.5 → 50% darker
    SDL_Color out;
    out.r = (Uint8)(c.r * factor);
    out.g = (Uint8)(c.g * factor);
    out.b = (Uint8)(c.b * factor);
    out.a = c.a;
    return out;
}

static void worm_get_uv(int col, int row,
                        float* u0, float* v0,
                        float* u1, float* v1) {
    float tile = WORM_TILE_SIZE;
    float inv = 1.0f / WORM_ATLAS_SIZE;

    float x = col * tile;
    float y = row * tile;

    *u0 = x * inv;
    *v0 = y * inv;
    *u1 = (x + tile) * inv;
    *v1 = (y + tile) * inv;
}

static void worm_draw_sprite_colored(const WurmGameWrapper* w,
                                     float gx, float gy,
                                     int col, int row,
                                     bool mirror_x,
                                     SDL_Color tint,
                                     SpriteBatchGL* batch) {

    float world_x = gx * w->cell_px;
    float world_y = gy * w->cell_px;
    float sz      = w->cell_px;

    float u0, v0, u1, v1;
    worm_get_uv(col, row, &u0, &v0, &u1, &v1);

    if (mirror_x) {
        float tmp = u0; u0 = u1; u1 = tmp;
    }

    batch_add_quad_gl(batch,
                      world_x, world_y,
                      sz, sz,
                      u0, v0, u1, v1,
                      tint);
}

static void wurm_draw_floor(const WurmGameWrapper* w,
                             int gx, int gy,
                             SpriteBatchGL* batch) {

    SDL_Color floor_col = {255, 255, 255, 64}; // ~25% alpha
    worm_draw_sprite_colored(w,
                             (float)gx, (float)gy,
                             0, WORM_ROW_TERRAIN,
                             false,
                             floor_col,
                             batch);
}

static void wurm_draw_wall(const WurmGameWrapper* w,
                            int gx, int gy,
                            int wall_variant,
                            SpriteBatchGL* batch) {

    // WALLs = frames 1..5 in wurm_stage_wall_variant() row
    int col = 1 + (wall_variant % 5);

    // Stage‑specific wall color
    SDL_Color wall_col = wurm_get_maze_wall_color(wurm_game_get_stage(w->game));

    // Optional: soften/darken
    wall_col = darken(wall_col, 0.90f);
    wall_col.a = 255;

    worm_draw_sprite_colored(w,
                             (float)gx, (float)gy,
                             col, WORM_ROW_TERRAIN,
                             false,
                             wall_col,
                             batch);
}

typedef enum {
    SEG_DIR_UP,
    SEG_DIR_RIGHT,
    SEG_DIR_DOWN,
    SEG_DIR_LEFT
} SegDir;

static SegDir vec_to_seg_dir(int dx, int dy) {
    if (dx == 1 && dy == 0)  return SEG_DIR_RIGHT;
    if (dx == -1 && dy == 0) return SEG_DIR_LEFT;
    if (dx == 0 && dy == -1) return SEG_DIR_UP;
    return SEG_DIR_DOWN; // dx == 0 && dy == 1 or fallback
}

// ⚡ Shine‑Spark style energy pulse
static SDL_Color boost_flash_color(float t) {
    // t = time in seconds
    // Fast pulse between white and blue
    float pulse = (sinf(t * 20.0f) * 0.5f + 0.5f); // 0..1

    float r = 1.0f;              // stays bright white
    float g = 0.7f + 0.3f * pulse; // slight green shift
    float b = 0.8f + 0.2f * pulse; // blue pulse

    SDL_Color c;
    c.r = (Uint8)(r * 255);
    c.g = (Uint8)(g * 255);
    c.b = (Uint8)(b * 255);
    c.a = 255;
    return c;
}

/*

NOTE: Atlas Layout:

atlas_worm.png Size = 144x144 px;
6 Rows x 6 Columns: TILE (each TILE has a TILE_SIZE of 24 px);
no padding (0 px);
The worm has two animation frames (F0, F1);

Row 0 & 1: Head parts (all 6 Columns are full)

       Column 0     | Column 1     | Column 2     | Column 3     | Column 4     | Column 5
Row 2: body even F0 | body even F1 | V12 body F0  | V12 body F1  | Corner F0    | Corner F1
Row 3: body odd  F0 | body odd  F1 | Empty        | Empty        | Empty        | Empty
Row 4: tail      F0 | tail      F1 | Empty        | Empty        | Empty        | Empty

Row 5: Terrain Tiles (all 6 Columns are full)

*/

// Rotation rules for BODY segments
static float worm_rotation_deg(WormDir dir) {
    switch (dir) {
        case WORM_DIR_DOWN:  return 0.0f;
        case WORM_DIR_UP:    return 180.0f;
        case WORM_DIR_LEFT:  return 90.0f;   // CCW
        case WORM_DIR_RIGHT: return -90.0f;  // CW
        case WORM_DIR_COUNT: break;
    }
    return 0.0f;
}

// 🧱 Corner stuff
static void batch_add_rotated_flipped_quad_gl(
    SpriteBatchGL* batch,
    float x, float y,
    float w, float h,
    float u0, float v0, float u1, float v1,
    SDL_Color tint,
    float angle_deg,
    bool flip_x,
    bool flip_y) {

    if (flip_x) { float t = u0; u0 = u1; u1 = t; }
    if (flip_y) { float t = v0; v0 = v1; v1 = t; }

    batch_add_rotated_quad_gl(batch, x, y, w, h, u0, v0, u1, v1, tint, angle_deg);
}

static void worm_draw_corner(SpriteBatchGL* worm_batch,
                             float world_x,
                             float world_y,
                             int cell_px,
                             SegDir prev_dir,
                             SegDir curr_dir,
                             int anim_frame,
                             SDL_Color tint) {

    int row = WORM_ROW_BODY_EVEN;
    int col = 4 + anim_frame; // Corner F0/F1

    float angle = 0.0f;
    bool flip_x = false;
    bool flip_y = false;

    // Base sprite in atlas: LEFT -> DOWN, but HACK needs +90° globally
    if (prev_dir == SEG_DIR_LEFT && curr_dir == SEG_DIR_DOWN) {
        angle = 0.0f + 90.0f;  // left -> down
    }
    else if (prev_dir == SEG_DIR_RIGHT && curr_dir == SEG_DIR_DOWN) {
        angle = 90.0f + 90.0f; // right -> down
    }
    else if (prev_dir == SEG_DIR_RIGHT && curr_dir == SEG_DIR_UP) {
        angle = 180.0f + 90.0f; // right -> up
    }
    else if (prev_dir == SEG_DIR_LEFT && curr_dir == SEG_DIR_UP) {
        angle = 270.0f + 90.0f; // left -> up
    }
    // Reversed / mirrored paths (vertical -> horizontal)
    else if (prev_dir == SEG_DIR_DOWN && curr_dir == SEG_DIR_LEFT) {
        angle = 0.0f + 90.0f; flip_x = true; flip_y = true;   // down -> left
    }
    else if (prev_dir == SEG_DIR_DOWN && curr_dir == SEG_DIR_RIGHT) {
        angle = 90.0f + 90.0f; flip_x = true; flip_y = true;  // down -> right
    }
    else if (prev_dir == SEG_DIR_UP && curr_dir == SEG_DIR_RIGHT) {
        angle = 180.0f + 90.0f; flip_x = true; flip_y = true; // up -> right
    }
    else if (prev_dir == SEG_DIR_UP && curr_dir == SEG_DIR_LEFT) {
        angle = 270.0f + 90.0f; flip_x = true; flip_y = true; // up -> left
    }

    float u0, v0, u1, v1;
    worm_get_uv(col, row, &u0, &v0, &u1, &v1);

    batch_add_rotated_flipped_quad_gl(
        worm_batch,
        world_x, world_y,
        cell_px, cell_px,
        u0, v0, u1, v1,
        tint,
        angle,
        flip_x,
        flip_y
    );
}

// NOTE: Only *normal* body segments should alternate EVEN/ODD.
//       Head, tail, V12, and corner tiles are special cases and should NOT
//       advance the even/odd pattern. Right now they still increment `i`,
//       which shifts the shadow direction after a corner.
// TODO: Introduce a separate `body_index` that increments only for normal
//       body segments to keep the shadow pattern stable.
//...or... HACK: SKIP interpolation for Corners (only) ?

static void wurm_render_player_worm(const WurmGameWrapper* w,
                                     float t,
                                     SpriteBatchGL* glow_batch,
                                     SpriteBatchGL* worm_batch) {

    WurmGame* game = w->game;
    if (!game)
        return;

    WurmStageType st = wurm_stage_get_type(wurm_game_get_stage(game));

    // 👾 FRESSER branch
    if (st == WURM_STAGE_TYPE_FRESSA)
    {
        float fress_px = wurm_game_get_fress_px(game);
        float fress_py = wurm_game_get_fress_py(game);

        float scale    = (float)w->cell_px / (float)TILE_SIZE;
        float world_cx = fress_px * scale;
        float world_cy = fress_py * scale;

        float world_x = world_cx - 0.5f * w->cell_px;
        float world_y = world_cy - 0.5f * w->cell_px;

        WurmDirection dir = wurm_game_get_direction(game);
        WormDir wdir;
        switch (dir) {
            case WURM_DIR_UP:    wdir = WORM_DIR_UP;    break;
            case WURM_DIR_RIGHT: wdir = WORM_DIR_RIGHT; break;
            case WURM_DIR_DOWN:  wdir = WORM_DIR_DOWN;  break;
            case WURM_DIR_LEFT:  wdir = WORM_DIR_LEFT;  break;
            default:              wdir = WORM_DIR_RIGHT; break;
        }

        int  row        = WORM_ROW_HEAD_IDLE;
        int  col        = WORM_HEAD_BASE_COL[wdir] + w->worm_anim_frame;
        bool head_mirror = (wdir == WORM_DIR_RIGHT);

        SDL_Color tint = wurm_game_is_boosting(game)
        ? boost_flash_color(w->elapsed_time)
        : (SDL_Color){255, 200, 220, 255}; // default: light pink

        // ⭐ BOOST AURA (centered on FRESSER)
        if (wurm_game_is_boosting(game)) {
            float pulse     = (sinf(w->elapsed_time * 40.0f) * 0.5f + 0.5f);
            float aura_size = w->cell_px * (1.4f + pulse * 0.3f);
            float aura_x    = world_cx - aura_size * 0.5f;
            float aura_y    = world_cy - aura_size * 0.5f;

            SDL_Color a_color = boost_flash_color(w->elapsed_time);
            a_color.a = 180;

            batch_add_quad_gl(glow_batch,
                              aura_x, aura_y,
                              aura_size, aura_size,
                              0,0,1,1,
                              a_color);
        }

        // ⭐ BOOST SPARKS (FRESSER mode, using world-space)
        if (wurm_game_is_boosting(game)) {
            int sparks = 2 + rng_range(wurm_get_rng(game), 4);

            float dx = (float)wurm_game_get_dir_dx(dir);
            float dy = (float)wurm_game_get_dir_dy(dir);

            for (int s = 0; s < sparks; s++) {
                float jitter_x = ((rng_range(wurm_get_rng(game), 200) - 100) / 100.0f) * 0.6f;
                float jitter_y = ((rng_range(wurm_get_rng(game), 200) - 100) / 100.0f) * 0.6f;

                spawn_boost_spark(world_cx + jitter_x,
                                  world_cy + jitter_y,
                                  dx, dy, w);
            }
        }

        float glow_size = w->cell_px * 1.6f;
        float glow_x    = world_cx - glow_size * 0.5f;
        float glow_y    = world_cy - glow_size * 0.5f;

        batch_add_quad_gl(glow_batch,
                          glow_x, glow_y,
                          glow_size, glow_size,
                          0,0,1,1,
                          tint);

        float u0, v0, u1, v1;
        worm_get_uv(col, row, &u0, &v0, &u1, &v1);
        if (head_mirror) {
            float tmp = u0; u0 = u1; u1 = tmp;
        }

        batch_add_quad_gl(worm_batch,
                          world_x, world_y,
                          w->cell_px, w->cell_px,
                          u0, v0, u1, v1,
                          tint);

        return;
    }

    // 🐍 NORMAL WURM MODE
    if (w->prev_count > 0 && w->curr_count > 0)
    {
        int count = (w->prev_count < w->curr_count)
        ? w->prev_count
        : w->curr_count;

        SegDir seg_dir[512];

        // Compute segment directions
        for (int i = 0; i < count; ++i) {
            int x_curr = w->curr_cells[i].x;
            int y_curr = w->curr_cells[i].y;

            int x_next = (i + 1 < count) ? w->curr_cells[i + 1].x : x_curr;
            int y_next = (i + 1 < count) ? w->curr_cells[i + 1].y : y_curr;

            seg_dir[i] = vec_to_seg_dir(x_curr - x_next, y_curr - y_next);
        }

        // PASS 1 — DRAW CORNERS ONLY  (so they appear UNDER body parts)
        for (int i = 0; i < count; i++)
        {
            const float REMOVE_DELAY = 0.10f;

            if (wurm_game_is_in_death_anim(game)) {
                float t_exploded = w->segment_explode_time[i];
                if (t_exploded >= 0.0f &&
                    (w->elapsed_time - t_exploded) >= REMOVE_DELAY)
                    continue;
            }

            // Interpolated position
            float x0 = (float)w->prev_cells[i].x;
            float y0 = (float)w->prev_cells[i].y;
            float x1 = (float)w->curr_cells[i].x;
            float y1 = (float)w->curr_cells[i].y;

            float x = x0 + (x1 - x0) * t;
            float y = y0 + (y1 - y0) * t;

            float world_x = x * w->cell_px;
            float world_y = y * w->cell_px;

            // Detect corner
            bool is_corner = false;
            if (i > 1 && i < count - 1)
            {
                if (seg_dir[i - 1] != seg_dir[i])
                    is_corner = true;
            }

            if (!is_corner)
                continue;

            // Tint for corner
            SDL_Color tint;
            if (wurm_game_is_boosting(game)) {
                tint = boost_flash_color(w->elapsed_time);
            } else {
                SDL_Color base = w->color_wurm;
                float f = (float)i / (float)(count - 1);
                tint = blend_color(base, 1.0f - f * 0.50f);
            }

            // Draw corner UNDER everything else
            worm_draw_corner(
                worm_batch,
                world_x, world_y,
                w->cell_px,
                seg_dir[i - 1],
                seg_dir[i],
                w->worm_anim_frame,
                tint
            );
        }

        // PASS 2 — DRAW EVERYTHING ELSE (head, V12, body, tail)
        for (int i = 0; i < count; i++)
        {
            const float REMOVE_DELAY = 0.10f;

            if (wurm_game_is_in_death_anim(game)) {
                float t_exploded = w->segment_explode_time[i];
                if (t_exploded >= 0.0f &&
                    (w->elapsed_time - t_exploded) >= REMOVE_DELAY)
                    continue;
            }

            // Interpolated position
            float x0 = (float)w->prev_cells[i].x;
            float y0 = (float)w->prev_cells[i].y;
            float x1 = (float)w->curr_cells[i].x;
            float y1 = (float)w->curr_cells[i].y;

            float x = x0 + (x1 - x0) * t;
            float y = y0 + (y1 - y0) * t;

            float world_x = x * w->cell_px;
            float world_y = y * w->cell_px;

            float glow_size   = w->cell_px * 1.6f;
            float glow_offset = (glow_size - w->cell_px) * 0.5f;

            bool is_tail = (i == count - 1);
            bool is_v12  = (i == 1 && count >= 3);

            // Glow
            SDL_Color glow_color = COLOR_PINK;
            if (is_v12) {
                glow_color = (SDL_Color){ 180, 180, 255, 255 };
            }

            batch_add_quad_gl(glow_batch,
                              world_x - glow_offset,
                              world_y - glow_offset,
                              glow_size, glow_size,
                              0,0,1,1,
                              glow_color);

            // Direction
            SegDir sd = seg_dir[i];
            WormDir wdir;
            switch (sd) {
                case SEG_DIR_UP:    wdir = WORM_DIR_UP;    break;
                case SEG_DIR_RIGHT: wdir = WORM_DIR_RIGHT; break;
                case SEG_DIR_DOWN:  wdir = WORM_DIR_DOWN;  break;
                case SEG_DIR_LEFT:  wdir = WORM_DIR_LEFT;  break;
                default:            wdir = WORM_DIR_RIGHT; break;
            }

            // HEAD
            if (i == 0)
            {
                bool panic = wurm_game_is_in_panic(game);
                int  row   = panic ? WORM_ROW_HEAD_PANIC : WORM_ROW_HEAD_IDLE;
                int  col   = WORM_HEAD_BASE_COL[wdir] + w->worm_anim_frame;
                bool head_mirror = (wdir == WORM_DIR_RIGHT);

                // Boost aura
                if (wurm_game_is_boosting(game)) {
                    float pulse     = (sinf(w->elapsed_time * 40.0f) * 0.5f + 0.5f);
                    float aura_size = w->cell_px * (1.4f + pulse * 0.3f);
                    float aura_off  = (aura_size - w->cell_px) * 0.5f;

                    SDL_Color a_color = boost_flash_color(w->elapsed_time);
                    a_color.a = 180;

                    batch_add_quad_gl(glow_batch,
                                      world_x - aura_off,
                                      world_y - aura_off,
                                      aura_size, aura_size,
                                      0,0,1,1,
                                      a_color);
                }

                // Boost sparks
                if (wurm_game_is_boosting(game)) {
                    spawn_boost_spark(w->head_prev_x,
                                      w->head_prev_y,
                                      w->head_prev_dx,
                                      w->head_prev_dy,
                                      w);

                    int sparks = 2 + rng_range(wurm_get_rng(game), 4);
                    for (int s = 0; s < sparks; s++) {
                        spawn_boost_spark(w->head_prev_x,
                                          w->head_prev_y,
                                          w->head_prev_dx,
                                          w->head_prev_dy,
                                          w);
                    }
                }

                float u0, v0, u1, v1;
                worm_get_uv(col, row, &u0, &v0, &u1, &v1);
                if (head_mirror) {
                    float tmp = u0; u0 = u1; u1 = tmp;
                }

                SDL_Color tint = wurm_game_is_boosting(game)
                ? boost_flash_color(w->elapsed_time)
                : w->color_wurm;

                batch_add_quad_gl(worm_batch,
                                  world_x, world_y,
                                  w->cell_px, w->cell_px,
                                  u0, v0, u1, v1,
                                  tint);
                continue;
            }

            // Detect corner (but corners were already drawn in PASS 1)
            bool is_corner = false;
            if (i > 1 && i < count - 1)
            {
                if (seg_dir[i - 1] != seg_dir[i])
                    is_corner = true;
            }

            if (is_corner)
                continue; // already drawn in PASS 1

            // BODY / V12 / TAIL
            int row;
            int col = w->worm_anim_frame;

            if (is_tail)
            {
                row = WORM_ROW_TAIL;

                SegDir tail_sd = seg_dir[count - 2];
                switch (tail_sd) {
                    case SEG_DIR_UP:    wdir = WORM_DIR_UP;    break;
                    case SEG_DIR_RIGHT: wdir = WORM_DIR_RIGHT; break;
                    case SEG_DIR_DOWN:  wdir = WORM_DIR_DOWN;  break;
                    case SEG_DIR_LEFT:  wdir = WORM_DIR_LEFT;  break;
                    default:            wdir = WORM_DIR_RIGHT; break;
                }
            }
            else if (is_v12)
            {
                row = WORM_ROW_BODY_EVEN;
                col = 2 + w->worm_anim_frame;
            }
            else
            {
                row = (i % 2 == 0) ? WORM_ROW_BODY_EVEN : WORM_ROW_BODY_ODD;
            }

            float angle = worm_rotation_deg(wdir);

            float u0, v0, u1, v1;
            worm_get_uv(col, row, &u0, &v0, &u1, &v1);

            SDL_Color tint;
            if (is_v12) {
                tint = (SDL_Color){ 200, 200, 220, 255 };
            }
            else if (wurm_game_is_boosting(game)) {
                tint = boost_flash_color(w->elapsed_time);
            }
            else {
                SDL_Color base = w->color_wurm;
                float f = (float)i / (float)(count - 1);
                tint = blend_color(base, 1.0f - f * 0.50f);
            }

            batch_add_rotated_quad_gl(
                worm_batch,
                world_x, world_y,
                w->cell_px, w->cell_px,
                u0, v0, u1, v1,
                tint,
                angle
            );
        }
    }
}

// 👾 for FRESSER
static void render_besiegt_eyes(const WurmGameWrapper* w,
                              float cx, float cy,
                              WurmDirection dir) {

    float size   = w->cell_px * 0.35f;   // eyeball size
    float pupil  = size * 0.50f;         // pupil size
    float offset = w->cell_px * 0.18f;   // left/right spacing

    SDL_Color white = {255,255,255,255};
    SDL_Color black = {0,0,0,255};

    // Left/right eyeball centers
    float lx = cx - offset;
    float rx = cx + offset;
    float ey = cy;

    // Draw eyeballs
    draw_rect_gl(lx - size*0.5f, ey - size*0.5f, size, size, white);
    draw_rect_gl(rx - size*0.5f, ey - size*0.5f, size, size, white);

    // Pupil offset based on direction
    float px = 0, py = 0;
    switch (dir) {
        case WURM_DIR_UP:    py = -size*0.25f; break;
        case WURM_DIR_DOWN:  py =  size*0.25f; break;
        case WURM_DIR_LEFT:  px = -size*0.25f; break;
        case WURM_DIR_RIGHT: px =  size*0.25f; break;
        default: break;
    }

    // Draw pupils
    draw_rect_gl(lx - pupil*0.5f + px, ey - pupil*0.5f + py, pupil, pupil, black);
    draw_rect_gl(rx - pupil*0.5f + px, ey - pupil*0.5f + py, pupil, pupil, black);
}

static void wurm_render_boss_worm(const WurmGameWrapper* w,
                                   int boss_index,
                                   float t,
                                   SpriteBatchGL* glow_batch,
                                   SpriteBatchGL* worm_batch) {

    WurmGame* game = w->game;
    if (!game)
        return;

    int boss_count = wurm_game_get_boss_count(game);
    if (boss_index < 0 || boss_index >= boss_count)
        return;

    if (!wurm_game_is_boss_alive(game, boss_index) &&
        !wurm_game_is_boss_in_death_anim(game, boss_index))
        return;

    WurmStageType st = wurm_stage_get_type(wurm_game_get_stage(game));

    // 👾 FRESSER: use real BOSS px/py, no interpolation, head only
    if (st == WURM_STAGE_TYPE_FRESSA)
    {
        float gpx = wurm_game_get_boss_px(game, boss_index);
        float gpy = wurm_game_get_boss_py(game, boss_index);

        float scale    = (float)w->cell_px / (float)TILE_SIZE;
        float world_cx = gpx * scale;
        float world_cy = gpy * scale;

        float world_x = world_cx - 0.5f * w->cell_px;
        float world_y = world_cy - 0.5f * w->cell_px;

        WurmDirection gdir = wurm_game_get_boss_direction(game, boss_index);
        WormDir wdir;
        switch (gdir) {
            case WURM_DIR_UP:    wdir = WORM_DIR_UP;    break;
            case WURM_DIR_RIGHT: wdir = WORM_DIR_RIGHT; break;
            case WURM_DIR_DOWN:  wdir = WORM_DIR_DOWN;  break;
            case WURM_DIR_LEFT:  wdir = WORM_DIR_LEFT;  break;
            default:             wdir = WORM_DIR_RIGHT; break;
        }

        // 👀 BEFORE drawing the BOSS sprite:
        if (wurm_game_is_boss_besiegt(game, boss_index))
        {
            render_besiegt_eyes(w, world_cx, world_cy, gdir);
            return;
        }

        bool panic = wurm_game_is_boss_in_panic(game, boss_index);
        int  row   = panic ? WORM_ROW_HEAD_PANIC : WORM_ROW_HEAD_IDLE;

        int  col    = WORM_HEAD_BASE_COL[wdir] + w->boss_anim_frame;
        bool mirror = (wdir == WORM_DIR_RIGHT);

        SDL_Color tint = wurm_game_get_boss_color(game, boss_index);

        // 🟩 Vulnerable recolor 🤮
        if (wurm_game_is_boss_vulnerable(game, boss_index))
        {
            SDL_Color green = (SDL_Color){0,255,0,255};

            if (wurm_game_is_vulnerable_flashing(game))
            {

                float vuln_elapsed = wurm_game_get_vulnerable_elapsed(game);
                float flash = fmodf(vuln_elapsed * 8.0f, 2.0f) < 1.0f ? 1.0f : 0.0f;

                SDL_Color white = (SDL_Color){255,255,255,255};

                tint.r = (Uint8)(green.r * (1.0f - flash) + white.r * flash);
                tint.g = (Uint8)(green.g * (1.0f - flash) + white.g * flash);
                tint.b = (Uint8)(green.b * (1.0f - flash) + white.b * flash);
            }
            else {
                tint = green;
            }
        }

        // Glow
        float glow_size = w->cell_px * 1.6f;
        float glow_x    = world_cx - glow_size * 0.5f;
        float glow_y    = world_cy - glow_size * 0.5f;

        batch_add_quad_gl(glow_batch,
                          glow_x, glow_y,
                          glow_size, glow_size,
                          0,0,1,1,
                          tint);

        // Draw head
        float u0, v0, u1, v1;
        worm_get_uv(col, row, &u0, &v0, &u1, &v1);
        if (mirror) { float tmp = u0; u0 = u1; u1 = tmp; }

        batch_add_quad_gl(worm_batch,
                          world_x, world_y,
                          w->cell_px, w->cell_px,
                          u0, v0, u1, v1,
                          tint);
        return;
    }

    // 🐍 NON-FRESSA
    int count = w->boss_curr_count[boss_index];
    if (count <= 0)
        return;

    int prev_count = w->boss_prev_count[boss_index];
    bool exploding = wurm_game_is_boss_in_death_anim(game, boss_index);

    SegDir seg_dir[MAX_WURM_CELLS];

    // Compute segment directions
    for (int i = 0; i < count; ++i) {
        int x_curr = w->boss_curr_cells[boss_index][i].x;
        int y_curr = w->boss_curr_cells[boss_index][i].y;

        int x_next = (i + 1 < count) ? w->boss_curr_cells[boss_index][i + 1].x : x_curr;
        int y_next = (i + 1 < count) ? w->boss_curr_cells[boss_index][i + 1].y : y_curr;

        seg_dir[i] = vec_to_seg_dir(x_curr - x_next, y_curr - y_next);
    }

    SDL_Color boss_color = wurm_game_get_boss_color(game, boss_index);

    // PASS 1 — DRAW CORNERS ONLY (underlay)
    for (int i = 0; i < count; ++i)
    {
        const float REMOVE_DELAY = 0.10f;

        if (exploding) {
            float t_exploded = w->boss_segment_explode_time[boss_index][i];
            if (t_exploded >= 0.0f &&
                (w->elapsed_time - t_exploded) >= REMOVE_DELAY)
                continue;
        }

        // Interpolated position (boss uses smoothstep)
        float x0, y0, x1, y1;

        if (i < prev_count) {
            x0 = (float)w->boss_prev_cells[boss_index][i].x;
            y0 = (float)w->boss_prev_cells[boss_index][i].y;
        } else {
            x0 = (float)w->boss_curr_cells[boss_index][i].x;
            y0 = (float)w->boss_curr_cells[boss_index][i].y;
        }

        x1 = (float)w->boss_curr_cells[boss_index][i].x;
        y1 = (float)w->boss_curr_cells[boss_index][i].y;

        float s = t * t * (3.0f - 2.0f * t);

        float x = x0 + (x1 - x0) * s;
        float y = y0 + (y1 - y0) * s;

        float world_x = x * w->cell_px;
        float world_y = y * w->cell_px;

        // Detect corner
        bool is_tail = (i == count - 1);
        bool is_corner = false;

        if (!is_tail && i > 1 && i < count - 1)
        {
            if (seg_dir[i - 1] != seg_dir[i])
                is_corner = true;
        }

        if (!is_corner)
            continue;

        // Tint for corner
        SDL_Color tint = blend_color(
            boss_color,
            (count > 1)
                ? 1.0f - (float)i / (float)(count - 1) * 0.25f
                : 1.0f
        );

        // Draw corner UNDER everything else
        worm_draw_corner(
            worm_batch,
            world_x, world_y,
            w->cell_px,
            seg_dir[i - 1],
            seg_dir[i],
            w->boss_anim_frame,
            tint
        );
    }

    // PASS 2 — DRAW EVERYTHING ELSE (head, body, tail)
    for (int i = 0; i < count; ++i)
    {
        const float REMOVE_DELAY = 0.10f;

        if (exploding) {
            float t_exploded = w->boss_segment_explode_time[boss_index][i];
            if (t_exploded >= 0.0f &&
                (w->elapsed_time - t_exploded) >= REMOVE_DELAY)
                continue;
        }

        // Interpolated position
        float x0, y0, x1, y1;

        if (i < prev_count) {
            x0 = (float)w->boss_prev_cells[boss_index][i].x;
            y0 = (float)w->boss_prev_cells[boss_index][i].y;
        } else {
            x0 = (float)w->boss_curr_cells[boss_index][i].x;
            y0 = (float)w->boss_curr_cells[boss_index][i].y;
        }

        x1 = (float)w->boss_curr_cells[boss_index][i].x;
        y1 = (float)w->boss_curr_cells[boss_index][i].y;

        float s = t * t * (3.0f - 2.0f * t);

        float x = x0 + (x1 - x0) * s;
        float y = y0 + (y1 - y0) * s;

        float world_x = x * w->cell_px;
        float world_y = y * w->cell_px;

        // Glow
        float glow_size   = w->cell_px * 1.6f;
        float glow_offset = (glow_size - w->cell_px) * 0.5f;

        batch_add_quad_gl(glow_batch,
                          world_x - glow_offset,
                          world_y - glow_offset,
                          glow_size, glow_size,
                          0,0,1,1,
                          boss_color);

        // Direction
        SegDir sd = seg_dir[i];
        WormDir wdir;
        switch (sd) {
            case SEG_DIR_UP:    wdir = WORM_DIR_UP;    break;
            case SEG_DIR_RIGHT: wdir = WORM_DIR_RIGHT; break;
            case SEG_DIR_DOWN:  wdir = WORM_DIR_DOWN;  break;
            case SEG_DIR_LEFT:  wdir = WORM_DIR_LEFT;  break;
            default:            wdir = WORM_DIR_RIGHT; break;
        }

        int row;
        int col = w->boss_anim_frame;
        bool mirror = false;

        // HEAD
        if (i == 0)
        {
            bool panic = wurm_game_is_boss_in_panic(game, boss_index);
            row = panic ? WORM_ROW_HEAD_PANIC : WORM_ROW_HEAD_IDLE;

            col = WORM_HEAD_BASE_COL[wdir] + w->boss_anim_frame;
            mirror = (wdir == WORM_DIR_RIGHT);

            float u0, v0, u1, v1;
            worm_get_uv(col, row, &u0, &v0, &u1, &v1);
            if (mirror) { float tmp = u0; u0 = u1; u1 = tmp; }

            SDL_Color tint = boss_color;

            batch_add_quad_gl(worm_batch,
                              world_x, world_y,
                              w->cell_px, w->cell_px,
                              u0, v0, u1, v1,
                              tint);
            continue;
        }

        bool is_tail = (i == count - 1);

        // Corner detection (but corners already drawn in PASS 1)
        bool is_corner = false;
        if (!is_tail && i > 1 && i < count - 1)
        {
            if (seg_dir[i - 1] != seg_dir[i])
                is_corner = true;
        }

        if (is_corner)
            continue; // already drawn in PASS 1

        // BODY / TAIL
        if (is_tail)
        {
            row = WORM_ROW_TAIL;

            SegDir tail_sd = seg_dir[count - 2];
            switch (tail_sd) {
                case SEG_DIR_UP:    wdir = WORM_DIR_UP;    break;
                case SEG_DIR_RIGHT: wdir = WORM_DIR_RIGHT; break;
                case SEG_DIR_DOWN:  wdir = WORM_DIR_DOWN;  break;
                case SEG_DIR_LEFT:  wdir = WORM_DIR_LEFT;  break;
                default:            wdir = WORM_DIR_RIGHT; break;
            }
        }
        else
        {
            row = (i % 2 == 0) ? WORM_ROW_BODY_EVEN : WORM_ROW_BODY_ODD;
        }

        float angle = worm_rotation_deg(wdir);

        float u0, v0, u1, v1;
        worm_get_uv(col, row, &u0, &v0, &u1, &v1);

        SDL_Color tint = blend_color(
            boss_color,
            (count > 1)
                ? 1.0f - (float)i / (float)(count - 1) * 0.25f
                : 1.0f
        );

        batch_add_rotated_quad_gl(
            worm_batch,
            world_x, world_y,
            w->cell_px, w->cell_px,
            u0, v0, u1, v1,
            tint,
            angle
        );
    }
}

static void wurm_render_food(const WurmGameWrapper* w,
                              int gx0, int gy0, int gx1, int gy1) {

    WurmGame* game  = w->game;
    WurmStage stage = wurm_game_get_stage(game);
    WurmStageType type = wurm_stage_get_type(stage);

    // Global batches
    SpriteBatchGL* food_batch = &wurm_food_batch_gl;
    SpriteBatchGL* glow_batch = &wurm_glow_batch_gl;   // <-- main glow batch

    // 🏍️ KRIEG POWERUP
    if (type == WURM_STAGE_TYPE_KRIEG) {
        const KriegPowerup* p = wurm_game_get_krieg_powerup(game);

        if (p->active &&
            p->x >= gx0 && p->x <= gx1 &&
            p->y >= gy0 && p->y <= gy1)
        {
            float base = w->cell_px;

            float sz = base * 1.3f;
            float px = p->x * base + (base - sz) * 0.5f;
            float py = p->y * base + (base - sz) * 0.5f;

            Food symbol = (p->type == 0) ? SYM_BATTERY : SYM_FUELCAN;

            draw_food_gl_scaled_batched(food_batch, px, py, sz, sz, symbol);
        }
    }

    // FIELD + BOSS FOOD
    if (type == WURM_STAGE_TYPE_FIELD || type == WURM_STAGE_TYPE_BOSS)
    {
        int count = wurm_game_get_stage00_food_count(game);

        for (int i = 0; i < count; ++i)
        {
            WurmCell cell;
            Food ftype;
            bool poisoned;

            if (!wurm_game_get_stage00_food(game, i, &cell, &ftype, &poisoned))
                continue;

            if (cell.x < gx0 || cell.x > gx1 || cell.y < gy0 || cell.y > gy1)
                continue;

            if (poisoned)
            {
                float pulse_speed = 2.0f;
                float t_pulse     = w->elapsed_time * pulse_speed;

                float tri = fabsf(fmodf(t_pulse, 2.0f) - 1.0f);
                float alpha_factor = 0.4f + tri * 0.6f;

                float sz = w->cell_px * 1.4f;
                float px = cell.x * w->cell_px - (sz - w->cell_px) * 0.5f;
                float py = cell.y * w->cell_px - (sz - w->cell_px) * 0.5f;

                SDL_Color glow_color = {0, 255, 0, (Uint8)(192 * alpha_factor)};

                // Add glow quad to the main glow batch
                batch_add_quad_gl(glow_batch,
                                  px, py, sz, sz,
                                  0,0,1,1,
                                  glow_color);

                if (alpha_factor > 0.3f)
                    draw_food_gl_batched(food_batch, w, cell.x, cell.y, ftype);
            }
            else
            {
                float breathe = 1.0f + 0.05f * sinf(w->elapsed_time * 3.0f);
                float base = w->cell_px;

                float sz = base * breathe;
                float px = cell.x * base + (base - sz) * 0.5f;
                float py = cell.y * base + (base - sz) * 0.5f;

                draw_food_gl_scaled_batched(food_batch, px, py, sz, sz, ftype);
            }
        }
    }
    // MAZE FOOD
    else if (type == WURM_STAGE_TYPE_MAZE)
    {
        for (int y = gy0; y <= gy1; ++y)
        {
            for (int x = gx0; x <= gx1; ++x)
            {
                int f = wurm_game_get_food_at(game, x, y);
                if (f < 0) continue;

                float phase = (float)((x * 31 + y * 17) % 100) * 0.1f;
                float breathe = 1.0f + 0.03f * sinf(w->elapsed_time * 2.5f + phase);
                float base = w->cell_px;

                float sz = base * breathe;
                float px = x * base + (base - sz) * 0.5f;
                float py = y * base + (base - sz) * 0.5f;

                draw_food_gl_scaled_batched(food_batch, px, py, sz, sz, (Food)f);
            }
        }
    }
    // FRESSER FOOD
    else if (type == WURM_STAGE_TYPE_FRESSA)
    {
        float base = w->cell_px;

        for (int y = gy0; y <= gy1; ++y)
        {
            for (int x = gx0; x <= gx1; ++x)
            {
                WurmTerrain t = wurm_game_get_terrain(game, x, y);

                if (t == FRESS_SPRIT)
                {
                    float sz = base * 0.90f;
                    float px = x * base + (base - sz) * 0.5f;
                    float py = y * base + (base - sz) * 0.5f;

                    draw_food_gl_scaled_batched(food_batch, px, py, sz, sz, SYM_FUELCAN);
                }

                else if (t == FRESS_AKKUMULATOR)
                {
                    float breathe = 1.0f + 0.12f * sinf(w->elapsed_time * 4.0f);

                    //float base = w->cell_px; //BUG shaowing
                    float sz = base * 1.10f * breathe;

                    float px = x * base + (base - sz) * 0.5f;
                    float py = y * base + (base - sz) * 0.5f;

                    // Power glow
                    float pulse = fabsf(fmodf(w->elapsed_time * 2.0f, 2.0f) - 1.0f);
                    float alpha = 128 + pulse * 127;

                    SDL_Color glow_color = {255, 255, 255, (Uint8)alpha};

                    batch_add_quad_gl(glow_batch,
                                      px - base * 0.1f,
                                      py - base * 0.1f,
                                      sz + base * 0.2f,
                                      sz + base * 0.2f,
                                      0,0,1,1,
                                      glow_color);


                    draw_food_gl_scaled_batched(food_batch, px, py, sz, sz, SYM_BATTERY);
                }
            }
        }

        if (wurm_game_is_fruit_active(game))
        {
            float sz = base * 1.0f;

            float px = wurm_game_get_fruit_x(game) * base + (base - sz) * 0.5f;
            float py = wurm_game_get_fruit_y(game) * base + (base - sz) * 0.5f;

            draw_food_gl_scaled_batched(food_batch, px, py, sz, sz,
                                        wurm_game_get_fruit_type(game));
        }
    }

    // FLUSH FOOD BATCH
    if (food_batch->batch.vertex_count > 0)
    {
        float time_s = g_frame_time.ticks * 0.001f;

        GLuint prog = g_programs[SHADER_FOOD];
        glUseProgram(prog);

        glUniform3f(glGetUniformLocation(prog, "u_key_color"),
                    0.85f, 0.85f, 0.85f);
        glUniform1f(glGetUniformLocation(prog, "u_key_threshold"),
                    0.30f);

        batch_flush_gl(food_batch,
                       prog,
                       w->cam_x, w->cam_y,
                       time_s,
                       g_off.width, g_off.height);
    }
    // glow_batch is flushed once in wurm_render_gl() with SHADER_WURM_GLOW
}

static void wurm_render_hud(const WurmGameWrapper* w) {

    WurmGame* game  = w->game;
    WurmStage stage = wurm_game_get_stage(game);
    WurmStageType type = wurm_stage_get_type(stage);

    float time_s = g_frame_time.ticks * 0.001f;

    // Use global HUD batch
    SpriteBatchGL* hud_batch = &wurm_hud_batch_gl;

    // SCORE
    char buf[64];
    snprintf(buf, sizeof(buf), "CALORIES %d", wurm_game_get_score(game));
    draw_text_gl(buf, 0, 4, COLOR_RED);

    // MAZE: FOOD LEFT
    if (type == WURM_STAGE_TYPE_MAZE) {
        int remaining = wurm_game_get_remaining_food(game);
        char fbuf[64];
        snprintf(fbuf, sizeof(fbuf), "FOOD LEFT %d", remaining);
        draw_text_gl(fbuf, 115, 4, COLOR_DRAWGRAY);
    }

    // STAGE00 — LOOPING BAR (8 tiers)
    if (stage == WURM_STAGE_00)
    {
        int score = wurm_game_get_score(game);

        int wrapped = score % STAGE00_VICTORY_SCORE;
        int tier    = score / STAGE00_VICTORY_SCORE;

        float ratio = (float)wrapped / (float)STAGE00_VICTORY_SCORE;

        const int total_slots = 16;
        int filled = (int)(ratio * total_slots);
        if (filled > total_slots) filled = total_slots;

        SDL_Color col;
        switch (tier % 8) {
            case 0: col = (SDL_Color){255, 255,   0, 128}; break;
            case 1: col = (SDL_Color){  0, 255,   0, 128}; break;
            case 2: col = (SDL_Color){255,   0,   0, 128}; break;
            case 3: col = (SDL_Color){  0, 128, 255, 128}; break;
            case 4: col = (SDL_Color){255,   0, 255, 128}; break;
            case 5: col = (SDL_Color){  0, 255, 255, 128}; break;
            case 6: col = (SDL_Color){255, 128,   0, 128}; break;
            case 7: col = (SDL_Color){255, 255, 255, 128}; break;
        }

        char bar_player[64];
        for (int i = 0; i < total_slots; i++)
            bar_player[i] = (i < filled) ? '#' : '-';
        bar_player[total_slots] = '\0';

        char buf_player[128];
        wrap_brackets(buf_player, sizeof(buf_player), bar_player);

        draw_text_gl(buf_player, 102, 4, col);
    }

    // BOSS STAGES
    else if (type == WURM_STAGE_TYPE_BOSS)
    {
        int max_score = wurm_game_get_boss_target_score(game);
        if (max_score <= 0) max_score = 1;

        int score = wurm_game_get_score(game);
        if (score < 0) score = 0;
        if (score > max_score) score = max_score;

        float ratio = (float)score / (float)max_score;

        const int total_slots = 20;
        int filled = (int)(ratio * total_slots);
        if (filled > total_slots) filled = total_slots;

        char bar_player[64];
        for (int i = 0; i < total_slots; i++)
            bar_player[i] = (i < filled) ? '#' : '-';
        bar_player[total_slots] = '\0';

        char buf_player[128];
        wrap_brackets(buf_player, sizeof(buf_player), bar_player);

        SDL_Color player_col = (SDL_Color){255, 255, 0, 128};
        draw_text_gl(buf_player, 102, 4, player_col);

        // MULTI‑BOSS BARS
        int boss_count = wurm_game_get_boss_count(game);

        for (int b = 0; b < boss_count; ++b) {

            if (!wurm_game_is_boss_alive(game, b) &&
                !wurm_game_is_boss_in_death_anim(game, b))
                continue;

            int boss_max = wurm_game_get_boss_target_score(game);
            if (boss_max <= 0) boss_max = 1;

            int boss_score = wurm_game_get_boss_score(game, b);
            if (boss_score < 0) boss_score = 0;
            if (boss_score > boss_max) boss_score = boss_max;

            float boss_ratio = (float)boss_score / (float)boss_max;

            int boss_filled = (int)(boss_ratio * total_slots);
            if (boss_filled > total_slots) boss_filled = total_slots;

            char bar_boss[64];
            for (int i = 0; i < total_slots; i++)
                bar_boss[i] = (i < boss_filled) ? '+' : ' ';
            bar_boss[total_slots] = '\0';

            char buf_boss[128];
            wrap_brackets(buf_boss, sizeof(buf_boss), bar_boss);

            SDL_Color boss_col = wurm_game_get_boss_color(game, b);

            int y_offset = 4 + (b + 1) * 12;
            draw_text_gl(buf_boss, 102, y_offset, boss_col);
        }
    }

    // TIME
    char tbuf[64];
    snprintf(tbuf, sizeof(tbuf), "TIME %.1f", (double)w->elapsed_time);
    draw_text_gl(tbuf, g_off.width - 78, 4, COLOR_BLUE);

    // STAGE00 COUNTDOWN
    if (stage == WURM_STAGE_00) {
        char cbuf[64];
        float cd = wurm_game_get_stage00_timer(game);

        SDL_Color cd_col;
        if (cd <= 30.0f)
            cd_col = (SDL_Color){255, 0, 0, 255};
        else if (cd <= 60.0f)
            cd_col = (SDL_Color){255, 255, 0, 255};
        else
            cd_col = (SDL_Color){0, 255, 0, 255};

        if (cd < 10.0f) {
            float t = g_frame_time.ticks * 0.01f;
            float pulse = (sinf(t * 3.0f) * 0.5f) + 0.5f;

            Uint8 r = (Uint8)(128 + 127 * pulse);
            cd_col = (SDL_Color){r, 0, 0, 255};
        }

        snprintf(cbuf, sizeof(cbuf), "CD %.1f", (double)cd);
        draw_text_gl(cbuf, g_off.width - 140, 4, cd_col);
    }

    // AI MODE
    bool show_ai =
    (w->ai_mode != WURM_AI_OFF) ||
    (w->ai_display_timer > 0.0f);

    if (show_ai)
    {
        const char* ai_name = NULL;

        if (w->ai_mode != WURM_AI_OFF)
        {
            if (type == WURM_STAGE_TYPE_FRESSA)
                ai_name = "Fresser AI Agent";
            else if (type == WURM_STAGE_TYPE_KRIEG)
                ai_name = "Krieg AI Agent";
        }

        if (!ai_name)
        {
            switch (w->ai_mode)
            {
                case WURM_AI_GREEDY:       ai_name = "AI: Greedy Algorithm"; break;
                case WURM_AI_PATH:         ai_name = "AI: Hamiltonian Path"; break;
                case WURM_AI_RESTORATION:  ai_name = "AI: Hamiltonian Cycle Restoration"; break;
                case WURM_AI_NEAT:         ai_name = "AI: NEAT"; break;
                default:                   ai_name = "AI: OFF"; break;
            }
        }

        draw_text_gl(ai_name, 2, 25, COLOR_BLUE);
    }

    if (w->ai_error_timer > 0.0f)
        draw_text_gl(w->ai_error_msg, 2, 40, COLOR_RED);

    if (wurm_game_is_training(game))
        draw_text_gl("Training NEAT... (F5/ESC to cancel)", 2, 40, COLOR_YELLOW);

    // FRESSER LIVES (HUD ICONS)
    if (type == WURM_STAGE_TYPE_FRESSA)
    {
        int lives = wurm_game_get_fress_lives(game);

        float sz = 20.0f;
        float px = 10.0f;
        float py = g_off.height - sz - 10.0f;

        for (int i = 0; i < lives; i++)
        {
            float x = px + i * (sz + 6.0f);
            float y = py;

            draw_food_gl_scaled_batched(hud_batch, x, y, sz, sz, SYM_BATTERY);
        }
    }

    // FLUSH HUD BATCH
    if (hud_batch->batch.vertex_count > 0)
    {
        GLuint prog = g_programs[SHADER_FOOD];
        glUseProgram(prog);

        glUniform3f(glGetUniformLocation(prog, "u_key_color"),
                    0.85f, 0.85f, 0.85f);
        glUniform1f(glGetUniformLocation(prog, "u_key_threshold"),
                    0.30f);

        batch_flush_gl(hud_batch,
                       prog,
                       0.0f, 0.0f,
                       time_s,
                       g_off.width, g_off.height);
    }
}

//  ☀️ SHADER_LAZER & ⚡ SHADER_LIGHTNING
static void wurm_render_beams(WurmGameWrapper* w) {
    float now = g_frame_time.ticks * 0.001f;

    // LIGHTNING
    if (w->lightning.active) {
        float age = now - w->lightning.start_time;

        if (age > w->lightning.duration) {

            w->lightning.active = false;

        } else {
            render_lightning(w->lightning.start,
                             w->lightning.end,
                             w->lightning.thickness,
                             w->lightning.color);
        }
    }

    // LAZER
    if (w->lazer.active) {
        float age = now - w->lazer.start_time;

        if (age > w->lazer.duration) {

            w->lazer.active = false;

        } else {
            render_lazer(w->lazer.start,
                         w->lazer.end,
                         w->lazer.thickness,
                         w->lazer.color);
        }
    }
}

static void wurm_render_gl(WurmGameWrapper* w) {
    if (!w || !w->game) return;

    WurmGame* game = w->game;

    float t_player = 0.0f;
    if (w->step_time > 0.0f)
        t_player = fminf(w->step_accum / w->step_time, 1.0f);

    float time_s = g_frame_time.ticks * 0.001f;

    float view_x0 = -w->cam_x;
    float view_y0 = -w->cam_y;
    float view_x1 = view_x0 + WINDOW_WIDTH;
    float view_y1 = view_y0 + WINDOW_HEIGHT;

    int gx0 = (int)floorf(view_x0 / w->cell_px);
    int gy0 = (int)floorf(view_y0 / w->cell_px);
    int gx1 = (int)ceilf (view_x1 / w->cell_px);
    int gy1 = (int)ceilf (view_y1 / w->cell_px);

    if (gx0 < 0) gx0 = 0;
    if (gy0 < 0) gy0 = 0;
    if (gx1 > w->grid_w - 1) gx1 = w->grid_w - 1;
    if (gy1 > w->grid_h - 1) gy1 = w->grid_h - 1;

    WurmStage stage = wurm_game_get_stage(game);
    WurmStageType type = wurm_stage_get_type(stage);

    // TERRAIN BATCH
    SpriteBatchGL* terrain_batch = &wurm_terrain_batch_gl;

    for (int y = gy0; y <= gy1; ++y) {
        for (int x = gx0; x <= gx1; ++x) {
            if (wurm_game_get_terrain(game, x, y) != IMPASSABLE)
                wurm_draw_floor(w, x, y, terrain_batch);
        }
    }

    // DRAW PANIC FLASH (full-screen)
    if (wurm_game_is_in_panic(game)) {
        float pt = wurm_game_get_panic_timer(game);
        float pulse = (sinf(pt * 20.0f) * 0.5f + 0.5f);
        Uint8 alpha = (Uint8)(pulse * 90);

        SDL_Color flash = {255, 0, 0, alpha};

        SpriteBatchGL* flash_batch = &wurm_flash_batch_gl;

        batch_add_quad_gl(flash_batch,
                          0, 0,
                          g_off.width, g_off.height,
                          0,0,1,1,
                          flash);

        if (flash_batch->batch.vertex_count > 0) {
            batch_flush_gl(flash_batch,
                           g_programs[SHADER_BASIC],
                           0.0f, 0.0f,
                           time_s,
                           g_off.width, g_off.height);
        }
    }

    // Walls / border
    if (type == WURM_STAGE_TYPE_MAZE) {
        int wall_variant = w->terrain_wall_variant;

        for (int y = gy0; y <= gy1; ++y) {
            for (int x = gx0; x <= gx1; ++x) {
                if (wurm_game_get_terrain(game, x, y) == IMPASSABLE) {
                    wurm_draw_wall(w, x, y, wall_variant, terrain_batch);
                }
            }
        }
    }
    else if (type == WURM_STAGE_TYPE_KRIEG) {
        int wall_variant = wurm_stage_wall_variant(WURM_STAGE_01);

        for (int y = gy0; y <= gy1; ++y) {
            for (int x = gx0; x <= gx1; ++x) {
                WurmTerrain t = wurm_game_get_terrain(game, x, y);

                if (t == KRIEG_WALL || t == KRIEG_CORNER_WALL) {
                    wurm_draw_wall(w, x, y, wall_variant, terrain_batch);
                }
            }
        }
    }
    else if (type == WURM_STAGE_TYPE_FRESSA) {
        int wall_variant = wurm_stage_wall_variant(WURM_STAGE_03);

        for (int y = gy0; y <= gy1; ++y) {
            for (int x = gx0; x <= gx1; ++x) {
                WurmTerrain t = wurm_game_get_terrain(game, x, y);

                if (t == FRESS_WALL || t == FRESS_FEIND_GATE)
                    wurm_draw_wall(w, x, y, wall_variant, terrain_batch);
            }
        }
    }
    else {
        wurm_draw_border(w);
    }

    // ⭐ Mouse tile marker
    SpriteBatchGL* marker_batch = &wurm_marker_batch_gl;

    if (w->mouse_tile_valid) {
        SDL_Color marker = {255, 255, 0, 32};

        float px = w->mouse_tile_x * w->cell_px;
        float py = w->mouse_tile_y * w->cell_px;

        batch_add_quad_gl(marker_batch,
                          px, py,
                          w->cell_px, w->cell_px,
                          0,0,1,1,
                          marker);
    }

    if (marker_batch->batch.vertex_count > 0) {
        batch_flush_gl(marker_batch,
                       g_programs[SHADER_BASIC],
                       w->cam_x, w->cam_y,
                       time_s,
                       g_off.width, g_off.height);
    }

    // Flush terrain
    if (terrain_batch->batch.vertex_count > 0) {
        batch_flush_gl(terrain_batch,
                       g_programs[SHADER_BASIC],
                       w->cam_x, w->cam_y,
                       time_s,
                       g_off.width, g_off.height);
    }

    // GLOW / WORM / PARTICLES
    SpriteBatchGL* glow_batch     = &wurm_glow_batch_gl;
    SpriteBatchGL* worm_batch     = &wurm_worm_batch_gl;
    SpriteBatchGL* particle_batch = &wurm_particle_batch_gl;

    // PLAYER
    wurm_render_player_worm(w, t_player, glow_batch, worm_batch);

    // FOOD
    wurm_render_food(w, gx0, gy0, gx1, gy1);

    // BOSSES
    if (type == WURM_STAGE_TYPE_BOSS ||
        type == WURM_STAGE_TYPE_KRIEG  ||
        type == WURM_STAGE_TYPE_FRESSA)
    {
        int boss_count = wurm_game_get_boss_count(game);

        for (int b = 0; b < boss_count; ++b) {

            if (!wurm_game_is_boss_alive(game, b) &&
                !wurm_game_is_boss_in_death_anim(game, b))
                continue;

            float t_boss = 0.0f;
            float boss_step_time = wurm_game_get_boss_step_time(game, b);
            if (boss_step_time > 0.0f)
                t_boss = fminf(w->boss_step_accum[b] / boss_step_time, 1.0f);

            wurm_render_boss_worm(w, b, t_boss, glow_batch, worm_batch);
        }
    }

    // Particles (world-space)
    render_particles_world(w, particle_batch);

    // FLUSH GLOW
    if (glow_batch->batch.vertex_count > 0) {
        GLuint glowProg = g_programs[SHADER_WURM_GLOW];
        glUseProgram(glowProg);
        glUniform1f(glGetUniformLocation(glowProg, "u_glow_strength"), 0.6f);
        glUniform1f(glGetUniformLocation(glowProg, "u_glow_radius"),   1.2f);

        batch_flush_gl(glow_batch,
                       glowProg,
                       w->cam_x, w->cam_y,
                       time_s,
                       g_off.width, g_off.height);
    }

    // FLUSH PARTICLES
    if (particle_batch->batch.vertex_count > 0) {
        batch_flush_gl(particle_batch,
                       g_programs[SHADER_BASIC],
                       w->cam_x, w->cam_y,
                       time_s,
                       g_off.width, g_off.height);
    }

    // FLUSH WORM SPRITES
    if (worm_batch->batch.vertex_count > 0) {
        batch_flush_gl(worm_batch,
                       g_programs[SHADER_BASIC],
                       w->cam_x, w->cam_y,
                       time_s,
                       g_off.width, g_off.height);
    }

    // ☀️ Lazer or ⚡ Lightning beam between heads & HUD
    wurm_render_beams(w);
    wurm_render_hud(w);
}

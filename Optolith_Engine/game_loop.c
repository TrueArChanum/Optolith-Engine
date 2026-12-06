
//  game_loop.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "MainGameState.h"
#include "game_loop.h"
#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "fade_system.h"
#include "log.h"
#include "ai.h"
#include "chunk.h"
#include "memguard.h"
#include "minimap.h"
#include "music.h"
#include "portrait.h"
#include "render.h"
#include "input.h"
#include "gold_system.h"
#include "projectile.h"
#include "SDL.h"
#include "rules.h"
#include "boulder.h"
#include "day_night.h"
#include "boss.h"
#include "monster_spawner.h"
#include "chunk_manager.h"
#include "OpenGL_shaders.h"
#include "sprite_draw.h"
#include "camera.h"
#include "GameOverState.h"
#include "house.h"
#include "stairs.h"
#include "terrain_render.h"
#include "tile.h"
#include "OpenGL_offscreen.h"
#include "frame_time.h"   // ✅ centralized frame timer header

#define SCREEN_TILE_WIDTH  (WINDOW_WIDTH / TILE_SIZE)
#define SCREEN_TILE_HEIGHT (WINDOW_HEIGHT / TILE_SIZE)

extern TileTemplate console_upper_open_template;
extern TileTemplate console_upper_closed_template;

//TODO remove globals...
static uint32_t last_frame_change = 0;
static int current_idle_frame = 0;

static void update_footsteps(GameState* state, Unit* u) {
    if (!u) return;
    if (is_poisoned_ptr(u)) return;

    if (!u->movement || is_poisoned_ptr(u->movement)) return;
    Movement* m = u->movement;
    if (is_poisoned_ptr(m)) return;

    if (m->move_frames <= 0) return;

    if (m->state != MOVE_MOVING) {
        m->footstep_timer = 0;
        return;
    }

    // 🌍 Determine terrain under the unit
    Tile* tile = get_tile(
        m->render_x / TILE_SIZE,
        m->render_y / TILE_SIZE
    );

    TerrainType terrain = tile ? tile->terrain_type : TERRAIN_GRASS;

    // 🧜 Special case: aquatic unit crawling on land
    MovementMode effective_mode = m->mode;

    if (m->mode == MOVE_MODE_AQUATIC && terrain != TERRAIN_WATER) {
        // Crawling on land → use ground footsteps
        effective_mode = MOVE_MODE_DEFAULT;
    }

    // 🎧 Select sound + timing based on effective mode
    const char* sound = NULL;
    int interval = 0;
    Uint32 cooldown_ms = 0;

    switch (effective_mode) {

        case MOVE_MODE_DEFAULT:   // 🐾 Ground footsteps
            sound = "footsteps";
            interval = MAX(6, m->move_frames / 2);
            break;

        case MOVE_MODE_FLYING:    // 🪽 Wing flaps
            sound = "wing_flap";
            cooldown_ms = 1000;
            break;

        case MOVE_MODE_AQUATIC:   // 🌊 Swim strokes (only in water)
            sound = "water_swim";
            cooldown_ms = 1000;
            break;

        default:
            return;
    }

    if (!sound) return;

    Uint32 now = g_frame_time.ticks;

    // 🐾 Ground uses frame-based timing
    if (effective_mode == MOVE_MODE_DEFAULT) {
        m->footstep_timer++;
        if (m->footstep_timer < interval)
            return;
        m->footstep_timer = 0;
    }
    // 🪽🌊 Flying/Aquatic use cooldown
    else {
        if (now - m->last_movement_sound_time < cooldown_ms)
            return;
        m->last_movement_sound_time = now;
    }

    int wx = m->render_x;
    int wy = m->render_y;

    play_sound_near_player(state, wx, wy, sound);
}

static void for_each_unit(GameState* g, void (*fn)(GameState*, Unit*)) {
    fn(g, &g->player_unit);

    for (int i = 0; i < MAX_ENEMIES; i++)
        if (g->enemy_units[i].movement)
            fn(g, &g->enemy_units[i]);

    for (int i = 0; i < MAX_INTERACTABLES; i++)
        if (g->interactables[i].active)
            fn(g, &g->interactables[i].unit);

    for (int i = 0; i < g->boss_count; i++)
        if (g->bosses[i].active)
            fn(g, &g->bosses[i].unit);
}

static void check_victory_trigger(GameState* game) {
    if (!game->pending_victory)
        return;

    game->pending_victory = false;
    game->kraken_defeated = true;
    game->game_victory = true;
    game->game_over = true;

    log_message("Victory! Kraken has been slain.");
}

static bool update_game_over_state(GameState* game, GameStateManager* manager) {

   if (!game->game_over) return false;
   // 🛑 Skip update if GameOverState is already active
   if (game->game_over_state_pushed) return true;

    // Trigger victory or defeat audio once
    if (game->game_victory && !game->victory_audio_triggered) {
        deactivate_music_system();
        game->music.music_active = false;
        play_sound("victory_1");
        play_sound("victory_2");
        game->victory_audio_triggered = true;
    }
    else if (!game->game_victory && !game->defeat_audio_triggered) {
        deactivate_music_system();
        game->music.music_active = false;
        play_sound("defeat_1");
        play_sound("defeat_2");
        game->defeat_audio_triggered = true;
    }

    // Push game-over state once
    if (!game->game_over_state_pushed) {
        game->game_over_state_pushed = true;
        GameStateInterface* st = create_game_over_state(game->game_victory, game);
        st->finished = true;
        push_state(manager, st);
    }

    return true; // signal that update loop should stop
}

static void update_houses_and_caves(GameState* game, Uint32 now) {
    // 🏠
    static Uint32 last_house_update_time = 0;

    if (now - last_house_update_time < 125)
        return;

    int tile_x = game->player ? game->player->position.x / TILE_SIZE : 0;
    int tile_y = game->player ? game->player->position.y / TILE_SIZE : 0;

    if (game->village_house)
        house_update(game->village_house, game, tile_x, tile_y);

    if (game->basement_house)
        house_update(game->basement_house, game, tile_x, tile_y);

    if (game->cave)
        house_update(game->cave, game, tile_x, tile_y);

    if (game->is_in_cave &&
        game->current_cave_level >= 1 &&
        game->current_cave_level < MAX_CAVE_LEVELS &&
        game->cave_levels[game->current_cave_level]) {

        house_update(game->cave_levels[game->current_cave_level],
                     game, tile_x, tile_y);
        }

        last_house_update_time = now;
}

void game_handle_event(GameState* game, SDL_Event* event, GameStateManager* manager) {
    if (event->type == SDL_QUIT) {
        game->running = false;

        // ✅ Ensure GameStateManager exits cleanly
        GameStateInterface* current = current_state(manager);
        if (current) current->finished = true;
        return;
    }

    if (game->game_over) {
        if (event->type == SDL_KEYDOWN && event->key.keysym.sym == SDLK_ESCAPE) {
            game->running = false;
            game->return_to_menu = true;

            GameStateInterface* current = current_state(manager);
            if (current) current->finished = true;
        }
        return;
    }

    process_event(game, event, manager);

    if (game->menu_state == MENU_MAIN &&
        game->main_menu.active &&
        event->type == SDL_KEYDOWN) {
        //handle_main_menu_input(game, event->key.keysym.sym);
        handle_main_menu_input(game, event->key.keysym.sym, manager);
        }
}

void game_update(GameState* game, Uint32 delta_time, GameStateManager* manager) {

    Uint32 now = g_frame_time.ticks;   // ✅ centralized frame time
    static Uint32 last_spawn_time = 0;
    static Uint32 last_chunk_update_time = 0;

    if (!game || !manager) return;

    // 🏆 Victory trigger
    check_victory_trigger(game);
    // ☠️ Game over logic
    if (update_game_over_state(game, manager))
        return;

    update_selector_flash(now); // NOTE: used in menus; sprite_draw.c

    // 🚀 Update input manager each frame
    InputManager_Update(&game->input);

    // 🚀 Per-frame polling for continuous movement
    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    if (game->menu_state == MENU_CLOSED &&
        !game->zustand_visible &&
        !game->look_mode_active &&
        !game->game_over) {

        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])
            handle_movement_keys(game, SDLK_w);

        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])
            handle_movement_keys(game, SDLK_a);

        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])
            handle_movement_keys(game, SDLK_s);

        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT])
            handle_movement_keys(game, SDLK_d);

        }

        // 🧊 Handle combat menu input via InputManager
        handle_menu_input(game, &game->input, manager);

        update_cooldowns(game, delta_time);

        // 🧭 Throttled chunk update
        if (now - last_chunk_update_time >= 250) {
            update_chunk_grid(game);
            last_chunk_update_time = now;
        }

        // 🧟 Throttled monster spawning
        if (now - last_spawn_time >= 250) {
            process_monster_spawns(game, is_tile_passable);
            last_spawn_time = now;
        }

        // ⚡ Dash state management
        if (game->player->isDashing && now > game->player->dash_active_until) {
            game->player->isDashing = false;
        }
        if (game->player->dash_on_cooldown && now > game->player->dash_cooldown_until) {
            game->player->dash_on_cooldown = false;
        }

        update_all_unit_animations(&game->player_unit, game->enemy_units, MAX_ENEMIES,
                                   game->interactables, MAX_INTERACTABLES,
                                   game->boulders, game->boulder_count,
                                   game->bosses, game->boss_count);

        // 🎧🐾 Movement Soundeffects for Units
        for_each_unit(game, update_footsteps);

        update_boulders(game);
        handle_enemy_ai(game);
        handle_vendor_combat_ai(game);

        if (game->frame % 30 == 0) {
            handle_enemy_deaths(game);
            handle_vendor_deaths(game);
            handle_boss_deaths(game);
            cleanup_defeated_enemies(game);
            cleanup_defeated_bosses(game);
        }

        update_gold_pickups(game);

        tick_log_system(delta_time);
        tick_notification_timer(game, delta_time);


        // ✅ Use centralized delta_s for projectiles
        update_projectiles(g_frame_time.delta_s);

        update_interactable_proximity(game);

        if (game->player) {
            tick_regeneration(game->player, delta_time);
        }

        update_houses_and_caves(game, now);

        if (game->warp_transition_mask) {
            Uint32 elapsed = now - game->warp_transition_start;
            if (elapsed > 500) {
                game->warp_transition_mask = false;
            }
        }

        // 🌌 Warp handling
        if (game && game->warp_pending && !is_fade_active()) {
            if (g_frame_time.ticks - game->warp_timer >= 303) {
                game->warp_pending = false;
                trigger_stair_warp_final(game);
            }
        }

        // 🎵 Ambient sounds throttled to once per second
        static Uint32 lastAmbientUpdate = 0;
        if (game && game->player_unit.movement && now - lastAmbientUpdate >= 1000) {
            update_ambient_sounds(game);
            lastAmbientUpdate = now;
        }

        // 🎯 Combat action resolution
        if (game->action_confirmed && game->target_confirm_requested &&
            (game->menu_state == TARGETING || game->menu_state == ZONE_SELECTING)) {

            int px = game->player ? game->player->position.x : 0;
        int py = game->player ? game->player->position.y : 0;

        bool close_menu = handle_combat_action(game, px, py, get_target_dir(game), game->combat_selected_action);

        if (close_menu) {
            game->menu_state = MENU_CLOSED;
            reset_zone_input_digits();
        }

        game->action_confirmed = false;
        game->target_confirm_requested = false;
            }

            day_night_update();
            game->time_phase = get_current_phase();
            game->frame++;
}

// 🕳️ Darkness mask state 🕯️
static float current_radius = 0.0f;

// Getter for other systems (combat, AI, etc.)
int get_darkness_radius(void) {
    return (int)(current_radius + 0.5f); // rounding hack
}

// NOTE: OpenGL SHADER_DARKNESS version

// HACK Flip the Y‑coordinate before sending it to the shader
static void render_darkness_mask_gl(const GameState* state,
                                    int target_radius)
{
    const float lerp_speed = 0.1f;
    current_radius += (target_radius - current_radius) * lerp_speed;
    if (current_radius < 0.5f)
        return;

    const float radius_px = current_radius * (float)TILE_SIZE * 0.5f;

    // World → screen (TOP-LEFT)
    const float hero_world_x = state->player_unit.movement->render_x + 12.0f;
    const float hero_world_y = state->player_unit.movement->render_y + 12.0f;

    float cam_x = camera_get_x();
    float cam_y = camera_get_y();

    float hero_screen_x = hero_world_x + cam_x;
    float hero_screen_y = hero_world_y + cam_y;

    // 🔥 HACK FIX: convert to BOTTOM-LEFT for gl_FragCoord
    float hero_y_gl = (float)WINDOW_HEIGHT - hero_screen_y;

    GLuint prog = g_programs[SHADER_DARKNESS];
    glUseProgram(prog);

    glUniform2f(glGetUniformLocation(prog, "u_resolution"),
                (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT);

    glUniform2f(glGetUniformLocation(prog, "u_heroScreenPos"),
                hero_screen_x, hero_y_gl);

    glUniform1f(glGetUniformLocation(prog, "u_radius"), radius_px);
    glUniform1f(glGetUniformLocation(prog, "u_softness"), 100.0f);
    glUniform1f(glGetUniformLocation(prog, "u_alpha"), 1.0f);

    batch_clear_gl(&darkness_batch_gl);
    batch_add_quad_gl(&darkness_batch_gl,
                      0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
                      0, 0, 1, 1,
                      COLOR_WHITE);

    batch_flush_gl(&darkness_batch_gl,
                   prog,
                   0.0f, 0.0f,
                   g_frame_time.ticks * 0.001f,
                   (float)WINDOW_WIDTH,
                   (float)WINDOW_HEIGHT);
}


/*
//BUG y-axis flipped...?
static void render_darkness_mask_gl(const GameState* state,
                                    int target_radius)
{
    // Smooth interpolation toward target radius (tiles)
    const float lerp_speed = 0.1f;
    current_radius += (target_radius - current_radius) * lerp_speed;
    if (current_radius < 0.5f)
        return;

    // Convert radius from tiles → pixels
    const float radius_px = current_radius * (float)TILE_SIZE * 0.5f;

    // Player world position (center of sprite)
    const float hero_world_x = state->player_unit.movement->render_x + 12.0f;
    const float hero_world_y = state->player_unit.movement->render_y + 12.0f;

    // GPU camera offset
    float cam_x = camera_get_x();
    float cam_y = camera_get_y();

    // Convert world → screen
    const float hero_screen_x = hero_world_x + cam_x;
    const float hero_screen_y = hero_world_y + cam_y;

    GLuint prog = g_programs[SHADER_DARKNESS];
    glUseProgram(prog);

    GLint uResLoc   = glGetUniformLocation(prog, "u_resolution");
    GLint uHeroLoc  = glGetUniformLocation(prog, "u_heroScreenPos");
    GLint uRadLoc   = glGetUniformLocation(prog, "u_radius");
    GLint uSoftLoc  = glGetUniformLocation(prog, "u_softness");
    GLint uAlphaLoc = glGetUniformLocation(prog, "u_alpha");

    glUniform2f(uResLoc, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT);
    glUniform2f(uHeroLoc, hero_screen_x, hero_screen_y);
    glUniform1f(uRadLoc, radius_px);
    glUniform1f(uSoftLoc, 100.0f);
    glUniform1f(uAlphaLoc, 1.0f);

    // Fullscreen quad
    batch_clear_gl(&darkness_batch_gl);
    batch_add_quad_gl(&darkness_batch_gl,
                      0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
                      0, 0, 1, 1,
                      COLOR_WHITE);

    // IMPORTANT: screen-space → cam = (0,0)
    batch_flush_gl(&darkness_batch_gl,
                   prog,
                   0.0f, 0.0f,
                   g_frame_time.ticks * 0.001f,
                   (float)WINDOW_WIDTH,
                   (float)WINDOW_HEIGHT);
}
*/

// Decide whether to render the darkness mask and what radius to use
static inline bool get_darkness_mask_settings(const GameState* game, int* outRadius) {
    static bool was_in_forest_daytime = false;
    static bool was_in_daytime_transition = false;

    *outRadius = 0;
    bool render_mask = false;

    // Indoors → fixed radius
    if ((game->basement_house && game->basement_house->enable_darkness && game->basement_house->player_inside) ||
        (game->cave && game->cave->enable_darkness && game->cave->player_inside) ||
        (game->is_in_cave &&
        game->current_cave_level >= 1 &&
        game->current_cave_level < MAX_CAVE_LEVELS &&
        game->cave_levels[game->current_cave_level] &&
        game->cave_levels[game->current_cave_level]->enable_darkness &&
        game->cave_levels[game->current_cave_level]->player_inside)) {

        *outRadius = 5;
    render_mask = true;

        } else {
            Phase phase = get_current_phase();

            // Convert to tile coordinates for terrain detection
            int tile_x = game->player->position.x / TILE_SIZE;
            int tile_y = game->player->position.y / TILE_SIZE;
            TerrainType terrain = get_tile_terrain((GameState*)game, tile_x, tile_y);

            bool ignore_forest_darkness = (game->player->movementMode == MOVE_MODE_FLYING);

            if (phase == DAY) {
                if (terrain == TERRAIN_FOREST && !ignore_forest_darkness) {
                    // Forest at day → fade from 15 → 9
                    *outRadius = 9;
                    render_mask = true;
                    was_in_forest_daytime = true;
                } else if (was_in_forest_daytime) {
                    // Leaving forest at day → fade 9 → 15, then disable
                    *outRadius = 15;
                    render_mask = true;
                    if (current_radius >= 14.5f) {
                        render_mask = false;
                        was_in_forest_daytime = false;
                    }
                } else if (was_in_daytime_transition) {
                    // DAWN → DAY fade‑out
                    *outRadius = 15;
                    render_mask = true;
                    if (current_radius >= 14.5f) {
                        render_mask = false;
                        was_in_daytime_transition = false;
                    }
                }
            } else {
                // Normal night/dusk/dawn rules
                switch (phase) {
                    case NIGHT: *outRadius = (terrain == TERRAIN_FOREST && !ignore_forest_darkness) ? 5 : 7; break;
                    case DAWN:
                    case DUSK:  *outRadius = (terrain == TERRAIN_FOREST && !ignore_forest_darkness) ? 7 : 9; break;
                    default: break;
                }
                render_mask = true;

                // Track that we’re in a dawn transition
                if (phase == DAWN) was_in_daytime_transition = true;
            }
        }

        return render_mask;
}

static void render_house_lower_walls(House** houses) {

    for (int h = 0; h < 4; h++) {
        House* house = houses[h];
        if (!house || !house->tiles || house->num_tiles <= 0)
            continue;

        bool roof_visible = house_is_roof_visible(house);

        for (int i = 0; i < house->num_tiles; i++) {
            HouseTile* tile = &house->tiles[i];
            if (!tile) continue;

            int world_x = tile->x * TILE_SIZE;
            int world_y = tile->y * TILE_SIZE;

            render_house_tile_filtered_gl(
                house,
                world_x, world_y,
                roof_visible,
                false,   // render_upper
                true     // render_lower
            );
        }
    }
}

static void render_house_upper_walls(House** houses) {

    for (int h = 0; h < 4; h++) {
        House* house = houses[h];
        if (!house || !house->tiles || house->num_tiles <= 0)
            continue;

        bool roof_visible = house_is_roof_visible(house);

        for (int i = 0; i < house->num_tiles; i++) {
            HouseTile* tile = &house->tiles[i];
            if (!tile) continue;

            int world_x = tile->x * TILE_SIZE;
            int world_y = tile->y * TILE_SIZE;

            render_house_tile_filtered_gl(
                house,
                world_x, world_y,
                roof_visible,
                true,    // render_upper
                false    // render_lower
            );
        }
    }
}

static void render_house_roofs(House** houses) {

    for (int h = 0; h < 4; h++) {
        House* house = houses[h];
        if (!house) continue;

        bool roof_visible = house_is_roof_visible(house);

        for (int i = 0; i < house->num_roof_tiles; i++) {
            HouseTile* tile = &house->roof_tiles[i];

            int world_x = tile->x * TILE_SIZE;
            int world_y = tile->y * TILE_SIZE;

            // Roof void caps shift upward by 1 subtile
            if (tile->type == HOUSE_ROOF_VOID_CAP)
                world_y -= SUBTILE_SIZE;

            bool should_render =
            (tile->type == HOUSE_ROOF_VOID_CAP || roof_visible);

            if (!should_render)
                continue;

            int sector_x = (tile->source == VISUAL_SOURCE_CAVE) ? 1 : 0;
            int sector_y = 1;

            render_house_tile_gl(
                sector_x, sector_y,
                &tile->visual,
                world_x, world_y
            );
        }
    }
}

static void render_logout_darkness_gl(float radius_px) {

    GLuint prog = g_programs[SHADER_DARKNESS];
    glUseProgram(prog);

    glUniform2f(glGetUniformLocation(prog, "u_resolution"),
                (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT);

    // Center of screen (TOP-LEFT)
    float cx = WINDOW_WIDTH * 0.5f;
    float cy = WINDOW_HEIGHT * 0.5f;

    // 🔥 HACK FIX: convert to BOTTOM-LEFT
    float cy_gl = (float)WINDOW_HEIGHT - cy;

    glUniform2f(glGetUniformLocation(prog, "u_heroScreenPos"),
                cx, cy_gl);

    glUniform1f(glGetUniformLocation(prog, "u_radius"), radius_px);
    glUniform1f(glGetUniformLocation(prog, "u_softness"), 100.0f);
    glUniform1f(glGetUniformLocation(prog, "u_alpha"), 1.00f);

    batch_clear_gl(&darkness_batch_gl);
    batch_add_quad_gl(&darkness_batch_gl,
                      0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
                      0, 0, 1, 1,
                      COLOR_WHITE);

    batch_flush_gl(&darkness_batch_gl,
                   prog,
                   0.0f, 0.0f,
                   g_frame_time.ticks * 0.001f,
                   (float)WINDOW_WIDTH,
                   (float)WINDOW_HEIGHT);
}


/* BUG y-axis flipped?
static void render_logout_darkness_gl(float radius_px) {

    GLuint prog = g_programs[SHADER_DARKNESS];
    glUseProgram(prog);

    GLint uResLoc   = glGetUniformLocation(prog, "u_resolution");
    GLint uHeroLoc  = glGetUniformLocation(prog, "u_heroScreenPos");
    GLint uRadLoc   = glGetUniformLocation(prog, "u_radius");
    GLint uSoftLoc  = glGetUniformLocation(prog, "u_softness");
    GLint uAlphaLoc = glGetUniformLocation(prog, "u_alpha");

    glUniform2f(uResLoc, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT);

    // Center of screen
    glUniform2f(uHeroLoc,
                WINDOW_WIDTH * 0.5f,
                WINDOW_HEIGHT * 0.5f);

    glUniform1f(uRadLoc, radius_px);
    glUniform1f(uSoftLoc, 100.0f);
    glUniform1f(uAlphaLoc, 1.00f);

    batch_clear_gl(&darkness_batch_gl);
    batch_add_quad_gl(&darkness_batch_gl,
                      0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
                      0, 0, 1, 1,
                      COLOR_WHITE);

    batch_flush_gl(&darkness_batch_gl,
                   prog,
                   0.0f, 0.0f,
                   g_frame_time.ticks * 0.001f,
                   (float)WINDOW_WIDTH,
                   (float)WINDOW_HEIGHT);
}
*/

void game_render_gl(GameState* game) {

    float resx   = (float)g_off.width;
    float resy   = (float)g_off.height;
    float time_s = g_frame_time.ticks * 0.001f;

    camera_update(game);
    float cam_x = camera_get_x();
    float cam_y = camera_get_y();

    // 🏠 Houses array
    House* houses[4] = { game->village_house, game->basement_house, game->cave, NULL };
    if (game->is_in_cave &&
        game->current_cave_level >= 1 &&
        game->current_cave_level < MAX_CAVE_LEVELS) {
        houses[3] = game->cave_levels[game->current_cave_level];
        }

    batch_clear_gl(&overlay_batch_gl); // fade system uses this

    //  Terrain
    batch_clear_gl(&terrain_batch_gl);
    batch_clear_gl(&water_batch_gl);

    draw_chunk_grid_gl(cam_x, cam_y);

    batch_flush_gl(&terrain_batch_gl, g_programs[SHADER_BASIC],
                   cam_x, cam_y, time_s, resx, resy);

    batch_flush_gl(&water_batch_gl, g_programs[SHADER_WATER],
                   cam_x, cam_y, time_s, resx, resy);

    // Houses lower + loot
    batch_clear_gl(&terrain_batch_gl);
    render_house_lower_walls(houses);

    for (int i = 0; i < MAX_LOOT_CONTAINERS; i++) {
        LootContainer* lc = &game->loot_containers[i];
        if (!lc->active) continue;

        switch (lc->type) {
            case LOOT_TYPE_CHEST:        render_loot_container_gl(lc); break;
            case LOOT_TYPE_GAME_CONSOLE: render_game_console_gl(lc);   break;
            case LOOT_TYPE_CHESS_TABLE:  render_chess_table_gl(lc);    break;
            case LOOT_TYPE_LOOTBAG:
            case LOOT_TYPE_CORPSE:
            case LOOT_TYPE_GRAVE:
                break;
        }
    }

    batch_flush_gl(&terrain_batch_gl, g_programs[SHADER_BASIC],
                   cam_x, cam_y, time_s, resx, resy);

    //  Units / bosses / gold
    render_units_gl(game, (int)cam_x, (int)cam_y);

    if (units_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&units_batch_gl, g_programs[SHADER_BASIC],
                       cam_x, cam_y, time_s, resx, resy);
    }

    if (boss_batch_succubus.batch.vertex_count > 0) {
        batch_flush_gl(&boss_batch_succubus, g_programs[SHADER_BASIC],
                       cam_x, cam_y, time_s, resx, resy);
    }
    if (boss_batch_tentacle1.batch.vertex_count > 0) {
        batch_flush_gl(&boss_batch_tentacle1, g_programs[SHADER_BASIC],
                       cam_x, cam_y, time_s, resx, resy);
    }
    if (boss_batch_tentacle2.batch.vertex_count > 0) {
        batch_flush_gl(&boss_batch_tentacle2, g_programs[SHADER_BASIC],
                       cam_x, cam_y, time_s, resx, resy);
    }
    if (boss_batch_kraken.batch.vertex_count > 0) {
        batch_flush_gl(&boss_batch_kraken, g_programs[SHADER_BASIC],
                       cam_x, cam_y, time_s, resx, resy);
    }

    //  Houses upper + roofs
    batch_clear_gl(&terrain_batch_gl);
    render_house_upper_walls(houses);

    for (int i = 0; i < MAX_LOOT_CONTAINERS; i++) {
        LootContainer* lc = &game->loot_containers[i];
        if (!lc->active) continue;
        if (lc->type != LOOT_TYPE_GAME_CONSOLE) continue;

        int base_x = lc->pos.x * TILE_SIZE;
        int base_y = lc->pos.y * TILE_SIZE;

        const TileTemplate* upper = lc->is_open
        ? &console_upper_open_template
        : &console_upper_closed_template;

        int y_offset = 8;

        render_tiletemplate_rows_gl(
            upper,
            base_x,
            base_y - TILE_SIZE + y_offset,
            1, 1
        );
    }

    render_house_roofs(houses);

    batch_flush_gl(&terrain_batch_gl, g_programs[SHADER_BASIC],
                   cam_x, cam_y, time_s, resx, resy);

    // 🌒 Darkness / warp mask
    if (game->warp_transition_mask) {
        render_darkness_mask_gl(game, 1);
    } else {
        int radius = 0;
        if (get_darkness_mask_settings(game, &radius)) {
            render_darkness_mask_gl(game, radius);
        }
    }

    //  Effects / projectiles
    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&projectiles_batch_gl);
    batch_clear_gl(&effects_batch_gl);

    render_effects_gl(game);

    if (projectiles_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&projectiles_batch_gl, g_programs[SHADER_BASIC],
                       cam_x, cam_y, time_s, resx, resy);
    }

    // world/screen flashes (if any) before UI
    if (effects_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&effects_batch_gl, g_programs[SHADER_BASIC],
                       0.0f, 0.0f, time_s, resx, resy);
    }

    //  UI / text
    batch_clear_gl(&portraits_batch_gl);

    render_ui_gl(game, game->frame, COLOR_WHITE);

    // TODO use: portrait_update_animation()    TODO portrait layinger wrong -> should be BELOW dialogbox!
    uint32_t now = SDL_GetTicks();
    if (now - last_frame_change > 500) {   // change every 500ms
        current_idle_frame = (rand() & 1);
        last_frame_change = now;
    }

    // -1) portraits add quads
    int player_portrait = portrait_get_player(game);
    if (player_portrait >= 0) {
        portrait_render_gl(player_portrait, current_idle_frame, 8, 8);
    }

    int target_portrait = portrait_get_target(game);
    if (target_portrait >= 0) {

        int portrait_x = 384 - 48 - 8;
        int portrait_y = (216 / 2) - (64 / 2);   // center vertically

        portrait_render_gl(target_portrait, current_idle_frame, portrait_x, portrait_y);

    }

    // 0) minimap overlay (uses rect_batch_gl via draw_rect_gl)
    minimap_render(game);

    // 1) UI frames that used units_batch_gl (e.g. Zustand frame)
    if (units_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&units_batch_gl, g_programs[SHADER_BASIC],
                       0.0f, 0.0f, time_s, resx, resy);
    }

    // 2) UI command batches (buttons, icons, etc.)
    if (ui_batch_commands.batch.vertex_count > 0) {
        batch_flush_gl(&ui_batch_commands, g_programs[SHADER_BASIC],
                       0.0f, 0.0f, time_s, resx, resy);
    }
    if (ui_batch_commands2.batch.vertex_count > 0) {
        batch_flush_gl(&ui_batch_commands2, g_programs[SHADER_BASIC],
                       0.0f, 0.0f, time_s, resx, resy);
    }

    // 2.5) Portraits (player + target) flush
    if (portraits_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&portraits_batch_gl, g_programs[SHADER_BASIC],
                       0.0f, 0.0f, time_s, resx, resy);
    }

    // 3) Selector box + UI overlays (rect_batch_gl) – on top of menus
    if (rect_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&rect_batch_gl, g_programs[SHADER_COLOR],
                       0.0f, 0.0f, time_s, resx, resy);
    }

    // 4) All text (Zustand text, HUD, messages, etc.)
    flush_text_batches(g_programs[SHADER_BASIC],
                       0.0f, 0.0f, time_s,
                       (float)g_off.width,
                       (float)g_off.height);

    // 5) Cursor absolutely last (screen-space)
    batch_clear_gl(&cursor_batch_gl);  // was effects_batch_gl
    render_cursor_gl();
    if (cursor_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&cursor_batch_gl, g_programs[SHADER_BASIC],
                       0.0f, 0.0f, time_s, resx, resy);
    }

    // 6) 🌒 LOGOUT DARKNESS OVERRIDE
    MainGameState* mg = get_active_main_game_state(game->manager);
    if (mg && mg->esc_darkness > 0.01f) {

        float t = mg->esc_darkness;

        // Start radius = half screen width
        float max_radius = WINDOW_WIDTH * 0.55f;

        // End radius = tiny hole
        float min_radius = 6.0f;

        float radius_px = max_radius * (1.0f - t);

        // Clamp
        if (radius_px < min_radius)
            radius_px = min_radius;

        // Dramatic snap near the end
        if (t > 0.92f)
            radius_px *= 0.7f;

        render_logout_darkness_gl(radius_px);
    }

    // 7) Fade transition
    update_fade_gl(WINDOW_WIDTH, WINDOW_HEIGHT);

    batch_flush_gl(&overlay_batch_gl, g_programs[SHADER_BASIC],
                   0,0, g_frame_time.ticks * 0.001f,
                   resx, resy);
}



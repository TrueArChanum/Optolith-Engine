
//  input.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "combat_menu.h"
#include "SDL.h"
#include "input.h"
#include "frame_time.h"
#include "log.h"
#include "movement.h"
#include "boulder.h"
#include "push.h"
#include "camera.h" // to fix mismatch between mouse coordinates in window space and game world coordinates, especially with the camera offset in play.
#include "memguard.h"

#include "KingdomGameState.h" // temporary hack
#include "shaia_intro_state.h"

static LookCursor look_cursor;
static bool is_looking = false;

// Diagonal Targeting
bool key_w = false, key_a = false, key_s = false, key_d = false;
bool key_up = false, key_down = false, key_left = false, key_right = false;

bool is_tile_blocked_by_loot(int tx, int ty, LootContainer* containers, int count) {
    for (int i = 0; i < count; ++i) {
        LootContainer* c = &containers[i];
        if (!c->active || !c->has_collision) continue;
        if (c->pos.x == tx && c->pos.y == ty) return true;
    }
    return false;
}

bool is_tile_blocked_by_units(int tx, int ty, Unit* units, uint8_t unit_count, Unit* extra_unit) {
    for (int i = 0; i < unit_count; i++) {
        Movement* m = units[i].movement;
        Kaempfer* k = units[i].kaempfer_ptr;

        // 🛡️ Validate movement and kaempfer pointers
        if (!m || is_poisoned_ptr(m)) continue;
        if (!k || is_poisoned_ptr(k) || k->istTot) continue;

        // 🎯 Check tile match
        if (m->logical_x == tx && m->logical_y == ty) return true;
    }

    if (extra_unit) {
        Movement* m = extra_unit->movement;
        Kaempfer* k = extra_unit->kaempfer_ptr;

        // 🛡️ Validate extra unit pointers
        if (m && !is_poisoned_ptr(m) && k && !is_poisoned_ptr(k)) {
            if (m->logical_x == tx && m->logical_y == ty) return true;
        }
    }

    return false;
}

bool is_tile_blocked_by_boulders(int tx, int ty, Boulder* boulders, int count) {
    for (int i = 0; i < count; ++i) {
        Boulder* b = &boulders[i];
        if (!b->active) continue;
        int bx = b->movement.logical_x;
        int by = b->movement.logical_y;
        if (bx == tx && by == ty) return true;
    }
    return false;
}

bool is_tile_blocked_by_interactables(int tx, int ty, InteractableNPC* interactables, int count) {
    for (int i = 0; i < count; ++i) {
        InteractableNPC* npc = &interactables[i];
        if (!npc->active || !npc->unit.movement) continue;

        if (npc->unit.movement->logical_x == tx &&
            npc->unit.movement->logical_y == ty) {
            return true;
            }
    }
    return false;
}

bool is_tile_blocked(int tx, int ty, GameState* state, MovementMode mode) {
    (void)mode; // TODO: flying units ignore terrain?

    // 🧍 Units
    if (is_tile_blocked_by_units(tx, ty, state->enemy_units, state->enemy_count, &state->player_unit)) {
        return true;
    }

    // 🐉 Bosses
    for (int i = 0; i < state->boss_count; ++i) {
        BossUnit* boss = &state->bosses[i];
        if (!boss->active || !boss->unit.movement) continue;
        if (boss->unit.kaempfer_ptr->istTot) continue;

        if (boss->unit.movement->logical_x == tx &&
            boss->unit.movement->logical_y == ty) {
            return true;
            }
    }

    // 🧑‍🤝‍🧑 Interactables
    if (is_tile_blocked_by_interactables(tx, ty, state->interactables, MAX_INTERACTABLES)) {
        return true;
    }

    // 🪨 Boulders
    if (is_tile_blocked_by_boulders(tx, ty, state->boulders, MAX_BOULDERS)) {
        return true;
    }

    // 💰 Loot
    if (is_tile_blocked_by_loot(tx, ty, state->loot_containers, state->loot_container_count)) {
        return true;
    }

    // 🏠 Village House
    if (state->village_house && house_is_blocking(state->village_house, tx, ty)) {
        return true;
    }

    // 🏠 Basement House
    if (state->basement_house && house_is_blocking(state->basement_house, tx, ty)) {
        return true;
    }

    // 🕳️ Handcrafted Cave
    if (state->cave && house_is_blocking(state->cave, tx, ty)) {
        return true;
    }

    // 🕳️ Procedural Cave Levels
    if (state->is_in_cave &&
        state->current_cave_level >= 1 &&
        state->current_cave_level < MAX_CAVE_LEVELS &&
        state->cave_levels[state->current_cave_level] &&
        house_is_blocking(state->cave_levels[state->current_cave_level], tx, ty)) {
        return true;
        }

        return false;
}

bool should_skip_input(GameState* state, SDL_Keycode key) {
    (void)key; // Prevent unused parameter warning

    return (state->menu_state == TARGETING &&
    state->action_confirmed &&
    state->target_confirm_requested);
}

bool handle_push_attempt(GameState* state, Unit* pusher, Direction dir) {
    // 🛡️ Validate pusher and its movement
    if (!pusher || !pusher->movement || is_poisoned_ptr(pusher->movement)) {
        SDL_Log("🚨 handle_push_attempt: invalid or poisoned pusher->movement");
        return false;
    }

    int tx = pusher->movement->logical_x + direction_dx(dir);
    int ty = pusher->movement->logical_y + direction_dy(dir);

    // 🔍 1. Check player
    Unit* player = &state->player_unit;
    if (player && !is_poisoned_ptr(player) &&
        player->movement && !is_poisoned_ptr(player->movement) &&
        player->kaempfer_ptr && !is_poisoned_ptr(player->kaempfer_ptr) &&
        player->movement->logical_x == tx &&
        player->movement->logical_y == ty &&
        !player->kaempfer_ptr->istTot) {
        if (try_push(state, pusher, player, dir)) return true;
        }

        // 🔍 2. Check all enemies
        for (int i = 0; i < MAX_ENEMIES; i++) {
            Unit* target = &state->enemy_units[i];
            if (!target || is_poisoned_ptr(target) ||
                !target->movement || is_poisoned_ptr(target->movement) ||
                !target->kaempfer_ptr || is_poisoned_ptr(target->kaempfer_ptr) ||
                target->kaempfer_ptr->istTot)
                continue;

            if (target->movement->logical_x == tx &&
                target->movement->logical_y == ty) {
                if (try_push(state, pusher, target, dir)) return true;
                }
        }

        // 🔍 2.5 Check Bosses
        for (int i = 0; i < state->boss_count; i++) {
            BossUnit* boss = &state->bosses[i];
            if (!boss || !boss->active || !boss->unit.movement || !boss->kaempfer_ptr || boss->kaempfer_ptr->istTot)
                continue;

            Unit* target = &boss->unit;
            if (target->movement->logical_x == tx &&
                target->movement->logical_y == ty) {
                if (try_push(state, pusher, target, dir)) return true;
                }
        }

        // 🔍 3. Check Vendors
        for (int i = 0; i < MAX_INTERACTABLES; i++) {
            InteractableNPC* npc = &state->interactables[i];
            if (!npc || is_poisoned_ptr(npc) || !npc->active || npc->type != INTERACTABLE_VENDOR)
                continue;

            Unit* target = &npc->unit;
            if (!target || is_poisoned_ptr(target) ||
                !target->movement || is_poisoned_ptr(target->movement) ||
                !target->kaempfer_ptr || is_poisoned_ptr(target->kaempfer_ptr) ||
                target->kaempfer_ptr->istTot)
                continue;

            if (target->movement->logical_x == tx &&
                target->movement->logical_y == ty) {
                if (try_push(state, pusher, target, dir)) return true;
                }
        }

        // 🧱 4. Check boulders
        for (int i = 0; i < state->boulder_count; i++) {
            Boulder* b = &state->boulders[i];
            if (!b || is_poisoned_ptr(b) || !b->active) continue;

            if (b->movement.logical_x == tx && b->movement.logical_y == ty) {
                if (try_push_boulder(state, pusher, b, dir)) return true;
            }
        }

        return false;
}

bool handle_movement_keys(GameState* state, SDL_Keycode key) {

    Uint32 now = g_frame_time.ticks;

    // 🐢 Normal movement cooldown
    if (now - state->last_move_time > MOVE_COOLDOWN_MS || state->player->isDashing) {
        int target_x = state->player->position.x;
        int target_y = state->player->position.y;
        bool move_requested = false;

        switch (key) {
            case SDLK_w: target_y -= TILE_SIZE; state->facing = UP;    move_requested = true; break;
            case SDLK_s: target_y += TILE_SIZE; state->facing = DOWN;  move_requested = true; break;
            case SDLK_a: target_x -= TILE_SIZE; state->facing = LEFT;  move_requested = true; break;
            case SDLK_d: target_x += TILE_SIZE; state->facing = RIGHT; move_requested = true; break;
        }

        if (move_requested) {
            state->player_unit.anim_state = STATE_MOVING;
            state->player_unit.direction = state->facing;
            state->last_input_direction = state->facing;

            int tx = target_x / TILE_SIZE;
            int ty = target_y / TILE_SIZE;

            MovementMode mode = state->player_unit.movement ? state->player_unit.movement->mode : MOVE_MODE_DEFAULT;
            bool blocked = is_tile_blocked(tx, ty, state, mode);

            if (!blocked &&
                movement_start(state->player_unit.movement, state->facing) == MOVE_OK) {

                // 🚀 Activate dash if requested and tile is free
                if (state->dash_requested && !state->player->dash_on_cooldown) {
                    state->player->isDashing = true;
                    state->player->dash_active_until = now + 180;   // buff window
                    state->player->dash_on_cooldown = true;
                    state->player->dash_cooldown_until = now + 500; // cooldown
                    play_sound("woosh");

                    // faster animation
                    state->player_unit.movement->move_frames =
                    MAX(3, state->player_unit.movement->move_frames / 2);
                }
                state->dash_requested = false; // clear request

                state->player->position.x = target_x;
                state->player->position.y = target_y;
                state->player_moved_since_last_target = true;

                if (state->menu_state == TARGETING) {
                    update_target_dir(state, state->facing);
                }

                state->last_move_time = now;
                return true;
                }

                if (blocked) {
                    // cancel dash if blocked
                    state->dash_requested = false;

                    if (handle_push_attempt(state, &state->player_unit, state->facing)) {
                        state->last_move_time = now;
                        return true;
                    }
                }
        }
    }

    return false;
}

int get_max_look_pages(GameState* state, bool is_status_screen) {
    Kaempfer* target = NULL;

    if (is_status_screen) {
        target = state->player;
    } else {
        LookCursor cursor = get_look_cursor();
        target = get_actor_at_tile(state, cursor.x, cursor.y);
    }

    int wound_pages = 0;

    if (target) {
        // 🧮 Count all zones with any condition (including C_KRATZER)
        int wounds = TZ_COUNT;

        wound_pages = (wounds + MAX_WOUNDS_PER_PAGE - 1) / MAX_WOUNDS_PER_PAGE;
        if (wound_pages > 3) wound_pages = 3;
    }

    return 1 + wound_pages;  // 1 for general info + wound pages
}

bool handle_look_mode_keys(GameState* state, SDL_Keycode key) {
    if (!state->look_mode_active &&
        key == SDLK_l &&
        state->menu_state == MENU_CLOSED &&
        !state->zustand_visible) {

        start_look_mode(state->player->position.x, state->player->position.y);

    play_sound("open");
    state->look_mode_active = true;
    state->look_mode_page = 0;
    state->look_target = NULL;
    return true;
        }

        if (state->look_mode_active) {
            Direction dir = NONE;
            switch (key) {
                case SDLK_w: dir = UP; break;
                case SDLK_s: dir = DOWN; break;
                case SDLK_a: dir = LEFT; break;
                case SDLK_d: dir = RIGHT; break;
            }

            if (dir != NONE) {
                move_look_cursor(dir);
                return true;
            }

            int max_pages = get_max_look_pages(state, false);

            if (key == SDLK_j && state->look_mode_page < max_pages - 1) {
                state->look_mode_page++;
                play_sound("scroll");
                return true;
            }

            if (key == SDLK_k && state->look_mode_page > 0) {
                state->look_mode_page--;
                play_sound("scroll");
                return true;
            }

            if (key == SDLK_SPACE) {
                LookCursor cursor = get_look_cursor();
                Kaempfer* target = get_actor_at_tile(state, cursor.x, cursor.y);
                state->look_target = target;

                if (target) {
                    state->zustand_visible = true;
                    state->look_mode_page = 0;
                    play_sound("open");
                } else {
                    state->zustand_visible = false;
                    play_sound("confirm");
                }

                return true;
            }

            if (key == SDLK_l || key == SDLK_ESCAPE || key == SDLK_RETURN) {
                end_look_mode();
                state->look_mode_active = false;
                state->look_target = NULL;
                state->zustand_visible = false;
                play_sound("confirm");
                return true;
            }

            return true;
        }

        return false;
}

bool handle_message_scroll_keys(GameState* state, SDL_Keycode key) {

    Uint32 now = g_frame_time.ticks;
    if (now - state->last_scroll_time < SCROLL_SOUND_COOLDOWN) return false;

    if (key == SDLK_j && !state->look_mode_active && message_scroll < MAX_MESSAGES - 1) {
        message_scroll++;
        message_scroll_locked = true;
        last_manual_scroll_time = g_frame_time.ticks;
        play_sound("scroll");
        state->last_scroll_time = now;
        return true;
    }

    if (key == SDLK_k && !state->look_mode_active && message_scroll > 0) {
        message_scroll--;
        message_scroll_locked = true;
        last_manual_scroll_time = g_frame_time.ticks;
        play_sound("scroll");
        state->last_scroll_time = now;
        return true;
    }

    return false;
}

void start_look_mode(int px, int py) {
    is_looking = true;
    look_cursor.x = px / TILE_SIZE;
    look_cursor.y = py / TILE_SIZE;
}

void end_look_mode(void) {
    is_looking = false;
}

bool looking_active(void) {
    return is_looking;
}

LookCursor get_look_cursor(void) {
    return look_cursor;
}

void move_look_cursor(Direction dir) {
    if (!is_looking) return;

    switch (dir) {
        case UP:    look_cursor.y--; break;
        case DOWN:  look_cursor.y++; break;
        case LEFT:  look_cursor.x--; break;
        case RIGHT: look_cursor.x++; break;
        default: break;
    }
}

void update_look_cursor(int x, int y) {
    if (!is_looking) return;

    look_cursor.x = x;
    look_cursor.y = y;
}

void handle_mouse_motion(SDL_MouseMotionEvent* motion, GameState* state) {

    (void)state;

    if (!looking_active()) return;

    int native_x = motion->x / SCALE;
    int native_y = motion->y / SCALE;

    float cam_x = camera_get_x();
    float cam_y = camera_get_y();

    int world_x = (int)(native_x - cam_x);
    int world_y = (int)(native_y - cam_y);

    int tile_x = div_floor(world_x, TILE_SIZE);
    int tile_y = div_floor(world_y, TILE_SIZE);

    update_look_cursor(tile_x, tile_y);
}

void handle_mouse_button(SDL_MouseButtonEvent* button, GameState* state) {
    if (button->button == SDL_BUTTON_MIDDLE) {
        if (!state->look_mode_active) {
            int native_x = button->x / SCALE;
            int native_y = button->y / SCALE;

            float cam_x = camera_get_x();
            float cam_y = camera_get_y();

            int world_x = (int)(native_x - cam_x);
            int world_y = (int)(native_y - cam_y);

            int tile_x = div_floor(world_x, TILE_SIZE);
            int tile_y = div_floor(world_y, TILE_SIZE);

            start_look_mode(tile_x * TILE_SIZE, tile_y * TILE_SIZE);
            state->look_mode_active = true;
            state->look_mode_page = 0;
            play_sound("open");
        }

        LookCursor cursor = get_look_cursor();
        Kaempfer* target = get_actor_at_tile(state, cursor.x, cursor.y);
        state->look_target = target;

        if (target) {
            state->zustand_visible = true;
            state->look_mode_page = 0;
            play_sound("open");
        } else {
            state->zustand_visible = false;
            play_sound("confirm");
        }

    } else if (button->button == SDL_BUTTON_LEFT || button->button == SDL_BUTTON_RIGHT) {
        if (state->look_mode_active) {
            end_look_mode();
            state->look_mode_active = false;
            state->look_target = NULL;
            state->zustand_visible = false;
            play_sound("confirm");
        }
    }
}

static int get_max_look_pages_for_actor(Kaempfer* target) {
    if (!target) return 0;

    int wound_pages = 0;

    // 🧮 Count all zones with any condition (including C_KRATZER)
    int wounds = TZ_COUNT;

    wound_pages = (wounds + MAX_WOUNDS_PER_PAGE - 1) / MAX_WOUNDS_PER_PAGE;
    if (wound_pages > 3) wound_pages = 3;

    return 1 + wound_pages;  // 1 for general info + wound pages
}

void handle_mouse_wheel(SDL_MouseWheelEvent* wheel, GameState* state) {
    if (state->zustand_visible && state->look_target) {
        int max_pages = get_max_look_pages_for_actor(state->look_target);

        if (wheel->y > 0 && state->look_mode_page < max_pages - 1) {
            state->look_mode_page++;
            play_sound("scroll");
        } else if (wheel->y < 0 && state->look_mode_page > 0) {
            state->look_mode_page--;
            play_sound("scroll");
        }
    }
}

//BEGIN
// NOTE: temporary launchers
static void launch_kingdom_game(GameStateManager* manager) {
    GameStateInterface* kingdom = create_kingdom_game_state();
    push_state(manager, kingdom);
}

static void launch_shaia_game(GameStateManager* manager) {
    // Set Shaia defaults; TODO shaia options menu!
    g_cfg.scale = 3;                 // Shaia default scale; Resolution = 640 x 360
    g_cfg.fullscreen = true;
    g_cfg.sound_volume_steps = 1;
    g_cfg.music_volume_steps = 1;

    apply_shaia_config();            // Apply the config (no hardcoded scale inside)

    GameStateInterface* shaia = create_shaia_intro_state();
    shaia_intro_set_manager(shaia, manager);
    push_state(manager, shaia);
}
//END

void process_event(GameState* state, SDL_Event* event, GameStateManager* manager) {

    (void)manager; // 👈 prevents unused-parameter warning

    static Uint32 lastPressW = 0, lastPressA = 0, lastPressS = 0, lastPressD = 0;
    const Uint32 DOUBLE_TAP_MS = 180;

    if (event->type == SDL_QUIT) {
        state->running = false;
        return;
    }

    if (state->game_over) {
        if (event->type == SDL_KEYDOWN && event->key.keysym.sym == SDLK_ESCAPE) {
            log_message("Exiting from Game Over screen.");
            state->running = false;
        }
        return;
    }

    if (event->type == SDL_MOUSEMOTION) {
        handle_mouse_motion(&event->motion, state);
        return;
    }
    if (event->type == SDL_MOUSEBUTTONDOWN) {
        handle_mouse_button(&event->button, state);
        return;
    }
    if (event->type == SDL_MOUSEWHEEL) {
        handle_mouse_wheel(&event->wheel, state);
        return;
    }

    if (event->type == SDL_KEYDOWN || event->type == SDL_KEYUP) {
        bool pressed = (event->type == SDL_KEYDOWN);
        SDL_Keycode key = event->key.keysym.sym;

        switch (key) {
            case SDLK_w:     key_w = pressed; break;
            case SDLK_a:     key_a = pressed; break;
            case SDLK_s:     key_s = pressed; break;
            case SDLK_d:     key_d = pressed; break;

            case SDLK_UP:    key_up = pressed; break;
            case SDLK_DOWN:  key_down = pressed; break;
            case SDLK_LEFT:  key_left = pressed; break;
            case SDLK_RIGHT: key_right = pressed; break;
        }

        //BEGIN
        // NOTE: temporary hack to 🔹 Launch Kingdom mini‑game with F6
        if (event->type == SDL_KEYDOWN && key == SDLK_F6) {
            launch_kingdom_game(manager);
            return; // prevent main game from also processing this key
        }
        // NOTE: temporary hack to 🔹 Launch Shaia mini‑game with F7
        if (event->type == SDL_KEYDOWN && key == SDLK_F7) {
            launch_shaia_game(manager);
            return;
        }
        // NOTE: temporary hack to 🔹 Launch Death Metzler mini‑game with F8
        if (event->type == SDL_KEYDOWN && key == SDLK_F8) {
            launch_metzler(manager);
            return;
        }
        //END

        // Dash detection
        if (event->type == SDL_KEYDOWN && event->key.repeat == 0) {

            Uint32 now = g_frame_time.ticks;
            Uint32 *lastPress = NULL;
            switch (key) {
                case SDLK_w: lastPress = &lastPressW; break;
                case SDLK_a: lastPress = &lastPressA; break;
                case SDLK_s: lastPress = &lastPressS; break;
                case SDLK_d: lastPress = &lastPressD; break;
                case SDLK_UP:    lastPress = &lastPressW; break;
                case SDLK_LEFT:  lastPress = &lastPressA; break;
                case SDLK_DOWN:  lastPress = &lastPressS; break;
                case SDLK_RIGHT: lastPress = &lastPressD; break;
            }
            if (lastPress) {
                if (*lastPress != 0 && (now - *lastPress) <= DOUBLE_TAP_MS &&
                    !state->player->dash_on_cooldown) {
                    state->dash_requested = true;
                    }
                    *lastPress = now;
            }
        }
    }
}


//  combat_menu.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "combat_menu.h"
#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "camera.h"
#include "frame_time.h"
#include "game_init.h"
#include "tile.h"
#include "menu_render.h"
#include "armour_menu.h"
#include "magic.h"
#include "sprite_draw.h"
#include "memguard.h"
#include "game_loop.h"

MenuOption active_action = ATTACK;

static MenuOption selected = ATTACK;

static int zone_input_digits[2] = { -1, -1 };

// 🔧 Direction helpers
Direction get_target_dir(GameState* state) {
    return state->target_dir;
}

void update_target_dir(GameState* state, Direction dir) {
    state->target_dir = dir;
    state->last_target_dir = dir;
}

Direction get_combined_direction(void) {
    const Uint8* keys = SDL_GetKeyboardState(NULL);

    bool up    = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
    bool down  = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
    bool left  = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
    bool right = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];

    if (up && left)  return UP_LEFT;
    if (up && right) return UP_RIGHT;
    if (down && left) return DOWN_LEFT;
    if (down && right) return DOWN_RIGHT;
    if (up)    return UP;
    if (down)  return DOWN;
    if (left)  return LEFT;
    if (right) return RIGHT;
    return NONE;
}

// 🔧 Zone input
void reset_zone_input_digits(void) {
    zone_input_digits[0] = -1;
    zone_input_digits[1] = -1;
}

int get_zone_input_value(void) {
    if (zone_input_digits[0] == -1) return -1;
    if (zone_input_digits[1] == -1) return zone_input_digits[0];
    return zone_input_digits[0] * 10 + zone_input_digits[1];
}

// 🔧 Combat menu init
void init_combat_menu(GameState* state) {
    state->menu_state = MENU_CLOSED;
    selected = ATTACK;
    state->target_dir = DOWN;

}

void draw_combat_menu_sdl(GameState* state, int cx, int cy) {
    // trigger_error_feedback Notification position
    if (g_frame_time.ticks < state->notif_end_time) {
        draw_text_gl(state->statusNotification, WINDOW_WIDTH - 230, 145, COLOR_YELLOW);
    }

    if (state->menu_state == ZONE_SELECTING) {
        draw_text_gl("Select hit zone (0–19)", 20, 12, COLOR_LIGHTGRAY);

        char buffer[64];
        int zone_val = get_zone_input_value();

        if (zone_val == -1) {
            snprintf(buffer, sizeof(buffer), "> Input: _");
        } else {
            snprintf(buffer, sizeof(buffer), "> Input: %d", zone_val);
        }

        draw_text_gl(buffer, 20, 32, COLOR_YELLOW);

        for (int i = 0; i < TZ_COUNT; i++) {
            char label[64];
            snprintf(label, sizeof(label), "[%2d] %s", i, zoneNames[i]);
            int column_x = (i < 10) ? 0 : WINDOW_WIDTH / 2 + 21;
            int row_y = 52 + (i % 10) * 16;
            draw_text_gl(label, column_x, row_y, COLOR_LIGHTGRAY);
        }
        return;
    }

    // Refined diamond layout
    const int spacing_x = 24;
    const int spacing_y = 12;  // tighter vertical spacing
    const int menu_offset_x = 24;

    int adjusted_cx = cx + menu_offset_x;

    const int offset_x[] = { 0, -spacing_x, spacing_x, 0 };
    const int offset_y[] = { -spacing_y, 0, 0, spacing_y };

    // sprites for combat_menu.c buttons
    MenuSpriteInfo combat_menu_sprites[] = {
        {12, 13, 6},  // ATTACK
        {6, 7, 3},    // MAGIC
        {8, 9, 4},    // ITEM
        {14, 15, 7}   // SNIPE
    };

    for (int i = 0; i < 4; i++) {
        int mx = adjusted_cx + offset_x[i];
        int my = cy + offset_y[i];

        bool is_selected = (i == (int)selected);
        MenuSpriteInfo info = combat_menu_sprites[i];
        int frame = get_frame(info, is_selected);

        draw_sprite_gl(commands_sheet, frame, mx, my, false);
    }

    if ((int)selected >= 0 && (int)selected < 4) {
        MenuSpriteInfo selected_info = combat_menu_sprites[(int)selected];
        if (selected_info.text_frame != -1) {
            int label_x = adjusted_cx + 60;
            int label_y = cy + 0;
            draw_sprite_gl(commands_sheet, selected_info.text_frame, label_x, label_y, true);
        }
    }
}

void draw_target_marker_sdl(GameState* state,
                            bool flash,
                            int px_world, int py_world) {

    SDL_Color marker = flash ? COLOR_MARKER_FLASH : COLOR_MARKER_DIM;

    float cam_x = camera_get_x();
    float cam_y = camera_get_y();

    uint8_t min_range = 1;
    uint8_t max_range = 1;
    uint8_t aoe_size  = 0;

    // Determine range
    if (state->targeting_mode == TARGETING_SPELL) {
        Spell* spell = &state->active_spell_definition;
        min_range = spell->rangeMin;
        max_range = spell->rangeMax;
        aoe_size  = spell->aoe_size;
    } else {
        Waffe* weapon = get_equipped_weapon(state->player);
        if (weapon) {
            TerrainType terrain = get_tile_terrain(
                state,
                state->player_unit.movement->logical_x,
                state->player_unit.movement->logical_y
            );

            int darknessRadius = get_darkness_radius();

            get_effective_weapon_range(state->player,
                                       terrain,
                                       darknessRadius,
                                       &min_range,
                                       &max_range);
        }
    }

    Direction dir = get_target_dir(state);

    // Convert player world → screen
    int px_screen = px_world + cam_x;
    int py_screen = py_world + cam_y;

    //   ATTACK / SNIPE / MAGIC
    if (selected == ATTACK || selected == SNIPE || selected == MAGIC)
    {
        // Draw valid targeting tiles
        for (int dy = -max_range; dy <= max_range; dy++) {
            for (int dx = -max_range; dx <= max_range; dx++) {

                int dist = abs(dx) + abs(dy);
                if (dist < min_range || dist > max_range)
                    continue;

                int sx = px_screen + dx * TILE_SIZE;
                int sy = py_screen + dy * TILE_SIZE;

                draw_rect_gl(sx, sy, TILE_SIZE, TILE_SIZE, marker);
            }
        }

        //   Find actual target tile
        int target_world_x = px_world;
        int target_world_y = py_world;

        for (int dy = -max_range; dy <= max_range; dy++) {
            for (int dx = -max_range; dx <= max_range; dx++) {

                int dist = abs(dx) + abs(dy);
                if (dist < min_range || dist > max_range)
                    continue;

                // Direction filtering
                switch (dir) {
                    case UP:         if (!(dx == 0 && dy < 0)) continue; break;
                    case DOWN:       if (!(dx == 0 && dy > 0)) continue; break;
                    case LEFT:       if (!(dy == 0 && dx < 0)) continue; break;
                    case RIGHT:      if (!(dy == 0 && dx > 0)) continue; break;
                    case UP_LEFT:    if (!(dx < 0 && dy < 0)) continue; break;
                    case UP_RIGHT:   if (!(dx > 0 && dy < 0)) continue; break;
                    case DOWN_LEFT:  if (!(dx < 0 && dy > 0)) continue; break;
                    case DOWN_RIGHT: if (!(dx > 0 && dy > 0)) continue; break;
                    default: continue;
                }

                int grid_x = state->player->position.x / TILE_SIZE + dx;
                int grid_y = state->player->position.y / TILE_SIZE + dy;

                int wx = px_world + dx * TILE_SIZE;
                int wy = py_world + dy * TILE_SIZE;

                Kaempfer* target = get_actor_at_tile(state, grid_x, grid_y);

                if (target && target->active && !target->istTot && target != state->player) {
                    target_world_x = wx;
                    target_world_y = wy;
                    goto draw_marker;
                }

                if (dist == max_range) {
                    target_world_x = wx;
                    target_world_y = wy;
                }
            }
        }

        draw_marker:
        {
            int tx = target_world_x + cam_x;
            int ty = target_world_y + cam_y;

            draw_text_gl("[ ]", tx + 2, ty + 7, COLOR_TEXT_DIMWHITE);
        }

        //   AoE overlay (spells)
        if (selected == MAGIC && aoe_size > 0) {

            int center_tile_x = target_world_x / TILE_SIZE;
            int center_tile_y = target_world_y / TILE_SIZE;

            for (int dy = -aoe_size; dy <= aoe_size; dy++) {
                for (int dx = -aoe_size; dx <= aoe_size; dx++) {

                    int dist = abs(dx) + abs(dy);
                    if (dist > aoe_size)
                        continue;

                    int wx = (center_tile_x + dx) * TILE_SIZE;
                    int wy = (center_tile_y + dy) * TILE_SIZE;

                    int sx = wx + cam_x;
                    int sy = wy + cam_y;

                    draw_rect_gl(sx, sy, TILE_SIZE, TILE_SIZE, COLOR_AOE_REDOVERLAY);
                }
            }
        }
    }

    //   ITEM targeting (single tile)
    else if (selected == ITEM) {
        draw_rect_gl(px_screen, py_screen, TILE_SIZE, TILE_SIZE, marker);
    }
}

TargetResult get_unit_in_direction(GameState* state, int px, int py, Direction dir, Waffe* weapon) {
    TargetResult result = { NULL, false, false, -1 };
    int closest_distance = 9999;

    if (!weapon) return result;

    uint8_t rangeMin, rangeMax;

    // NOTE: diceType == 0 is reserved for dummy Waffe structs used to represent SPELL ranges.
    //       This ensures spells bypass terrain modifiers and use their raw rangeMin/rangeMax.
    //       Never define a real weapon with diceType == 0.
    if (weapon->diceType == 0) {
        // 🪄 Spell dummy → use raw spell range
        rangeMin = weapon->rangeMin;
        rangeMax = weapon->rangeMax;
    } else {
        // ⚔️ Normal weapon → apply terrain modifiers
        TerrainType terrain = get_tile_terrain(state, px, py);
        int darknessRadius = get_darkness_radius();
        get_effective_weapon_range(state->player, terrain, darknessRadius, &rangeMin, &rangeMax);

    }

    // 🔍 Check enemy units
    for (int i = 0; i < state->enemy_count; i++) {
        Unit* unit = &state->enemy_units[i];
        Kaempfer* k = &state->enemies[i];

        if (!unit || !unit->movement || is_poisoned_ptr(unit->movement)) continue;
        if (!unit->kaempfer_ptr || is_poisoned_ptr(unit->kaempfer_ptr) || k->istTot) continue;

        int tx = unit->movement->logical_x;
        int ty = unit->movement->logical_y;
        int dx = tx - px;
        int dy = ty - py;
        int distance = abs(dx) + abs(dy);

        if (distance < rangeMin || distance > rangeMax) continue;
        if (rangeMax == 1 && abs(dx) == 1 && abs(dy) == 1) continue;

        bool matches = false;
        switch (dir) {
            case UP:         matches = (dx == 0 && dy < 0); break;
            case DOWN:       matches = (dx == 0 && dy > 0); break;
            case LEFT:       matches = (dy == 0 && dx < 0); break;
            case RIGHT:      matches = (dy == 0 && dx > 0); break;
            case UP_LEFT:    matches = (dx < 0 && dy < 0); break;
            case UP_RIGHT:   matches = (dx > 0 && dy < 0); break;
            case DOWN_LEFT:  matches = (dx < 0 && dy > 0); break;
            case DOWN_RIGHT: matches = (dx > 0 && dy > 0); break;
            default: break;
        }

        if (matches && distance < closest_distance) {
            closest_distance = distance;
            result.unit = unit;
            result.isBoss = false;
            result.isVendor = false;
            result.index = i;
        }
    }

    // 🔍 Check boss units
    for (int i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];
        Unit* unit = &boss->unit;
        Kaempfer* k = boss->unit.kaempfer_ptr;

        if (!boss->active || !unit || !unit->movement || is_poisoned_ptr(unit->movement)) continue;
        if (!k || is_poisoned_ptr(k) || k->istTot) continue;

        int tx = unit->movement->logical_x;
        int ty = unit->movement->logical_y;
        int dx = tx - px;
        int dy = ty - py;
        int distance = abs(dx) + abs(dy);

        if (distance < rangeMin || distance > rangeMax) continue;
        if (rangeMax == 1 && abs(dx) == 1 && abs(dy) == 1) continue;

        bool matches = false;
        switch (dir) {
            case UP:         matches = (dx == 0 && dy < 0); break;
            case DOWN:       matches = (dx == 0 && dy > 0); break;
            case LEFT:       matches = (dy == 0 && dx < 0); break;
            case RIGHT:      matches = (dy == 0 && dx > 0); break;
            case UP_LEFT:    matches = (dx < 0 && dy < 0); break;
            case UP_RIGHT:   matches = (dx > 0 && dy < 0); break;
            case DOWN_LEFT:  matches = (dx < 0 && dy > 0); break;
            case DOWN_RIGHT: matches = (dx > 0 && dy > 0); break;
            default: break;
        }

        if (matches && distance < closest_distance) {
            closest_distance = distance;
            result.unit = unit;
            result.isBoss = true;
            result.isVendor = false;
            result.index = i;
        }
    }

    // 🔍 Check vendor units
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        Unit* unit = &npc->unit;
        Kaempfer* k = &npc->npc;

        if (!npc->active || npc->type != INTERACTABLE_VENDOR) continue;
        if (!unit || !unit->movement || is_poisoned_ptr(unit->movement)) continue;
        if (!k || is_poisoned_ptr(k) || k->istTot) continue;

        int tx = unit->movement->logical_x;
        int ty = unit->movement->logical_y;
        int dx = tx - px;
        int dy = ty - py;
        int distance = abs(dx) + abs(dy);

        if (distance < rangeMin || distance > rangeMax) continue;
        if (rangeMax == 1 && abs(dx) == 1 && abs(dy) == 1) continue;

        bool matches = false;
        switch (dir) {
            case UP:         matches = (dx == 0 && dy < 0); break;
            case DOWN:       matches = (dx == 0 && dy > 0); break;
            case LEFT:       matches = (dy == 0 && dx < 0); break;
            case RIGHT:      matches = (dy == 0 && dx > 0); break;
            case UP_LEFT:    matches = (dx < 0 && dy < 0); break;
            case UP_RIGHT:   matches = (dx > 0 && dy < 0); break;
            case DOWN_LEFT:  matches = (dx < 0 && dy > 0); break;
            case DOWN_RIGHT: matches = (dx > 0 && dy > 0); break;
            default: break;
        }

        if (matches && distance < closest_distance) {
            closest_distance = distance;
            result.unit = unit;
            result.isBoss = false;
            result.isVendor = true;
            result.index = i;
        }
    }

    return result;
}

// Used for enum-based menus like combat; Manual name mangling
bool update_menu_selection_enum(MenuOption* selected_index, MenuOption new_index) {
    if (*selected_index != new_index) {
        *selected_index = new_index;
        play_sound("nav");
        return true;
    }
    return false;
}
// Used for int-based submenus like item/magic
bool update_menu_selection_int(int* selected_index, int new_index) {
    if (*selected_index != new_index) {
        *selected_index = new_index;
        play_sound("nav");
        return true;
    }
    return false;
}
// C11 _Generic macro to mimic C++-style function overloading.
#define update_menu_selection(selected_index, new_index) \
_Generic(*(selected_index),                          \
enum MenuOption: update_menu_selection_enum,     \
            default:         update_menu_selection_int       \
)((selected_index), (new_index))

void handle_menu_input(GameState* state, InputManager* input, GameStateManager* manager) {

    Kaempfer* player_ptr = state->player;

    // 🔁 Submenu routing
    if (state->submenu_state.active) {
        if (state->submenu_state.selecting_spell_level) {
            handle_spell_level_selection_input_im(state, input);
        } else {
            handle_submenu_input_im(state, input);
        }
        return;
    }

    // 🔁 General menu routing
    switch (state->menu_state) {
        case MENU_ITEM:     handle_item_submenu_input_im(state, input); return;
        case MENU_MAGIC:    handle_magic_submenu_input_im(state, input); return;
        case MENU_EQUIP:    handle_equip_menu_input_im(state, input); return;
        case MENU_ARMOUR:   handle_armour_equip_input_im(state, input); return;
        case MENU_VENDOR:   handle_vendor_menu_input_im(state, input, manager); return;
        case MENU_SHOP:     handle_shop_menu_input_im(state, input); return;
        case MENU_SELL:     handle_sell_menu_input_im(state, input); return;
        case MENU_BACKPACK: handle_backpack_menu_input_im(state, input, manager); return;
        case MENU_QUESTION: handle_question_input_im(state, input); return;
        case MENU_DIALOG:   handle_dialog_input_im(state, input); return;
        default: break;
    }

    // 🔹 Open combat menu
    if (state->menu_state == MENU_CLOSED && input->space.justPressed) {

        Uint32 now = g_frame_time.ticks;
        if (state->menu_reopen_blocked && now < state->menu_reopen_blocked_until) {
            return;
        }
        state->menu_reopen_blocked = false;

        play_sound(SOUND_OPEN);

        if (state->active_interactable_index != -1) {
            state->menu_state = MENU_MAIN;
            start_main_menu(state);
        } else {
            state->menu_state = MENU_ACTIVE;
        }

        selected = ATTACK;

        Direction dir = state->player_moved_since_last_target ? state->facing : state->last_target_dir;
        update_target_dir(state, dir);
        return;
    }

    // 🔹 Combat menu navigation
    if (state->menu_state == MENU_ACTIVE) {
        int dir;
        if (InputManager_Direction(input, &dir)) {
            switch (dir) {
                case UP:    update_menu_selection(&selected, ATTACK); break;
                case LEFT:  update_menu_selection(&selected, MAGIC);  break;
                case RIGHT: update_menu_selection(&selected, ITEM);   break;
                case DOWN:  update_menu_selection(&selected, SNIPE);  break;
                default: break;
            }
        } else if (input->space.justPressed) {
            if (selected == ITEM) {
                play_sound(SOUND_CONFIRM);
                open_item_submenu(state);
                return;
            }
            if (selected == MAGIC) {
                play_sound(SOUND_CONFIRM);
                open_magic_submenu(state);
                return;
            }

            bool requires_cooldown = (selected == ATTACK || selected == SNIPE);
            if (requires_cooldown && !is_attack_cooldown_ready(player_ptr)) {
                trigger_error_feedback(state, "Action on Cooldown!!");
                return;
            }

            if (selected != MAGIC && state->targeting_mode == TARGETING_NONE) {
                active_action = selected;
                state->combat_selected_action = selected;
                state->targeting_mode = TARGETING_NONE;
                state->menu_state = TARGETING;

                Direction dir2 = state->player_moved_since_last_target ? state->facing : state->last_target_dir;
                update_target_dir(state, dir2);

                play_sound(SOUND_CONFIRM);
            }
        } else if (input->escape.justPressed) {
            reset_combat_state(state);
            state->menu_state = MENU_CLOSED;
            state->last_target_dir = state->facing;
            state->player_moved_since_last_target = false;
        }
        return;
    }

    // 🔹 Targeting input
    if (state->menu_state == TARGETING) {
        int dir;
        if (InputManager_Direction(input, &dir)) {
            update_target_dir(state, dir);
            return;
        }

        if (input->space.justPressed || input->enter.justPressed) {
            MenuOption action = state->combat_selected_action;
            TargetResult target;

            int px = state->player_unit.movement->logical_x;
            int py = state->player_unit.movement->logical_y;
            Direction facing = get_target_dir(state);

            if (state->targeting_mode == TARGETING_SPELL) {
                if (!state->selected_spell_effect) {
                    trigger_error_feedback(state, "Spell targeting aborted — missing effect.");
                    state->menu_state = MENU_CLOSED;
                    state->combat_selected_action = MENU_NONE;
                    return;
                }

                Spell* spell = &state->active_spell_definition;

                // 🪄 Dummy weapon for spell range (diceType = 0 marks it as a spell)
                Waffe dummy_range = {
                    .rangeMin = spell->rangeMin,
                    .rangeMax = spell->rangeMax,
                    .diceType = 0
                };

                target = get_unit_in_direction(state, px, py, facing, &dummy_range);

            } else {
                Waffe* weapon = get_equipped_weapon(state->player);
                target = get_unit_in_direction(state, px, py, facing, weapon);
            }

            Unit* target_unit = target.unit;
            state->selected_target_is_vendor = target.isVendor;
            state->selected_target_is_boss = target.isBoss;
            state->selected_target_index = target.index;

            if (!target_unit || !target_unit->kaempfer_ptr || target_unit->kaempfer_ptr->istTot) {
                trigger_error_feedback(state, "No valid enemy in range.");
                reset_combat_state(state);
                state->menu_state = MENU_CLOSED;
                state->menu_reopen_blocked = true;
                state->menu_reopen_blocked_until = g_frame_time.ticks + 500;
                state->last_target_dir = state->facing;
                state->player_moved_since_last_target = false;
                return;
            }

            state->last_target_dir = facing;
            state->player_moved_since_last_target = false;

            if (state->targeting_mode == TARGETING_SPELL) {
                Spell* spell = &state->active_spell_definition;
                int tx = target_unit->movement->logical_x;
                int ty = target_unit->movement->logical_y;
                int dist = abs(tx - px) + abs(ty - py);

                if (dist < spell->rangeMin || dist > spell->rangeMax) {
                    trigger_error_feedback(state, "Spell targeting failed — target out of range.");
                    return;
                }

                bool success = state->selected_spell_effect(state, player_ptr, spell->level, tx, ty);
                int spell_index = state->submenu_state.selected_spell_index;
                state->player->spellCooldowns[spell_index] = get_spell_cooldown(state->player, spell->level);

                if (success) {
                    state->action_confirmed = true;
                    state->target_confirm_requested = true;
                    state->menu_state = MENU_CLOSED;
                    state->combat_selected_action = MENU_NONE;
                    state->targeting_mode = TARGETING_NONE;
                    play_sound(SOUND_CONFIRM);
                } else {
                    trigger_error_feedback(state, "Spell failed.");
                }
                return;
            }

            if (action == SNIPE) {
                state->menu_state = ZONE_SELECTING;
                reset_zone_input_digits();
                state->action_confirmed = false;
                state->target_confirm_requested = false;
                play_sound(SOUND_CONFIRM);
            } else {
                state->action_confirmed = true;
                state->target_confirm_requested = true;
                play_sound(SOUND_CONFIRM);
            }
        } else if (input->escape.justPressed) {
            trigger_error_feedback(state, "Targeting canceled");
            reset_combat_state(state);
            state->menu_state = MENU_CLOSED;
            state->last_target_dir = state->facing;
            state->player_moved_since_last_target = false;
        }
        return;
    }

    // 🔹 Zone selection (used for SNIPE)
    if (state->menu_state == ZONE_SELECTING) {
        if (input->escape.justPressed) {
            trigger_error_feedback(state, "Snipe canceled");
            reset_combat_state(state);
            reset_zone_input_digits();
            state->menu_state = MENU_CLOSED;
            state->last_target_dir = state->facing;
            state->player_moved_since_last_target = false;
            return;
        }

        // Digit entry via InputManager
        for (int d = 0; d <= 9; ++d) {
            if (input->digits[d].justPressed && zone_input_digits[1] == -1) {
                if (zone_input_digits[0] == -1) zone_input_digits[0] = d;
                else zone_input_digits[1] = d;
                play_sound("nav");
                return;
            }
        }

        if (input->enter.justPressed || input->space.justPressed) {
            int zone_id = get_zone_input_value();
            if (zone_id >= 0 && zone_id < TZ_COUNT) {
                state->zone_selected = zone_id;
                state->action_confirmed = true;
                state->target_confirm_requested = true;
                reset_zone_input_digits();
                state->player_moved_since_last_target = false;
                play_sound(SOUND_CONFIRM);
            } else {
                trigger_error_feedback(state, "Invalid zone ID.");
                reset_zone_input_digits();
            }
        }
        return;
    }
}

void handle_submenu_input_im(GameState* state, InputManager* input) {
    switch (state->submenu_state.current_submenu) {
        case MENU_ITEM:  handle_item_submenu_input_im(state, input); break;
        case MENU_MAGIC: handle_magic_submenu_input_im(state, input); break;
        default: break;
    }
}

// Helper: navigation via InputManager
void handle_submenu_navigation_im(int* sel, InputManager* input) {
    // LEFT
    if (input->a.justPressed || input->left.justPressed) {
        update_menu_selection(sel, 1);
    }
    // DOWN
    else if (input->s.justPressed || input->down.justPressed) {
        update_menu_selection(sel, 3);
    }
    // UP
    else if (input->w.justPressed || input->up.justPressed) {
        update_menu_selection(sel, 0);
    }
    // RIGHT
    else if (input->d.justPressed || input->right.justPressed) {
        update_menu_selection(sel, 2);
    }
}


// 🔧 Item submenu input (InputManager version, corrected)
void handle_item_submenu_input_im(GameState* state, InputManager* input) {
    int* sel = &state->submenu_state.selected_index;

    // 🔁 Navigation input (via helper)
    handle_submenu_navigation_im(sel, input);

    // ✅ Confirm selection
    if (input->space.justPressed || input->enter.justPressed) {

        Uint32 now = g_frame_time.ticks;
        // ⏳ Debounce: ignore confirm only if pressed too soon after opening
        if (now - state->item_menu_opened_at < 200) {
            return;
        }

        play_sound(SOUND_CONFIRM);

        switch (state->submenu_state.options[*sel]) {
            case USE:
                state->menu_usage_mode = ITEM_MODE_USE;
                state->submenu_state.active = false;
                state->menu_state = MENU_BACKPACK;
                state->backpack_menu_opened_at   = g_frame_time.ticks;
                break;

            case ITEM_EQUIP:
                state->submenu_state.active = false;
                start_equip_menu(state);
                break;

            case DISCARD:
                state->menu_usage_mode = ITEM_MODE_DISCARD;
                state->submenu_state.active = false;
                state->menu_state = MENU_BACKPACK;
                state->backpack_menu_opened_at   = g_frame_time.ticks;
                break;

            case GIVE: {
                int idx = state->active_interactable_index;

                if (idx < 0 || idx >= MAX_INTERACTABLES) {
                    trigger_error_feedback(state, "You can't give items to this.");
                    return;
                }

                InteractableNPC* npc = &state->interactables[idx];
                //InteractableNPC* npc = &state->interactables[state->active_interactable_index];
                //BUG runtime error: index -1 out of bounds for type 'InteractableNPC [32]' ?

                if (npc->type != INTERACTABLE_CONTAINER) {
                    trigger_error_feedback(state, "No container nearby.");
                    return;
                }

                int chest_index = npc->unit.kaempfer_ptr->id - 192;
                if (chest_index < 0 || chest_index >= MAX_LOOT_CONTAINERS) {
                    trigger_error_feedback(state, "Invalid chest reference.");
                    return;
                }

                LootContainer* chest = &state->loot_containers[chest_index];

                if (!chest->is_open) {
                    trigger_error_feedback(state, "Chest is closed.");
                    return;
                }

                if (npc->inventory_count >= 1) {
                    trigger_error_feedback(state, "Chest is already full.");
                    return;
                }

                if (state->backpack_count <= 0) {
                    trigger_error_feedback(state, "You have nothing to give.");
                    return;
                }

                // ✅ Switch to backpack menu for item selection
                state->menu_usage_mode = ITEM_MODE_GIVE;
                state->submenu_state.active = false;
                state->menu_state = MENU_BACKPACK;
                state->submenu_state.selected_index = 0;
                state->backpack_menu_opened_at   = g_frame_time.ticks;
                break;
            }

            default:
                break;
        }
    }

    // ❌ Cancel submenu
    if (input->escape.justPressed) {
        reset_combat_state(state);
        state->menu_state = MENU_ACTIVE;
        state->submenu_state.active = false;
    }
}

void handle_magic_submenu_input_im(GameState* state, InputManager* input) {
    int* sel = &state->submenu_state.selected_index;

    // 🔁 Navigation input (via helper)
    handle_submenu_navigation_im(sel, input);

    // ✅ Confirm selection
    if (input->space.justPressed || input->enter.justPressed) {
        int index = *sel;
        if (index < 0 || index >= SPELL_COUNT) {
            trigger_error_feedback(state, "Invalid spell slot.");
            return;
        }
        Spell* spell = &state->player->spells[index];
        if (spell->type == SPELL_NONE || !spell->name) {
            trigger_error_feedback(state, "No spell assigned to this slot.");
            return;
        }
        if (!state->player->isCaster) {
            trigger_error_feedback(state, "This unit cannot cast spells.");
            return;
        }
        if (state->player->spellCooldowns[index] > 0) {
            trigger_error_feedback(state, "Spell is on cooldown!");
            return;
        }

        // 🧼 Reset previous spell state
        state->combat_selected_action = MENU_NONE;
        state->selected_spell_effect = NULL;
        state->active_spell_definition.type = SPELL_NONE;
        state->targeting_mode = TARGETING_NONE;

        play_sound(SOUND_CONFIRM);

        selected = MENU_NONE;
        state->submenu_state.selecting_spell_level = true;
        state->submenu_state.selected_spell_index = index;
        state->submenu_state.selected_spell_level = 1;
        state->submenu_state.current_submenu = MENU_MAGIC_LEVEL_SELECT;
    }

    // ❌ Cancel submenu
    if (input->escape.justPressed) {
        reset_combat_state(state);
        state->menu_state = MENU_ACTIVE;
        state->submenu_state.active = false;
        state->combat_selected_action = MENU_NONE;
        state->selected_spell_effect = NULL;
        state->active_spell_definition.type = SPELL_NONE;
        state->targeting_mode = TARGETING_NONE;
    }
}

// 🔧 Open item submenu
void open_item_submenu(GameState* state) {
    state->menu_state = MENU_ITEM;
    state->submenu_state.active = true;
    state->submenu_state.selected_index = 0;
    state->submenu_state.current_submenu = MENU_ITEM;

    state->submenu_state.options[0] = USE;
    state->submenu_state.options[1] = GIVE;
    state->submenu_state.options[2] = ITEM_EQUIP;
    state->submenu_state.options[3] = DISCARD;

    state->item_menu_opened_at = g_frame_time.ticks;
}

// 🔧 Open magic submenu
void open_magic_submenu(GameState* state) {
    // 🧼 Reset any lingering spell state to avoid accidental reuse
    state->combat_selected_action = MENU_NONE;
    state->selected_spell_effect = NULL;
    state->active_spell_definition.type = SPELL_NONE;
    state->targeting_mode = TARGETING_NONE;

    selected = MENU_NONE;  // 🧼 Clear stale combat menu selection

    // 🎯 Initialize magic menu
    state->menu_state = MENU_MAGIC;
    state->submenu_state.active = true;
    state->submenu_state.selected_index = 0;
    state->submenu_state.current_submenu = MENU_MAGIC;

    state->submenu_state.options[0] = SPELL_SLOT_1;
    state->submenu_state.options[1] = SPELL_SLOT_2;
    state->submenu_state.options[2] = SPELL_SLOT_3;
    state->submenu_state.options[3] = SPELL_SLOT_4;
}

void handle_spell_level_selection_input_im(GameState* state, InputManager* input) {
    int* level = &state->submenu_state.selected_spell_level;
    int max_level = state->player->maxSpellLevel;

    // LEFT (decrease level)
    if (input->a.justPressed || input->left.justPressed) {
        if (*level > 1) {
            (*level)--;
            play_sound(SOUND_CONFIRM);
        }
    }

    // RIGHT (increase level)
    if (input->d.justPressed || input->right.justPressed) {
        if (*level < max_level) {
            (*level)++;
            play_sound(SOUND_CONFIRM);
        } else {
            trigger_error_feedback(state, "Spell level too high for this caster.");
        }
    }

    // CONFIRM
    if (input->space.justPressed || input->enter.justPressed) {
        int index = state->submenu_state.selected_spell_index;
        Spell* base_spell = &state->player->spells[index];

        if (base_spell->type == SPELL_NONE || !base_spell->name) {
            trigger_error_feedback(state, "No spell assigned to this slot.");
            return;
        }
        if (state->player->spellCooldowns[index] > 0) {
            trigger_error_feedback(state, "Spell is on cooldown!");
            return;
        }
        if (*level > max_level) {
            trigger_error_feedback(state, "You cannot cast spells above your level.");
            return;
        }

        Spell spell = get_spell_definition(base_spell->type, *level);
        SpellEffectFn effect = get_spell_effect(spell.type);
        if (!effect) {
            trigger_error_feedback(state, "Spell effect not implemented.");
            return;
        }

        state->active_spell_definition = spell;
        state->selected_spell_effect = effect;
        state->combat_selected_action = SPELL_SLOT_1 + index;
        state->targeting_mode = TARGETING_SPELL;
        state->menu_state = TARGETING;
        selected = MAGIC;

        state->submenu_state.selecting_spell_level = false;
        state->submenu_state.active = false;

        play_sound(SOUND_CONFIRM);
    }

    // CANCEL
    if (input->escape.justPressed) {
        reset_combat_state(state);
        state->submenu_state.selecting_spell_level = false;
        state->submenu_state.current_submenu = MENU_MAGIC;
        state->selected_spell_effect = NULL;
        state->active_spell_definition.type = SPELL_NONE;
        state->combat_selected_action = MENU_NONE;
        state->targeting_mode = TARGETING_NONE;
        selected = MAGIC;
    }
}

void reset_combat_state(GameState* state) {
    state->combat_selected_action = MENU_NONE;
    state->targeting_mode = TARGETING_NONE;
    state->selected_spell_effect = NULL;
    state->active_spell_definition.type = SPELL_NONE;
    state->action_confirmed = false;
    state->target_confirm_requested = false;
    state->selected_target_is_vendor = false;  // ✅ Clear vendor targeting

    state->submenu_state.active = false;
    state->submenu_state.selecting_spell_level = false;
    state->submenu_state.current_submenu = MENU_CLOSED;
    state->submenu_state.selected_spell_index = -1;
    state->submenu_state.selected_spell_level = 1;

    reset_zone_input_digits();  // Optional: clear zone input if used
}



//  main_menu.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "main_menu.h"
#include "frame_time.h"
#include "game_init.h"
#include "menu_render.h"
#include "dialog_box.h"
#include "SDL.h"
#include "sprite_draw.h"

void start_main_menu(GameState* state) {

    state->main_menu_opened_at = g_frame_time.ticks;

    state->menu_state = MENU_MAIN;
    state->main_menu.active = true;
    state->main_menu.selected_index = 0;

    state->main_menu.options[0] = TALK;
    state->main_menu.options[1] = MAGIC;
    state->main_menu.options[2] = ITEM;
    state->main_menu.options[3] = SEARCH;
}

static void handle_loot_container_interaction(GameState* state, InteractableNPC* npc) {

    play_sound("door");  // Chest opens

    if (npc->inventory_count > 0) {
        Item* item = &npc->inventory[0];
        show_dialog(state, "HERO opens the Chest!");

        if (item->type == ITEM_TYPE_NONE) {
            play_sound("mysterious");
            show_dialog(state, "Nothing is found.");
        } else if (hero_has_backpack_space(state)) {
            add_item_to_backpack(state, item);
            play_sound("found");
            show_dialogf(state, "HERO discovers a %s!", item->name);

            npc->inventory_count = 0;
            npc->interacted = true;

            int chest_index = npc->unit.kaempfer_ptr->id - 192;
            if (chest_index >= 0 && chest_index < MAX_LOOT_CONTAINERS) {
                state->loot_containers[chest_index].is_open = true;
            }
        } else {
            play_sound("mysterious");
            show_dialogf(state, "HERO discovers a %s! But can't carry it!", item->name);
        }
    } else {
        play_sound("mysterious");
        show_dialog(state, "You search the area but find nothing...");
    }

    state->submenu_state.active = false;
    state->submenu_state.current_submenu = MENU_CLOSED;
}

static void handle_game_console_interaction(GameState* state, InteractableNPC* npc) {

    int chest_index = npc->unit.kaempfer_ptr->id - 192;
    if (chest_index < 0 || chest_index >= MAX_LOOT_CONTAINERS) {
        // Fallback: treat as normal chest if mapping fails
        handle_loot_container_interaction(state, npc);
        return;
    }

    LootContainer* lc = &state->loot_containers[chest_index];

    if (npc->inventory_count > 0) {
        Item* item = &npc->inventory[0];

        play_sound("heal");
        if (item->type == ITEM_TYPE_CARTRIDGE) {
            show_dialog(state, "A Hyperwurm Cartridge is inserted.");
        } else {
            show_dialog(state, "The console contains something unexpected...");
        }

        if (hero_has_backpack_space(state)) {
            add_item_to_backpack(state, item);
            play_sound("found");
            show_dialogf(state, "HERO obtains a %s!", item->name);

            npc->inventory_count = 0;
            lc->is_open = true;
        } else {
            play_sound("mysterious");
            show_dialogf(state, "HERO discovers a %s! But can't carry it!", item->name);
        }

    } else {
        play_sound("mysterious");
        show_dialog(state, "The console has no cartridge inserted.");
    }

    state->submenu_state.active = false;
    state->submenu_state.current_submenu = MENU_CLOSED;
}

static void handle_chess_table_interaction(GameState* state,
                                           InteractableNPC* npc,
                                           GameStateManager* manager) {

    (void)npc;

    // Launch chess mini‑game
    launch_chess_intro(manager);

    // Close menu
    state->submenu_state.active = false;
    state->submenu_state.current_submenu = MENU_CLOSED;
}

void handle_main_menu_input(GameState* state,
                            SDL_Keycode key,
                            GameStateManager* manager) {

    int* sel = &state->main_menu.selected_index;

    // ⏳ Debounce confirmation input
    Uint32 now = g_frame_time.ticks;
    if ((key == SDLK_SPACE || key == SDLK_RETURN) &&
        now - state->main_menu_opened_at < 200) {
        return;
    }

    switch (key) {

        // LEFT
        case SDLK_a:
        case SDLK_LEFT:
            update_menu_selection_int(sel, 1);
            break;

        // DOWN
        case SDLK_s:
        case SDLK_DOWN:
            update_menu_selection_int(sel, 3);
            break;

        // UP
        case SDLK_w:
        case SDLK_UP:
            update_menu_selection_int(sel, 0);
            break;

        // RIGHT
        case SDLK_d:
        case SDLK_RIGHT:
            update_menu_selection_int(sel, 2);
            break;

        // CONFIRM
        case SDLK_SPACE:
        case SDLK_RETURN: {

            int idx = state->active_interactable_index;
            if (idx < 0 || idx >= MAX_INTERACTABLES) {
                state->menu_state = MENU_CLOSED;
                return;
            }

            InteractableNPC* npc = &state->interactables[idx];
            if (!npc->active) {
                state->menu_state = MENU_CLOSED;
                return;
            }

            switch (state->main_menu.options[*sel]) {

                // 🗣 TALK
                case TALK:
                    if (npc->type == INTERACTABLE_VENDOR) {
                        show_dialog(state, "The vendor squints at you, then nods.");
                        start_vendor_menu(state);
                    } else {

                        int chest_index = npc->unit.kaempfer_ptr->id - 192;

                        if (chest_index >= 0 && chest_index < MAX_LOOT_CONTAINERS) {
                            LootContainer* lc = &state->loot_containers[chest_index];

                            if (lc->type == LOOT_TYPE_GAME_CONSOLE) {
                                show_dialog(state, "It emits an electronic hum, but does not answer.");
                            }
                            else if (lc->type == LOOT_TYPE_CHESS_TABLE) {
                                show_dialog(state, "You talk to the chess table... maybe you should sit and play instead?");
                            }
                            else {
                                show_dialog(state, "You talk to the chest. It does not respond.");
                            }

                        } else {
                            show_dialog(state, "You talk to the object. It remains silent.");
                        }
                    }
                    break;

                // ✨ MAGIC
                case MAGIC:
                    open_magic_submenu(state);
                    break;

                // 🎒 ITEM
                case ITEM:
                    open_item_submenu(state);
                    break;

                // 🔍 SEARCH
                case SEARCH:

                    // Only containers have loot
                    if (npc->type == INTERACTABLE_CONTAINER) {

                        if (!npc->unit.kaempfer_ptr) {
                            handle_loot_container_interaction(state, npc);
                            break;
                        }

                        int chest_index = npc->unit.kaempfer_ptr->id - 192;
                        if (chest_index < 0 || chest_index >= MAX_LOOT_CONTAINERS) {
                            handle_loot_container_interaction(state, npc);
                            break;
                        }

                        LootContainer* lc = &state->loot_containers[chest_index];

                        if (lc->type == LOOT_TYPE_GAME_CONSOLE) {
                            handle_game_console_interaction(state, npc);
                        }
                        else if (lc->type == LOOT_TYPE_CHESS_TABLE) {
                            handle_chess_table_interaction(state, npc, manager);
                        }
                        else {
                            handle_loot_container_interaction(state, npc);
                        }

                        break;
                    }

                    // ⭐ Fallback for NPCs or non-container objects
                    play_sound("mysterious");
                    show_dialog(state, "What are you doing?");
                    break;

                default:
                    break;
            }
            break;
        }

        case SDLK_ESCAPE:
            state->menu_state = MENU_CLOSED;
            state->main_menu.active = false;
            break;
    }
}

void draw_main_menu_ui(GameState* state, int cx, int cy) {

    const int spacing_x = 24;
    const int spacing_y = 12;
    const int menu_offset_x = 24;

    int adjusted_cx = cx + menu_offset_x;

    const int offset_x[] = { 0, -spacing_x, spacing_x, 0 };
    const int offset_y[] = { -spacing_y, 0, 0, spacing_y };

    int selected = state->main_menu.selected_index;

    MenuSpriteInfo main_menu_sprites[] = {
        {4, 5, 2},  // TALK
        {6, 7, 3},  // MAGIC
        {8, 9, 4},  // ITEM
        {10, 11, 5} // SEARCH

    };

    for (int i = 0; i < 4; i++) {
        int mx = adjusted_cx + offset_x[i];
        int my = cy + offset_y[i];

        bool is_selected = (i == selected);
        MenuSpriteInfo info = main_menu_sprites[i];
        int frame = get_frame(info, is_selected);

        draw_sprite_gl(commands_sheet, frame, mx, my, false);
    }

    MenuSpriteInfo selected_info = main_menu_sprites[selected];
    if (selected_info.text_frame != -1) {
        int label_x = adjusted_cx + 60;
        int label_y = cy + 0;
        draw_sprite_gl(commands_sheet, selected_info.text_frame, label_x, label_y, true);
    }
}

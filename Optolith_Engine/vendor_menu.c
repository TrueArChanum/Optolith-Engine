
//  vendor_menu.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "vendor_menu.h"
#include "OpenGL_context.h"
#include "frame_time.h"
#include "game_init.h"
#include "menu_render.h"
#include "sprite_draw.h"
#include "ClankerGameState.h"
#include "SlotMachineGameState.h"

// 🧾 Dynamic vendor title
static const char* get_vendor_title(VendorType type) {
    switch (type) {
        case VENDOR_TYPE_WEAPON:    return "Weapon Vendor";
        case VENDOR_TYPE_ARMOUR:    return "Armour Vendor";
        case VENDOR_TYPE_ALCHEMIST: return "Potion Vendor";
        default: return "Vendor";
    }
}

void start_vendor_menu(GameState* state) {

    int idx = state->active_interactable_index;
    if (idx < 0 || idx >= MAX_INTERACTABLES) {
        state->menu_state = MENU_CLOSED; // or whatever enum means “no menu”
        state->vendor_menu.active = false;
        return;
    }

    state->menu_state = MENU_VENDOR;
    state->vendor_menu.active = true;
    state->vendor_menu.selected_index = 0;

    state->vendor_menu.options[0] = OPTION_BUY;
    state->vendor_menu.options[1] = OPTION_DEAL;
    state->vendor_menu.options[2] = OPTION_SELL;
    state->vendor_menu.options[3] = OPTION_STOCK;

    state->vendor_menu_opened_at = g_frame_time.ticks;
}

void handle_vendor_menu_input_im(GameState* state, InputManager* input, GameStateManager* manager) {
    // 🛡️ Guard: auto-close if vendor is invalid or inactive
    int idx = state->active_interactable_index;
    if (idx < 0 || idx >= MAX_INTERACTABLES) {
        state->menu_state = MENU_CLOSED;
        state->vendor_menu.active = false;
        return;
    }
    InteractableNPC* npc = &state->interactables[idx];
    if (!npc->active) {
        state->menu_state = MENU_CLOSED;
        state->vendor_menu.active = false;
        return;
    }

    int* sel = &state->vendor_menu.selected_index;

    // ⏳ Debounce confirm input
    Uint32 now = g_frame_time.ticks;
    if ((input->space.justPressed || input->enter.justPressed) &&
        now - state->vendor_menu_opened_at < 200) {
        return;
        }

        // 🔁 Navigation input
        if (input->a.justPressed || input->left.justPressed) {
            update_menu_selection_int(sel, 1);   // LEFT
        }
        else if (input->s.justPressed || input->down.justPressed) {
            update_menu_selection_int(sel, 3);   // DOWN
        }
        else if (input->w.justPressed || input->up.justPressed) {
            update_menu_selection_int(sel, 0);   // UP
        }
        else if (input->d.justPressed || input->right.justPressed) {
            update_menu_selection_int(sel, 2);   // RIGHT
        }

        // ✅ Confirm selection
        if (input->space.justPressed || input->enter.justPressed) {
            switch (state->vendor_menu.options[*sel]) {
                case OPTION_BUY:  start_shop_menu(state, true); break;
                case OPTION_SELL: start_shop_menu(state, false); break;

                case OPTION_DEAL: {    // Initialize "SlotMachine mini_game"
                    GameStateInterface* slot = create_slot_machine_game_state(
                        &slotmachine2_cfg,
                        tex_symbols,
                        tex_chassis,
                        tex_lever,
                        tex_currency,
                        state->player
                    );
                    push_state(manager, slot);
                    break;
                }

                case OPTION_STOCK: {    // Initialize "Clanker Coin mini_game"
                    GameStateInterface* mini_game =
                    create_clanker_game_state(g_ctx.tex_goldpile, state->player);
                    push_state(manager, mini_game);
                    break;
                }

                default: break;
            }
        }

        // ❌ Cancel vendor menu
        if (input->escape.justPressed) {
            state->menu_state = MENU_CLOSED;
            state->vendor_menu.active = false;
        }
}

void draw_vendor_menu(GameState* state, int cx, int cy) {

    int idx = state->active_interactable_index;
    if (idx < 0 || idx >= MAX_INTERACTABLES) return; // no active vendor

    InteractableNPC* npc = &state->interactables[state->active_interactable_index];

    if (!npc->active) return;

    const char* title = get_vendor_title(npc->vendor_type);

    draw_text_gl(title, cx - 40, cy - 70, COLOR_LIGHTGRAY);

    const int spacing_x = 24;
    const int spacing_y = 12;
    const int menu_offset_x = 24;

    int adjusted_cx = cx + menu_offset_x;

    const int offset_x[] = { 0, -spacing_x, spacing_x, 0 };
    const int offset_y[] = { -spacing_y, 0, 0, spacing_y };

    int selected = state->vendor_menu.selected_index;

    MenuSpriteInfo vendor_menu_sprites[] = {
        {46, 47, 23}, // BUY
        {48, 49, 24}, // DEAL
        {50, 51, 25}, // SELL
        {38, 39, 19}  // STOCK (was REPAIR) TODO change Name sprite from SAFE -> STOCK
    };

    for (int i = 0; i < 4; i++) {
        if (state->vendor_menu.options[i] == OPTION_NONE) continue;

        int mx = adjusted_cx + offset_x[i];
        int my = cy + offset_y[i];

        bool is_selected = (i == selected);
        MenuSpriteInfo info = vendor_menu_sprites[i];
        int frame = get_frame(info, is_selected);

        draw_sprite_gl(commands_sheet, frame, mx, my, false);
    }

    MenuSpriteInfo selected_info = vendor_menu_sprites[selected];
    if (selected_info.text_frame != -1) {
        int label_x = adjusted_cx + 60;
        int label_y = cy + 0;
        draw_sprite_gl(commands_sheet, selected_info.text_frame, label_x, label_y, true);
    }
}

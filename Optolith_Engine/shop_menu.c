
//  shop_menu.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shop_menu.h"
#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "log.h"
#include "shop_data.h"
#include "menu_render.h"
#include "sprite_draw.h"

static Item** get_vendor_inventory(VendorType type, int* out_count) {
    switch (type) {
        case VENDOR_TYPE_WEAPON:
            *out_count = get_weapon_inventory_count();
            return get_weapon_inventory();
        case VENDOR_TYPE_ARMOUR:
            *out_count = get_armour_inventory_count();
            return get_armour_inventory();
        case VENDOR_TYPE_ALCHEMIST:
            *out_count = get_potion_inventory_count();
            return get_potion_inventory();
        default:
            *out_count = get_weapon_inventory_count(); // Fallback
            return get_weapon_inventory();
    }
}

void start_shop_menu(GameState* state, bool buying) {
    if (buying) {
        state->menu_state = MENU_SHOP;
        state->shop_menu.selected_index = 0;
        state->shop_menu.scroll_offset = 0;
        state->shop_menu.item_count = 0;
        state->shop_menu.is_buying = true;
        state->shop_menu.active = true;

        // 🛡️ Guard: exit if no valid vendor
        int idx = state->active_interactable_index;
        if (idx < 0 || idx >= MAX_INTERACTABLES) {
            state->shop_menu.active = false;
            state->menu_state = MENU_CLOSED;
            return;
        }

        InteractableNPC* npc = &state->interactables[idx];

        int max = 0;
        Item** all_items = get_vendor_inventory(npc->vendor_type, &max);

        int inserted = 0;
        for (int i = 0; i < max && inserted < MAX_SHOP_ITEMS; i++) {
            if (all_items[i] && !all_items[i]->is_sold) {
                state->shop_menu.items[inserted++] = all_items[i];
            }
        }

        state->shop_menu.item_count = inserted;
    } else {
        state->menu_state = MENU_SELL;
        state->sell_menu.selected_index = 0;
        state->sell_menu.scroll_offset = 0;
        state->sell_menu.active = true;
    }
}

void handle_shop_menu_input_im(GameState* state, InputManager* input) {

    // 🛡️ Guard: auto-close if vendor is gone
    int idx = state->active_interactable_index;
    if (idx < 0 || idx >= MAX_INTERACTABLES) {
        state->shop_menu.active = false;
        state->menu_state = MENU_CLOSED; // or MENU_VENDOR if you want to bounce back
        return;
    }
    InteractableNPC* npc = &state->interactables[idx];
    if (!npc->active) {
        state->shop_menu.active = false;
        state->menu_state = MENU_CLOSED;
        return;
    }

    ShopMenu* menu = &state->shop_menu;
    Kaempfer* hero = state->player;

    // 🔁 Navigation
    if (input->s.justPressed || input->down.justPressed) {
        // Move DOWN
        if (menu->selected_index < menu->item_count - 1) {
            menu->selected_index++;

            if (menu->selected_index >= menu->scroll_offset + MAX_SHOP_DISPLAY) {
                menu->scroll_offset++;
            }

            play_sound("nav");
        }
    }
    else if (input->w.justPressed || input->up.justPressed) {
        // Move UP
        if (menu->selected_index > 0) {
            menu->selected_index--;

            if (menu->selected_index < menu->scroll_offset) {
                menu->scroll_offset--;
            }

            play_sound("nav");
        }
    }

    // ✅ Confirm purchase
    if (input->space.justPressed || input->enter.justPressed) {
        Item* item = menu->items[menu->selected_index];
        if (!item || item->is_sold) {
            play_sound("error");
            return;
        }

        if (hero->gold < item->price) {
            char msg[64];
            snprintf(msg, sizeof(msg), "Need %d gold for %s!", item->price, item->name);
            trigger_error_feedback(state, msg);
            return;
        }

        if (state->backpack_count >= MAX_BACKPACK_ITEMS) {
            trigger_error_feedback(state, "Backpack full!");
            return;
        }

        item->is_sold = true;

        Item new_item = *item;
        state->backpack[state->backpack_count++] = new_item;
        hero->gold -= item->price;

        for (int i = menu->selected_index; i < menu->item_count - 1; i++) {
            menu->items[i] = menu->items[i + 1];
        }
        menu->items[menu->item_count - 1] = NULL;
        menu->item_count--;

        if (menu->selected_index >= menu->item_count && menu->item_count > 0) {
            menu->selected_index = menu->item_count - 1;
        }

        char msg[64];
        snprintf(msg, sizeof(msg), "Bought %s for %d gold.", item->name, item->price);
        log_message(msg);
        play_sound("confirm");
    }

    // ❌ Cancel shop menu
    if (input->escape.justPressed) {
        state->menu_state = MENU_VENDOR;
        state->shop_menu.active = false;
    }
}

void handle_sell_menu_input_im(GameState* state, InputManager* input) {

    // 🛡️ Guard: auto-close if vendor is gone
    int idx = state->active_interactable_index;
    if (idx < 0 || idx >= MAX_INTERACTABLES) {
        state->sell_menu.active = false;
        state->menu_state = MENU_CLOSED;
        return;
    }
    InteractableNPC* npc = &state->interactables[idx];
    if (!npc->active) {
        state->sell_menu.active = false;
        state->menu_state = MENU_CLOSED;
        return;
    }

    SellMenu* menu = &state->sell_menu;

    // 🔁 Navigation
    if (input->s.justPressed || input->down.justPressed) {
        // Move DOWN
        if (menu->selected_index < state->backpack_count - 1) {
            menu->selected_index++;

            if (menu->selected_index >= menu->scroll_offset + MAX_SHOP_DISPLAY) {
                menu->scroll_offset++;
            }

            play_sound("nav");
        }
    }
    else if (input->w.justPressed || input->up.justPressed) {
        // Move UP
        if (menu->selected_index > 0) {
            menu->selected_index--;

            if (menu->selected_index < menu->scroll_offset) {
                menu->scroll_offset--;
            }

            play_sound("nav");
        }
    }

    // ✅ Confirm sell
    if (input->space.justPressed || input->enter.justPressed) {
        int index = menu->selected_index;
        if (index >= state->backpack_count) {
            play_sound("error");
            return;
        }

        Item* item = &state->backpack[index];

        if (item->weapon_ptr == state->player->currentWeaponPtr) {
            trigger_error_feedback(state, "Cannot sell equipped item.");
            return;
        }

        char buffer[64];
        snprintf(buffer, sizeof(buffer), "Sell %s for %d gold?", item->name, item->price / 2);
        show_question(state, buffer, QUESTION_SELL_ITEM, index);
        play_sound("confirm");
    }

    // ❌ Cancel sell menu
    if (input->escape.justPressed) {
        menu->active = false;
        state->menu_state = MENU_VENDOR;
    }
}

void draw_shop_menu(GameState* state, int cx, int cy) {
    cy -= 60;  // ⬆️ Shift menu upward

    ShopMenu* menu = &state->shop_menu;
    Kaempfer* hero = state->player;

    draw_text_gl(menu->is_buying ? "Shop - Buy" : "Shop - Sell", cx - 40, cy - 90, COLOR_LIGHTGRAY);

    const int max_display = MAX_SHOP_DISPLAY;
    const int start_index = menu->scroll_offset;
    const int end_index = start_index + max_display;

    for (int i = start_index; i < end_index && i < menu->item_count; i++) {
        Item* item = menu->items[i];
        if (!item) continue;

        int row = i - start_index;
        int offset_y = row * 24;

        int mx = cx - 60;
        int my = cy - 60 + offset_y;

        int sprite_index = (item->sprite_index >= 0) ? item->sprite_index : SPRITE_UNKNOWN;
        draw_item_sprite_gl(sprite_index, mx, my);

        SDL_Color color = (i == menu->selected_index) ? COLOR_YELLOW : COLOR_LIGHTGRAY;

        char buffer[64];
        snprintf(buffer, sizeof(buffer), "%s (%dG)", item->name, item->price);
        draw_text_gl(buffer, mx + 40, my + 4, color);
    }

    int selected_row = menu->selected_index - menu->scroll_offset;
    if (selected_row >= 0 && selected_row < max_display) {
        int sel_x = cx - 60;
        int sel_y = cy - 60 + selected_row * 24;
        draw_selector_box_gl(sel_x, sel_y, is_selector_flash_visible());
    }

    int footer_y = cy + 90;  // ⬇️ 50 pixels lower than before
    char gold_msg[32];
    snprintf(gold_msg, sizeof(gold_msg), "Your Gold: %d", hero->gold);
    draw_text_gl(gold_msg, cx - 60, footer_y, COLOR_LIGHTGRAY);
}

void draw_sell_menu(GameState* state, int cx, int cy) {
    SellMenu* menu = &state->sell_menu;
    Kaempfer* hero = state->player;
    int sel = menu->selected_index;

    const int max_slots = 4;
    int sprite_indices[max_slots];
    SDL_Point positions[max_slots];

    for (int i = 0; i < max_slots; i++) {
        sprite_indices[i] = SPRITE_UNKNOWN;
    }

    for (int i = 0; i < state->backpack_count && i < max_slots; i++) {
        Item* item = &state->backpack[i];
        sprite_indices[i] = (item->sprite_index >= 0) ? item->sprite_index : SPRITE_UNKNOWN;
    }

    draw_diamond_menu_with_sprites(sprite_indices, sel, cx, cy, positions);

    // 🔴 Draw flashing selector box
    SDL_Point selected_pos = positions[sel];
    draw_selector_box_gl(selected_pos.x, selected_pos.y, is_selector_flash_visible());

    // 🪙 Optional: show gold amount
    char gold_msg[32];
    snprintf(gold_msg, sizeof(gold_msg), "Your Gold: %d", hero->gold);
    draw_text_gl(gold_msg, cx - 60, cy + 60, (SDL_Color){200, 200, 200, 255});
}

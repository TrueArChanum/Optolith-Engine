
// equip_menu.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "equip_menu.h"
#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "log.h"
#include "SDL.h"
#include "menu_render.h"
#include "rules.h"
#include "item.h"
#include "armour_menu.h"
#include <string.h>
#include "sprite_draw.h"

static Item fist_item;

void start_equip_menu(GameState* state) {
    state->menu_state = MENU_EQUIP;
    state->equip_menu.stage = EQUIP_STAGE_WEAPON;
    state->equip_menu.selected_index = 0;
    state->equip_menu.is_active = true;

    EquipMenu* menu = &state->equip_menu;
    memset(menu->options, 0, sizeof(menu->options));

    // Initialize Fist item properly
    memset(&fist_item, 0, sizeof(Item));
    strncpy(fist_item.name, "Fist", MAX_ITEM_NAME_LEN - 1);
    fist_item.name[MAX_ITEM_NAME_LEN - 1] = '\0';
    fist_item.price = 0;
    fist_item.id = 999;
    fist_item.weapon_ptr = &waffen[0];
    fist_item.sprite_index = waffen[0].sprite_index;
    fist_item.is_sold = false;

    // Add up to 3 unique weapons from backpack
    const void* seen[3] = { NULL };
    int count = 0;

    for (int i = 0; i < state->backpack_count && count < 3; i++) {
        Item* item = &state->backpack[i];
        if (!item->weapon_ptr) continue;

        bool duplicate = false;
        for (int j = 0; j < count; j++) {
            if (seen[j] == item->weapon_ptr) {
                duplicate = true;
                break;
            }
        }

        if (!duplicate) {
            seen[count] = item->weapon_ptr;
            menu->options[count++] = item;
        }
    }

    // Manually place Fist in Slot3
    menu->options[3] = &fist_item;
}

void handle_equip_menu_input_im(GameState* state, InputManager* input) {
    EquipMenu* menu = &state->equip_menu;

    // 🔁 Navigation input with SOUND_NAV

    // LEFT
    if (input->a.justPressed || input->left.justPressed) {
        update_menu_selection_int(&menu->selected_index, 1);
    }
    // DOWN
    else if (input->s.justPressed || input->down.justPressed) {
        update_menu_selection_int(&menu->selected_index, 3);
    }
    // UP
    else if (input->w.justPressed || input->up.justPressed) {
        update_menu_selection_int(&menu->selected_index, 0);
    }
    // RIGHT
    else if (input->d.justPressed || input->right.justPressed) {
        update_menu_selection_int(&menu->selected_index, 2);
    }

    // ✅ Confirm selection
    if (input->space.justPressed || input->enter.justPressed) {
        play_sound(SOUND_CONFIRM);

        Item* selected = menu->options[menu->selected_index];

        if (selected) {
            if (selected->weapon_ptr && strcmp(selected->name, "Fist") == 0) {
                unequip_slot(state, menu->stage);
            } else {
                equip_item_to_slot(state, selected, menu->stage);
            }
        }

        switch (menu->stage) {
            case EQUIP_STAGE_WEAPON: {
                menu->stage = EQUIP_STAGE_ACCESSORY;
                memset(menu->options, 0, sizeof(menu->options));

                int count = 0;
                for (int i = 0; i < state->backpack_count && count < 4; i++) {
                    Item* item = &state->backpack[i];
                    if (item->type == ITEM_TYPE_ACCESSORY) {
                        menu->options[count++] = item;
                    }
                }

                menu->selected_index = 0;

                if (count == 0) {
                    // Skip accessories and go to armour
                    menu->stage = EQUIP_STAGE_ARMOUR;
                    menu->is_active = false;
                    state->menu_state = MENU_ARMOUR;
                    start_armour_stage(state);
                    return;
                }

                break;
            }

            case EQUIP_STAGE_ACCESSORY:
                menu->stage = EQUIP_STAGE_ARMOUR;
                menu->is_active = false;
                state->menu_state = MENU_ARMOUR;
                start_armour_stage(state);
                return;

            case EQUIP_STAGE_ARMOUR:
            default:
                menu->stage = EQUIP_STAGE_DONE;
                menu->is_active = false;
                state->menu_state = MENU_ITEM;
                break;
        }
    }

    // ❌ Cancel equip menu
    if (input->escape.justPressed) {
        menu->is_active = false;
        state->menu_state = MENU_ITEM;
    }
}

void draw_equip_menu(GameState* state, int cx, int cy) {
    EquipMenu* menu = &state->equip_menu;

    // Optional: keep stage label for context
    const char* stage_label = (menu->stage == EQUIP_STAGE_WEAPON) ? "Equip - Weapon" :
    (menu->stage == EQUIP_STAGE_ACCESSORY) ? "Equip - Accessory" :
    (menu->stage == EQUIP_STAGE_ARMOUR) ? "Equip - Armour" : "Done";
    draw_text_gl(stage_label, cx - 40, cy - 70, COLOR_LIGHTGRAY);

    const int max_slots = 4;
    int sprite_indices[max_slots];
    SDL_Point positions[max_slots];  // To store screen positions for selector box

    for (int i = 0; i < max_slots; i++) {
        Item* item = menu->options[i];

        // Use fallback sprite if item is missing
        sprite_indices[i] = (item && item->sprite_index >= 0) ? item->sprite_index : SPRITE_UNKNOWN;
    }

    // 🧊 Draw item sprites and capture their positions
    draw_diamond_menu_with_sprites(sprite_indices, menu->selected_index, cx, cy, positions);

    // 🔴 Draw flashing selector box at selected item
    SDL_Point selected_pos = positions[menu->selected_index];
    draw_selector_box_gl(selected_pos.x, selected_pos.y, is_selector_flash_visible());
}

void equip_item_to_slot(GameState* state, Item* item, EquipStage stage) {
    if (!item) return;

    Kaempfer* hero = state->player;

    if (stage == EQUIP_STAGE_WEAPON) {
        if (strcmp(item->name, "Fist") == 0) {
            hero->currentWeaponPtr = &waffen[0];
        } else {
            hero->currentWeaponPtr = item->weapon_ptr;
        }

        hero->waehlteWaffe = *hero->currentWeaponPtr;

        char msg[64];
        snprintf(msg, sizeof(msg), "Equipped %s.", hero->currentWeaponPtr->name);
        log_message(msg);
        play_sound("confirm");

    } else if (stage == EQUIP_STAGE_ACCESSORY) {
        hero->equippedAccessory = item;

        char msg[64];
        snprintf(msg, sizeof(msg), "Equipped accessory: %s.", item->name);
        log_message(msg);
        play_sound("confirm");
    }
}

void unequip_slot(GameState* state, EquipStage stage) {
    Kaempfer* hero = state->player;

    if (stage == EQUIP_STAGE_WEAPON) {
        if (!hero->currentWeaponPtr || strcmp(hero->currentWeaponPtr->name, "Fist") == 0) {
            log_message("Already unarmed.");
            play_sound("error");
            return;
        }

        hero->currentWeaponPtr = &waffen[0];
        hero->waehlteWaffe = waffen[0];
        hero->equippedAccessory = NULL;

        log_message("Weapon and accessory unequipped.");
        play_sound("confirm");

    } else if (stage == EQUIP_STAGE_ACCESSORY) {
        if (!hero->equippedAccessory) {
            log_message("No accessory equipped.");
            play_sound("error");
            return;
        }

        hero->equippedAccessory = NULL;
        log_message("Accessory unequipped.");
        play_sound("confirm");
    }
}

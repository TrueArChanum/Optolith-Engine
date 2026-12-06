
// armour_menu.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_context.h"
#include "menu_render.h"
#include "armour_menu.h"
#include "log.h"
#include "rules.h"
#include "item.h"
#include "SDL.h"
#include <string.h>
#include "sprite_draw.h"
#include "SDL_colors.h"

//#define MAX_ARMOUR_OPTIONS 4  // 💠 Limited to diamond layout
//#define SPRITE_FIST 128  // ✅ Correct sprite index for "Fist"

enum {
    MAX_ARMOUR_OPTIONS = 4,    // 💠 Limited to diamond layout
    SPRITE_FIST = 128          // ✅ Correct sprite index for "Fist"
};

static Item armour_options[MAX_ARMOUR_OPTIONS];
static Item fist_item;
static int selected_index = 0;
static ArmourEquipStage stage = ARMOUR_STAGE_BACKPACK;

void start_armour_stage(GameState* state) {
    memset(armour_options, 0, sizeof(armour_options));
    selected_index = 0;
    stage = ARMOUR_STAGE_BACKPACK;

    int count = 0;

    // 🎒 Add backpack armour (safe copy)
    for (int i = 0; i < state->backpack_count && count < 3; i++) {
        Item* item = &state->backpack[i];
        if (item->armor_ptr) {
            Item* dst = &armour_options[count];
            memset(dst, 0, sizeof(Item));
            strncpy(dst->name, item->name, MAX_ITEM_NAME_LEN - 1);
            dst->name[MAX_ITEM_NAME_LEN - 1] = '\0';
            dst->armor_ptr = item->armor_ptr;
            dst->id = item->id;
            dst->is_sold = item->is_sold;
            dst->sprite_index = item->sprite_index;
            count++;
        }
    }

    // 🛡️ Add equipped armour
    Kaempfer* hero = state->player;
    for (int i = 0; i < hero->ruestungAnzahl && count < 3; i++) {
        const RuestungsElement* eq = hero->ruestung_ptr[i];

        if (eq) {
            Item* slot = &armour_options[count];
            memset(slot, 0, sizeof(Item));
            strncpy(slot->name, eq->name, MAX_ITEM_NAME_LEN - 1);
            slot->name[MAX_ITEM_NAME_LEN - 1] = '\0';
            slot->armor_ptr = eq;
            slot->id = 800 + i;
            slot->sprite_index = eq->sprite_index;
            count++;
        }
    }

    // ✊ Add "Fist" fallback to Slot3
    memset(&fist_item, 0, sizeof(Item));
    strncpy(fist_item.name, "Fist", MAX_ITEM_NAME_LEN - 1);
    fist_item.name[MAX_ITEM_NAME_LEN - 1] = '\0';
    fist_item.id = 999;
    fist_item.armor_ptr = NULL;
    fist_item.sprite_index = SPRITE_FIST;  // ✅ Correct sprite assigned
    armour_options[3] = fist_item;
}

void handle_armour_equip_input_im(GameState* state, InputManager* input) {

    // LEFT
    if (input->a.justPressed || input->left.justPressed) {
        if (selected_index != 1) {
            selected_index = 1;
            play_sound("nav");
        }
    }
    // DOWN
    else if (input->s.justPressed || input->down.justPressed) {
        if (selected_index != 3) {
            selected_index = 3;
            play_sound("nav");
        }
    }
    // UP
    else if (input->w.justPressed || input->up.justPressed) {
        if (selected_index != 0) {
            selected_index = 0;
            play_sound("nav");
        }
    }
    // RIGHT
    else if (input->d.justPressed || input->right.justPressed) {
        if (selected_index != 2) {
            selected_index = 2;
            play_sound("nav");
        }
    }

    // ✅ Confirm selection
    if (input->space.justPressed || input->enter.justPressed) {
        Item* selected = &armour_options[selected_index];
        Kaempfer* hero = state->player;

        if (selected && selected->id == 999) {
            // ✊ Unequip first equipped armour
            if (hero->ruestungAnzahl > 0) {
                if (state->backpack_count >= MAX_BACKPACK_ITEMS) {
                    log_message("Backpack full. Cannot unequip armour.");
                    play_sound("error");
                    return;
                }

                const RuestungsElement* removed_ptr = hero->ruestung_ptr[--hero->ruestungAnzahl];

                if (!removed_ptr) {
                    log_message("Unequip failed: no pointer stored.");
                    play_sound("error");
                    return;
                }

                Item new_item;
                memset(&new_item, 0, sizeof(Item));
                strncpy(new_item.name, removed_ptr->name, MAX_ITEM_NAME_LEN - 1);
                new_item.name[MAX_ITEM_NAME_LEN - 1] = '\0';
                new_item.armor_ptr = removed_ptr;
                new_item.id = 600 + hero->ruestungAnzahl;
                new_item.is_sold = false;
                new_item.type = ITEM_TYPE_ARMOUR;
                new_item.sprite_index = removed_ptr->sprite_index;

                state->backpack[state->backpack_count++] = new_item;

                log_message("Armour unequipped.");
                play_sound("confirm");
            } else {
                log_message("No armour equipped.");
                play_sound("error");
            }
        }
        else if (selected && selected->armor_ptr) {
            // 🚫 Prevent duplicate equip
            for (int i = 0; i < hero->ruestungAnzahl; i++) {
                if (hero->ruestung_ptr[i] == selected->armor_ptr) {
                    log_message("Armour already equipped.");
                    play_sound("error");
                    return;
                }
            }

            if (hero->ruestungAnzahl >= MAX_RUESTUNGEN) {
                log_message("Cannot equip more armour.");
                play_sound("error");
                return;
            }

            // 🧼 Remove from backpack by pointer
            for (int i = 0; i < state->backpack_count; i++) {
                if (state->backpack[i].armor_ptr == selected->armor_ptr) {
                    for (int j = i; j < state->backpack_count - 1; j++) {
                        state->backpack[j] = state->backpack[j + 1];
                    }
                    state->backpack_count--;
                    break;
                }
            }

            hero->ruestung[hero->ruestungAnzahl] = *selected->armor_ptr;
            hero->ruestung_ptr[hero->ruestungAnzahl] = selected->armor_ptr;
            hero->ruestungAnzahl++;

            log_message("Armour equipped.");
            play_sound("confirm");
        }

        state->menu_state = MENU_ITEM;
    }

    // ❌ Cancel armour menu
    if (input->escape.justPressed) {
        state->menu_state = MENU_ITEM;
    }
}

void draw_armour_equip_menu(GameState* state, int cx, int cy) {
    (void)state;

    const char* label = "Equip - Armour";

    draw_text_gl(label, cx - 40, cy - 70, COLOR_LIGHTGRAY);

    const int max_slots = 4;
    int sprite_indices[max_slots];
    SDL_Point positions[max_slots];  // For selector box

    for (int i = 0; i < max_slots; i++) {
        if (strlen(armour_options[i].name) > 0) {
            sprite_indices[i] = (armour_options[i].id == 999)
            ? SPRITE_FIST
            : armour_options[i].sprite_index;
        } else {
            sprite_indices[i] = SPRITE_UNKNOWN;
        }
    }

    draw_diamond_menu_with_sprites(sprite_indices, selected_index, cx, cy, positions);

    SDL_Point selected_pos = positions[selected_index];
    draw_selector_box_gl(selected_pos.x, selected_pos.y, is_selector_flash_visible());
}


//  item.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "frame_time.h"
#include "magic.h"
#include "item.h"
#include "game_state.h"
#include "log.h"
#include "SDL.h"
#include "menu_render.h"
#include "question_menu.h"
#include "rules.h"
#include <string.h>
#include "sprite_draw.h"

bool hero_has_backpack_space(GameState* state) {
    return state->backpack_count < MAX_BACKPACK_ITEMS;
}

void add_item_to_backpack(GameState* state, const Item* item) {
    if (state->backpack_count >= MAX_BACKPACK_ITEMS) return;
    state->backpack[state->backpack_count++] = clone_item(item);
}

bool is_valid_item(const Item* item) {
    if (!item) {
        printf("INVALID ITEM: null pointer\n");
        return false;
    }

    if (item->type == ITEM_TYPE_NONE) {
        printf("INVALID ITEM: type is NONE (0)\n");
        return false;
    }

    if (strlen(item->name) == 0) {
        printf("INVALID ITEM: name is empty\n");
        return false;
    }

    switch (item->type) {
        case ITEM_TYPE_WEAPON:
            if (!item->weapon_ptr) {
                printf("INVALID ITEM: weapon type but weapon_ptr is NULL\n");
                return false;
            }
            return true;
        case ITEM_TYPE_ARMOUR:
            return item->armor_ptr != NULL;
        case ITEM_TYPE_CODEX:
            return item->unlocks_spell != SPELL_NONE;
        case ITEM_TYPE_CONSUMABLE:
            return item->healing_value > 0;
        case ITEM_TYPE_ACCESSORY:
            return true;
        case ITEM_TYPE_CARTRIDGE: // 🎮 NEW
            return true;
        default:
            printf("INVALID ITEM: unknown type %u\n", item->type);
            return false;
    }
}

Item clone_item(const Item* src) {
    Item copy;
    memset(&copy, 0, sizeof(Item));
    snprintf(copy.name, MAX_ITEM_NAME_LEN, "%s", src->name);
    copy.type = src->type;
    copy.id = src->id;
    copy.price = src->price;
    copy.is_sold = src->is_sold;
    copy.sprite_index = src->sprite_index;
    copy.weapon_ptr = src->weapon_ptr;
    copy.armor_ptr = src->armor_ptr;
    copy.healing_value = src->healing_value;
    copy.unlocks_spell = src->unlocks_spell;
    return copy;
}

Item remove_item_from_backpack(GameState* state, int index) {
    Item removed = state->backpack[index];

    for (int i = index; i < state->backpack_count - 1; i++) {
        state->backpack[i] = state->backpack[i + 1];
    }

    state->backpack_count--;
    return removed;
}

bool is_armour_equipped(const RuestungsElement* r, Kaempfer* hero) {
    for (int i = 0; i < hero->ruestungAnzahl; i++) {
        if (strcmp(hero->ruestung[i].name, r->name) == 0) {
            return true;
        }
    }
    return false;
}

void use_item(GameState* state, int index) {
    if (index < 0 || index >= state->backpack_count) return;
    Item* item = &state->backpack[index];

    // 🔹 Handle Consumables
    if (item->type == ITEM_TYPE_CONSUMABLE) {
        heal_actor(state->player, item->healing_value);

        char msg[64];
        snprintf(msg, sizeof(msg), "Used %s. You feel restored.", item->name);
        log_message(msg);
        play_sound("confirm");

        // Remove item from backpack
        for (int i = index; i < state->backpack_count - 1; i++) {
            state->backpack[i] = state->backpack[i + 1];
        }
        state->backpack_count--;
        return;
    }

    // 🔮 Handle Codices (Spellbooks)
    if (item->type == ITEM_TYPE_CODEX) {
        if (!state->player->isCaster) {
            trigger_error_feedback(state, "Cannot comprehend magical codices.");
            play_sound("error");
            return;
        }

        char msg[64];
        snprintf(msg, sizeof(msg), "You read the %s...", item->name);
        log_message(msg);
        play_sound("scroll");

        update_spell_slots_from_codex(state);
        return;
    }

    // 🎮 Handle Cartridges
    if (item->type == ITEM_TYPE_CARTRIDGE) {
        play_sound("heal");
        show_dialog(state, "A Cartridge. Maybe the console can read it.");
        return;
    }

    // ❌ Fallback for unsupported item types
    trigger_error_feedback(state, "This item can't be used.");
}

void handle_backpack_menu_input_im(GameState* state, InputManager* input, GameStateManager* manager) {

    Uint32 now = g_frame_time.ticks;

    if ((input->space.justPressed || input->enter.justPressed) &&
        now - state->backpack_menu_opened_at < 200) {
        return; // ignore confirm right after opening
        }

    SubMenuState* menu = &state->submenu_state;
    int* sel = &menu->selected_index;

    // 🔁 Navigation input
    if (input->a.justPressed || input->left.justPressed) {
        if (*sel != 1) {
            *sel = 1;
            play_sound("nav");
        }
    }
    else if (input->s.justPressed || input->down.justPressed) {
        if (*sel != 3) {
            *sel = 3;
            play_sound("nav");
        }
    }
    else if (input->w.justPressed || input->up.justPressed) {
        if (*sel != 0) {
            *sel = 0;
            play_sound("nav");
        }
    }
    else if (input->d.justPressed || input->right.justPressed) {
        if (*sel != 2) {
            *sel = 2;
            play_sound("nav");
        }
    }

    // ✅ Confirm selection
    if (input->space.justPressed || input->enter.justPressed) {
        if (*sel < 0 || *sel >= state->backpack_count) {
            play_sound("error");
            return;
        }

        Item* item = &state->backpack[*sel];
        Kaempfer* hero = state->player;

        if (item->weapon_ptr == hero->currentWeaponPtr) {
            trigger_error_feedback(state, "Item is currently equipped.");
            return;
        }

        if (item->armor_ptr && is_armour_equipped(item->armor_ptr, hero)) {
            trigger_error_feedback(state, "Armour is already equipped.");
            return;
        }

        play_sound("confirm");

        switch (state->menu_usage_mode) {
            case ITEM_MODE_USE:
                use_item(state, *sel);
                break;

            case ITEM_MODE_EQUIP:
                equip_item(state, *sel);
                break;

            case ITEM_MODE_DISCARD: {
                char buffer[64];
                snprintf(buffer, sizeof(buffer), "Discard %s?", item->name);
                show_question(state, buffer, QUESTION_DISCARD_ITEM, *sel);
                break;
            }

            case ITEM_MODE_GIVE: {
                InteractableNPC* npc = &state->interactables[state->active_interactable_index];

                if (npc->type != INTERACTABLE_CONTAINER) {
                    trigger_error_feedback(state, "No container nearby.");
                    return;
                }

                int chest_index = npc->unit.kaempfer_ptr->id - 192;
                if (chest_index < 0 || chest_index >= MAX_LOOT_CONTAINERS) {
                    trigger_error_feedback(state, "Invalid chest reference.");
                    return;
                }

                LootContainer* lc = &state->loot_containers[chest_index];

                // Console-specific rule
                if (lc->type == LOOT_TYPE_GAME_CONSOLE) {
                    if (item->type != ITEM_TYPE_CARTRIDGE) {
                        trigger_error_feedback(state, "Only cartridges fit into the console.");
                        return;
                    }
                }

                if (!lc->is_open) {
                    trigger_error_feedback(state, "Container is closed.");
                    return;
                }

                if (npc->inventory_count >= 1) {
                    trigger_error_feedback(state, "Container is already full.");
                    return;
                }

                if (!is_valid_item(item)) {
                    trigger_error_feedback(state, "Cannot store an invalid item.");
                    return;
                }

                Item item_to_store = clone_item(item);
                remove_item_from_backpack(state, *sel);

                update_spell_slots_from_codex(state);

                npc->inventory[npc->inventory_count++] = item_to_store;
                play_sound("door");
                lc->is_open = false;

                play_sound("mysterious");

                if (lc->type == LOOT_TYPE_GAME_CONSOLE) {
                    show_dialogf(state, "HERO inserts %s into the Console.", item_to_store.name);

                    // 🎮 BOOT THE HYPERWURM GAME
                    launch_wurm_game(manager);

                } else {
                    show_dialogf(state, "HERO stashes %s in the Chest.", item_to_store.name);
                }

                break;

            }

            default: break;
        }
    }

    // ❌ Cancel submenu
    if (input->escape.justPressed) {
        menu->active = false;
        state->menu_usage_mode = ITEM_MODE_NONE;
        state->menu_state = MENU_ITEM;
    }
}

void discard_item(GameState* state, int index) {
    if (index < 0 || index >= state->backpack_count) return;

    Item* item = &state->backpack[index];
    char msg[64];
    snprintf(msg, sizeof(msg), "Discarded %s.", item->name);
    log_message(msg);
    play_sound("error");

    for (int i = index; i < state->backpack_count - 1; i++) {
        state->backpack[i] = state->backpack[i + 1];
    }
    state->backpack_count--;

    update_spell_slots_from_codex(state);  // 🔄 Sync spells after discard
}

void sell_item(GameState* state, int index) {
    if (index < 0 || index >= state->backpack_count) return;

    Item* item = &state->backpack[index];
    int value = item->price / 2;
    state->player->gold += value;

    char msg[64];
    snprintf(msg, sizeof(msg), "Sold %s for %d gold.", item->name, value);
    log_message(msg);
    play_sound("confirm");

    for (int i = index; i < state->backpack_count - 1; i++) {
        state->backpack[i] = state->backpack[i + 1];
    }
    state->backpack_count--;

    update_spell_slots_from_codex(state);  // 🔄 Sync spells after sale
}

void equip_item(GameState* state, int index) {
    if (index < 0 || index >= state->backpack_count) return;

    Item* item = &state->backpack[index];
    Kaempfer* hero = state->player;

    if (item->weapon_ptr) {
        const Waffe* current = hero->currentWeaponPtr;

        if (current && strcmp(current->name, "Fist") != 0) {
            if (state->backpack_count < MAX_BACKPACK_ITEMS) {
                Item new_item;
                memset(&new_item, 0, sizeof(Item));
                strncpy(new_item.name, current->name, MAX_ITEM_NAME_LEN - 1);
                new_item.name[MAX_ITEM_NAME_LEN - 1] = '\0';
                new_item.weapon_ptr = current;
                new_item.price = 5;
                new_item.is_sold = false;
                new_item.type = ITEM_TYPE_WEAPON;
                new_item.sprite_index = current->sprite_index; // ✅ Set sprite
                state->backpack[state->backpack_count++] = new_item;
            }
        }

        hero->waehlteWaffe = *item->weapon_ptr;
        hero->currentWeaponPtr = item->weapon_ptr;
        hero->owns_weapon = false;  // ✅ backpack weapons are static

        char msg[64];
        snprintf(msg, sizeof(msg), "Equipped %s.", hero->currentWeaponPtr->name);
        log_message(msg);
        play_sound("confirm");
    }

    else if (item->armor_ptr) {
        if (hero->ruestungAnzahl >= MAX_RUESTUNGEN) {
            trigger_error_feedback(state, "Too much armour equipped.");
            return;
        }

        hero->ruestung[hero->ruestungAnzahl++] = *item->armor_ptr;

        char msg[64];
        snprintf(msg, sizeof(msg), "Equipped armour: %s.", item->name);
        log_message(msg);
        play_sound("confirm");
    }

    else {
        trigger_error_feedback(state, "This item can't be equipped.");
        return;
    }

    for (int i = index; i < state->backpack_count - 1; i++) {
        state->backpack[i] = state->backpack[i + 1];
    }
    state->backpack_count--;
}

void unequip_item(GameState* state) {
    Kaempfer* hero = state->player;
    const Waffe* current = hero->currentWeaponPtr;

    if (!current || strcmp(current->name, "Fist") == 0) {
        trigger_error_feedback(state, "No weapon to unequip.");
        return;
    }

    if (state->backpack_count >= MAX_BACKPACK_ITEMS) {
        trigger_error_feedback(state, "Backpack full.");
        return;
    }

    Item new_item;
    memset(&new_item, 0, sizeof(Item));
    strncpy(new_item.name, current->name, MAX_ITEM_NAME_LEN - 1);
    new_item.name[MAX_ITEM_NAME_LEN - 1] = '\0';
    new_item.weapon_ptr = current;
    new_item.price = 5;
    new_item.is_sold = false;
    new_item.type = ITEM_TYPE_WEAPON;
    new_item.sprite_index = current->sprite_index; // ✅ Set sprite

    state->backpack[state->backpack_count++] = new_item;

    hero->waehlteWaffe = waffen[0];
    hero->currentWeaponPtr = &waffen[0];
    hero->owns_weapon = false;  // ✅ reset to default static weapon
    hero->equippedAccessory = NULL;

    log_message("Unequipped weapon and accessory.");
    play_sound("confirm");
}

void draw_backpack_menu(GameState* state, int cx, int cy) {
    SubMenuState* menu = &state->submenu_state;
    int sel = menu->selected_index;

    const int max_slots = 4;
    int sprite_indices[max_slots];
    SDL_Point positions[max_slots];  // For selector box

    for (int i = 0; i < max_slots; i++) {
        sprite_indices[i] = SPRITE_UNKNOWN;
    }

    for (int i = 0; i < state->backpack_count && i < max_slots; i++) {
        Item* item = &state->backpack[i];

        // Determine sprite index
        sprite_indices[i] = (item->sprite_index >= 0) ? item->sprite_index : SPRITE_UNKNOWN;
    }

    // 🏷️ Optional header text
    const char* header = NULL;
    switch (state->menu_usage_mode) {
        case ITEM_MODE_DISCARD: header = "Discard Item"; break;
        case ITEM_MODE_EQUIP:   header = "Equip Item";   break;
        case ITEM_MODE_USE:     header = "Use Item";     break;
        default:                header = "Backpack";     break;
    }

    draw_text_gl(header, cx - 30, cy - 70, COLOR_LIGHTGRAY);

    // 🧊 Draw item sprites and capture positions
    draw_diamond_menu_with_sprites(sprite_indices, sel, cx, cy, positions);

    // 🔴 Draw flashing selector box
    SDL_Point selected_pos = positions[sel];
    draw_selector_box_gl(selected_pos.x, selected_pos.y, is_selector_flash_visible());
}


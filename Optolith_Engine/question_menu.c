
//  question_menu.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "combat_menu.h"
#include "question_menu.h"
#include "game_init.h"
#include "log.h"
#include "SDL.h"
#include "menu_render.h"
#include "item.h"
#include "sprite_draw.h"

MenuSpriteInfo question_menu_sprites[] = {
    {0, 1, 0},  // YES: frame0, frame1, text0
    {2, 3, 1}   // NO:  frame2, frame3, text1
};

static const int diamond_offset_x[2] = { 12, 36 };  // YES at slot 1, NO at slot 2
static const int diamond_offset_y[2] = { 0, 0 };

void show_question(GameState* state, const char* question, QuestionType type, int context_index) {
    state->menu_state = MENU_QUESTION;
    state->question_menu.active = true;

    if (state->question_menu.question) {
        free(state->question_menu.question);
    }

    state->question_menu.question = strdup(question);  // Safe copy
    state->question_menu.selected_index = 0;
    state->question_menu.type = type;
    state->question_menu.item_index = context_index;
}

void handle_question_input_im(GameState* state, InputManager* input) {
    QuestionMenu* menu = &state->question_menu;
    if (!menu->active) return;

    // Navigation: YES (left), NO (right)

    // LEFT → YES
    if (input->a.justPressed || input->left.justPressed) {
        update_menu_selection_int(&menu->selected_index, 0);
    }

    // RIGHT → NO
    if (input->d.justPressed || input->right.justPressed) {
        update_menu_selection_int(&menu->selected_index, 1);
    }

    // Confirm
    if (input->space.justPressed || input->enter.justPressed) {
        play_sound(SOUND_CONFIRM);
        if (menu->selected_index == 0) {
            // YES selected
            switch (menu->type) {
                case QUESTION_DISCARD_ITEM:
                    discard_item(state, menu->item_index);
                    log_message("Item discarded.");
                    state->menu_state = MENU_BACKPACK;
                    break;
                case QUESTION_SELL_ITEM:
                    sell_item(state, menu->item_index);
                    log_message("Item sold.");
                    state->menu_state = MENU_SELL;
                    break;
                case QUESTION_UNEQUIP_WEAPON:
                    unequip_item(state);
                    log_message("Weapon unequipped.");
                    state->menu_state = MENU_ITEM;
                    break;
                case QUESTION_UNEQUIP_ACCESSORY:
                    state->player->equippedAccessory = NULL;
                    log_message("Accessory unequipped.");
                    state->menu_state = MENU_ITEM;
                    break;
                case QUESTION_QUIT_GAME:
                    log_message("Quitting game...");
                    exit(0);
                    break;
                case QUESTION_OVERWRITE_SAVE:
                    log_message("Save overwritten.");
                    // TODO: implement actual save logic
                    break;
                default:
                    log_message("Unhandled question type.");
                    state->menu_state = MENU_CLOSED;
                    break;
            }
        } else {
            // NO selected
            log_message("Action canceled.");
            switch (menu->type) {
                case QUESTION_DISCARD_ITEM: state->menu_state = MENU_BACKPACK; break;
                case QUESTION_SELL_ITEM:    state->menu_state = MENU_SELL; break;
                case QUESTION_UNEQUIP_WEAPON:
                case QUESTION_UNEQUIP_ACCESSORY: state->menu_state = MENU_ITEM; break;
                default: state->menu_state = MENU_CLOSED; break;
            }
        }

        // Cleanup
        menu->active = false;
        if (menu->question) { free(menu->question); menu->question = NULL; }
        menu->type = QUESTION_NONE;
    }

    // ESC behaves like NO
    if (input->escape.justPressed) {
        log_message("Action canceled.");
        switch (menu->type) {
            case QUESTION_DISCARD_ITEM: state->menu_state = MENU_BACKPACK; break;
            case QUESTION_SELL_ITEM:    state->menu_state = MENU_SELL; break;
            case QUESTION_UNEQUIP_WEAPON:
            case QUESTION_UNEQUIP_ACCESSORY: state->menu_state = MENU_ITEM; break;
            default: state->menu_state = MENU_CLOSED; break;
        }
        menu->active = false;
        if (menu->question) { free(menu->question); menu->question = NULL; }
        menu->type = QUESTION_NONE;
    }
}

void draw_question_menu(GameState* state, int cx, int cy) {
    QuestionMenu* menu = &state->question_menu;

    draw_text_gl(menu->question, cx - 60, cy - 40, COLOR_LIGHTGRAY);

    for (int i = 0; i < 2; i++) {
        int mx = cx + diamond_offset_x[i];
        int my = cy + diamond_offset_y[i];

        bool is_selected = (i == menu->selected_index);
        MenuSpriteInfo info = question_menu_sprites[i];
        int frame = get_frame(info, is_selected);

        draw_sprite_gl(commands_sheet, frame, mx, my, false);  // icon
    }

    // Draw label for selected option
    MenuSpriteInfo selected_info = question_menu_sprites[menu->selected_index];
    if (selected_info.text_frame != -1) {
        int label_x = cx + 0;
        int label_y = cy + 40;
        draw_sprite_gl(commands_sheet, selected_info.text_frame, label_x, label_y, true);
    }
}

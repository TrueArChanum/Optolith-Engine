
//  menu_render.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "menu_render.h"
#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "combat_menu.h"
#include "frame_time.h"
#include "game_init.h"
#include "sprite_draw.h"

int get_frame(MenuSpriteInfo info, bool is_selected) {
    if (!is_selected) return info.frame1;

    Uint32 ticks = g_frame_time.ticks;
    return (ticks / 200 % 2 == 0) ? info.frame1 : info.frame2;
}

// 🔹 Shared layout offsets for diamond menus
static const int diamond_offset_x[4] = { 0, -16, 16, 0 };
static const int diamond_offset_y[4] = { -12, 0, 0, 12 };

// 🔹 Generic diamond layout renderer
void draw_diamond_menu_with_sprites(int sprite_indices[4],
                                    int selected_index,
                                    int cx,
                                    int cy,
                                    SDL_Point positions[4]) {
    (void)selected_index;

    for (int i = 0; i < 4; i++) {
        int mx = cx + diamond_offset_x[i] + DIAMOND_MENU_X_OFFSET;
        int my = cy + diamond_offset_y[i] + DIAMOND_MENU_Y_OFFSET;

        positions[i].x = mx - 20;
        positions[i].y = my;

        if (sprite_indices[i] >= 0) {
            draw_item_sprite_gl(sprite_indices[i], mx - 20, my);
        }
    }
}

// 🔹 Main menu rendering
void draw_main_menu(GameState* state, int cx, int cy) {
    draw_main_menu_ui(state, cx, cy); // delegate to main_menu.c
}

void draw_combat_menu(GameState* state, int cx, int cy) {
    draw_combat_menu_sdl(state, cx, cy); // delegate to combat_menu.c
}

// 🔹 Magic submenu (diamond)
void draw_magic_submenu(GameState* state, int cx, int cy) {
    const int max_spells = MAX_SPELL_SLOTS;
    int sprite_indices[max_spells];
    SDL_Point positions[max_spells];

    for (int i = 0; i < max_spells; i++) {
        Spell* spell = &state->player->spells[i];

        if (spell->type != SPELL_NONE && spell->name && strlen(spell->name) > 0) {
            sprite_indices[i] = spell->sprite_index;
        } else {
            sprite_indices[i] = 127; // Default "empty slot" sprite
        }
    }

    // 💠 Draw diamond layout with icons
    draw_diamond_menu_with_sprites(sprite_indices, state->submenu_state.selected_index, cx, cy, positions);

    // 📦 Draw selector box around selected spell
    SDL_Point selected_pos = positions[state->submenu_state.selected_index];
    draw_selector_box_gl(selected_pos.x, selected_pos.y, is_selector_flash_visible());

    // ✨ Spell level selection overlay (horizontal layout)
    if (state->submenu_state.selecting_spell_level) {
        int selected_spell = state->submenu_state.selected_spell_index;
        Spell* spell = &state->player->spells[selected_spell];

        int base_x = selected_pos.x + 48; // Offset to the right of the spell icon
        int base_y = selected_pos.y + 24;

        for (int level = 1; level <= spell->max_level; level++) {
            char label[16];
            snprintf(label, sizeof(label), "%d", level);

            int label_x = base_x + (level - 1) * 24;  // Horizontal spacing

            bool is_available = (level <= state->player->maxSpellLevel);

            SDL_Color color = is_available ? COLOR_WHITE : COLOR_GREY;

            draw_text_gl(label, label_x, base_y, color);

            if (level == state->submenu_state.selected_spell_level && is_available) {
                draw_selector_box_gl(label_x - 12, base_y - 12, is_selector_flash_visible());
            }
        }
    }
}

void draw_item_submenu(GameState* state, int cx, int cy) {

    // Refined diamond layout
    const int spacing_x = 24;
    const int spacing_y = 12;
    const int menu_offset_x = 24;

    int adjusted_cx = cx + menu_offset_x;

    const int offset_x[] = { 0, -spacing_x, spacing_x, 0 };
    const int offset_y[] = { -spacing_y, 0, 0, spacing_y };

    int selected = state->submenu_state.selected_index;

    MenuSpriteInfo item_menu_sprites[] = {
        {22, 23, 11},  // USE
        {24, 25, 12},  // GIVE
        {26, 27, 13},  // EQUIP
        {28, 29, 14}   // DISCARD
    };

    for (int i = 0; i < 4; i++) {
        int mx = adjusted_cx + offset_x[i];
        int my = cy + offset_y[i];

        bool is_selected = (i == selected);
        MenuSpriteInfo info = item_menu_sprites[i];
        int frame = get_frame(info, is_selected);

        draw_sprite_gl(commands_sheet, frame, mx, my, false);
    }

    // Draw label sprite at fixed position to the right of the menu
    MenuSpriteInfo selected_info = item_menu_sprites[selected];
    if (selected_info.text_frame != -1) {
        int label_x = adjusted_cx + 60;
        int label_y = cy + 0;
        draw_sprite_gl(commands_sheet, selected_info.text_frame, label_x, label_y, true);
    }
}

// 🔹 Equip menu rendering (defined in equip_menu.c)
void draw_equip_menu(GameState* state, int cx, int cy);
// 🔹 Armour & vendor menus — handled elsewhere
//void draw_armour_menu(GameState* state, int cx, int cy);  //do i need this? its an old version? guess not...
void draw_vendor_menu(GameState* state, int cx, int cy);
void draw_shop_menu(GameState* state, int cx, int cy);
void draw_sell_menu(GameState* state, int cx, int cy);
//void draw_repair_menu(GameState* state, int cx, int cy);  // old, not used
void draw_question_menu(GameState* state, int cx, int cy);
void draw_dialog_box(GameState* state, const char* text);

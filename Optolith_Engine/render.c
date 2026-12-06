
//  render.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "HUD.h"
#include "OpenGL_context.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "camera.h"
#include "OpenGL_offscreen.h"
#include "frame_time.h"
#include "menu_render.h"
#include "render.h"
#include "log.h"
#include "gold_system.h"
#include "projectile.h"
#include "xp_system.h"
#include "effects.h"
#include "input.h"
#include "memguard.h"

// ⚡ draw dash afterimages for any unit (world space only now)
static bool unit_is_moving(const Unit* u) {
    if (!u || !u->movement) return false;
    return u->movement->state == MOVE_MOVING;
}

static void render_dash_afterimages_gl(Unit* u) {
    if (!u || !u->sprite_sheet || !u->movement) return;
    if (!u->kaempfer_ptr) return;

    Kaempfer* k = u->kaempfer_ptr;
    bool is_boulder = strcmp(k->name, "Boulder") == 0;

    if (is_boulder) {
        if (!unit_is_moving(u)) return;
    } else {
        if (!k->isDashing || g_frame_time.ticks >= k->dash_active_until) return;
        if (is_poisoned_ptr((const void*)k)) return;
    }

    // world-space position (no camera offset here)
    int render_x = u->movement->render_x;
    int render_y = u->movement->render_y - SPRITE_ELEVATION_Y;

    SpriteSheet* ss = u->sprite_sheet;
    int padding = 1;
    int unit_x = ss->atlas_col * (TILE_SIZE * 6 + padding);
    int unit_y = ss->atlas_row * (TILE_SIZE + padding);

    // precompute UVs
    float u0 = (unit_x + u->frameToDraw * TILE_SIZE) / (float)ss->gltex.width;
    float v0 = unit_y / (float)ss->gltex.height;
    float u1 = (unit_x + u->frameToDraw * TILE_SIZE + TILE_SIZE) / (float)ss->gltex.width;
    float v1 = (unit_y + TILE_SIZE) / (float)ss->gltex.height;

    if (u->direction == RIGHT) {
        float tmp = u0;
        u0 = u1;
        u1 = tmp;
    }

    int frame_w = TILE_SIZE;
    int frame_h = TILE_SIZE;

    for (int i = 1; i <= 3; i++) {
        int gx = render_x;
        int gy = render_y;

        switch (u->direction) {
            case LEFT:  gx += i * 6; break;
            case RIGHT: gx -= i * 6; break;
            case UP:    gy += i * 6; break;
            case DOWN:  gy -= i * 6; break;
            default: break;
        }

        SDL_Color c = COLOR_WHITE;   // base color
        c.a = (Uint8)(200 - i * 50); // override alpha

        // world-space quad; camera applied in vertex shader via u_cam
        batch_add_quad_gl(&units_batch_gl, (float)gx, (float)gy,
                          (float)frame_w, (float)frame_h,
                          u0, v0, u1, v1, c);
    }
}

void render_units_gl(GameState* state, int cam_x, int cam_y) {

    (void)cam_x; (void)cam_y; // camera is applied at flush time

    batch_clear_gl(&units_batch_gl);

    // 🧍 Player
    render_unit_gl(&state->player_unit);
    render_dash_afterimages_gl(&state->player_unit);

    // 🧟 Enemies
    for (int i = 0; i < state->enemy_count; i++) {
        if (!state->enemies[i].istTot) {
            render_unit_gl(&state->enemy_units[i]);
            render_dash_afterimages_gl(&state->enemy_units[i]);
        }
    }

    // 🧑‍🤝‍🧑 Vendors
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (!npc->active || npc->type != INTERACTABLE_VENDOR) continue;
        if (npc->npc.istTot) continue;

        render_unit_gl(&npc->unit);
        render_dash_afterimages_gl(&npc->unit);
    }

    update_gold_animations();
    draw_gold_drops_gl();

    // 🪨 Boulders
    for (int i = 0; i < MAX_BOULDERS; i++) {
        Boulder* b = &state->boulders[i];
        if (!b->active) continue;

        render_unit_gl(&b->render_unit);

        if (b->is_rolling)
            render_dash_afterimages_gl(&b->render_unit);
    }

    // Boss batches: only clear here, flush later in game_render_gl
    batch_clear_gl(&boss_batch_succubus);
    batch_clear_gl(&boss_batch_tentacle1);
    batch_clear_gl(&boss_batch_tentacle2);
    batch_clear_gl(&boss_batch_kraken);

    for (int i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];
        if (!boss->active || !boss->unit.kaempfer_ptr || boss->unit.kaempfer_ptr->istTot)
            continue;

        render_unit_gl(&boss->unit);
        render_dash_afterimages_gl(&boss->unit);
    }
}

void render_effects_gl(GameState* state) {
    render_projectiles_gl();
    draw_floating_texts_gl();
    day_night_render_gl(WINDOW_WIDTH, WINDOW_HEIGHT, state);
    draw_flashes_gl();
}

void render_ui_gl(GameState* state, int frame, SDL_Color text_color) {
    (void)text_color;

    batch_clear_gl(&ui_batch_commands);
    batch_clear_gl(&ui_batch_commands2);

    int menu_x = (WINDOW_WIDTH / 2) + MENU_X_OFFSET;
    int menu_y = (WINDOW_HEIGHT / 2) + MENU_Y_OFFSET + 16;

    // 🎯 Targeting cursor (world → screen conversion)
    if (state->menu_state == TARGETING) {
        draw_target_marker_sdl(
            state,
            (frame % 20 < 10),
                               state->player_unit.movement->render_x,
                               state->player_unit.movement->render_y
        );
    }

    // 🧭 Menus (pure screen-space)
    switch (state->menu_state) {
        case MENU_MAIN:       draw_main_menu(state, menu_x, menu_y); break;
        case MENU_ACTIVE:     draw_combat_menu(state, menu_x, menu_y); break;
        case MENU_ITEM:       draw_item_submenu(state, menu_x, menu_y); break;
        case MENU_MAGIC:      draw_magic_submenu(state, menu_x, menu_y); break;
        case MENU_EQUIP:      draw_equip_menu(state, menu_x, menu_y); break;
        case MENU_ARMOUR:     draw_armour_equip_menu(state, menu_x, menu_y); break;
        case MENU_VENDOR:     draw_vendor_menu(state, menu_x, menu_y); break;
        case MENU_SHOP:       draw_shop_menu(state, menu_x, menu_y); break;
        case MENU_QUESTION:   draw_question_menu(state, menu_x, menu_y); break;
        case MENU_DIALOG:     draw_dialog_box(state, NULL); break;
        case MENU_SELL:       draw_sell_menu(state, menu_x, menu_y); break;
        case MENU_BACKPACK:   draw_backpack_menu(state, menu_x, menu_y); break;
        case ZONE_SELECTING:  draw_combat_menu(state, menu_x, menu_y); break;
        default: break;
    }

    float time_s = g_frame_time.ticks * 0.001f;
    float resx   = (float)g_off.width;
    float resy   = (float)g_off.height;

    int idx = message_scroll % MAX_MESSAGES;
    if (message_buffer[idx][0] != '\0') {
        draw_text_gl(message_buffer[idx], 8, WINDOW_HEIGHT - 14, text_color);
    }

    draw_hud_gl(state->player);

    Waffe* weapon = get_equipped_weapon(state->player);

    TargetResult target = get_unit_in_direction(
        state,
        state->player_unit.movement->logical_x,
        state->player_unit.movement->logical_y,
        state->last_target_dir,
        weapon
    );

    Unit* target_unit = target.unit;

    if (target_unit && target_unit->kaempfer_ptr && !target_unit->kaempfer_ptr->istTot) {
        Kaempfer* enemy = target_unit->kaempfer_ptr;

        draw_enemy_hud_right_gl(enemy);

        int hud_x = WINDOW_WIDTH - HUD_WIDTH - 2;
        int hud_y = WINDOW_HEIGHT - HUD_HEIGHT - 2 - 24;

        draw_text_gl(enemy->name, hud_x - 24, hud_y - 4, COLOR_TEXT_WHITE_FADE);
    }

    // 🧾 Zustand window
    if (state->zustand_visible && state->look_target) {
        const int zx = 10;
        const int zy = 40;
        const int zw = 298;
        const int zh = 150;

        // 1) Background fill (rect batch)
        SDL_Color bg = (SDL_Color){0, 0, 80, 180};
        batch_add_quad_gl(&rect_batch_gl,
                          zx + 2, zy + 2,
                          zw - 4, zh - 4,
                          0,0,1,1,
                          bg);

        // NOTE: Flush JUST this background now, so the frame can sit on top
        batch_flush_gl(&rect_batch_gl, g_programs[SHADER_COLOR],
                       0.0f, 0.0f, time_s, resx, resy);

        // Clear rect batch so later rects (selector, look highlight, etc.)
        // don’t re-draw this background over the frame.
        batch_clear_gl(&rect_batch_gl);

        // 2) Frame (units batch)
        draw_dialog_frame(zx, zy, zw, zh);

        // 3) Text inside with padding
        int text_x = zx + SUBTILE_SIZE + 4;
        int text_y = zy + SUBTILE_SIZE + 4;

        zeigeZustand_sdl(state->look_target, text_x, text_y, state->look_mode_page);
    }

    // 🎯 Look cursor highlight (world → screen)
    if (state->look_mode_active) {
        LookCursor cursor = get_look_cursor();

        float cam_x = camera_get_x();
        float cam_y = camera_get_y();

        int tx = cursor.x * TILE_SIZE + cam_x;
        int ty = cursor.y * TILE_SIZE + cam_y;

        draw_rect_gl(tx, ty, TILE_SIZE, TILE_SIZE, COLOR_TILE_OVERLAY);
    }

    // 🌐 Status Notification
    if (state->notifTimer > 0) {
        draw_text_gl(state->statusNotification,
                     WINDOW_WIDTH / 2 - 120,
                     WINDOW_HEIGHT - 60,
                     COLOR_YELLOW);
        state->notifTimer--;
    }

    (void)time_s; (void)resx; (void)resy;
}

void zeigeZustand_sdl(const Kaempfer* k, int x, int y, int page) {

    char buffer[128];

    if (page == 0) {
        // 🧍 Basic Identity & Stats
        snprintf(buffer, sizeof(buffer), "%s", k->name);
        draw_text_gl(buffer, x, y, COLOR_WHITE); y += 14;

        // 📈 XP & Level
        snprintf(buffer, sizeof(buffer), "Level: %d", k->level);
        draw_text_gl(buffer, x, y, COLOR_WHITE); y += 14;

        snprintf(buffer, sizeof(buffer), "XP: %u / %u", k->xp, xp_for_next_level(k->level));
        draw_text_gl(buffer, x, y, COLOR_WHITE); y += 14;

        // 💰 Currency
        snprintf(buffer, sizeof(buffer), "Gold: %d", k->gold);
        draw_text_gl(buffer, x, y, COLOR_WHITE); y += 14;

        // 🧬 Attributes
        snprintf(buffer, sizeof(buffer), "Power: %s", getKraftBeschreibung(k->Kraft));
        draw_text_gl(buffer, x, y, COLOR_WHITE); y += 14;

        snprintf(buffer, sizeof(buffer), "Speed: %s", getGeschwBeschreibung(k->Geschwindigkeit));
        draw_text_gl(buffer, x, y, COLOR_WHITE); y += 14;

        snprintf(buffer, sizeof(buffer), "Skill: %s", getWaffenBeschreibung(k->Waffenfertigkeit));
        draw_text_gl(buffer, x, y, COLOR_WHITE); y += 14;

        snprintf(buffer, sizeof(buffer), "Cons.: %s", getKonstitutionBeschreibung(k->Konstitution));
        draw_text_gl(buffer, x, y, COLOR_WHITE); y += 28;

        // ⚔️ Equipped Weapon
        if (k->currentWeaponPtr && !is_poisoned_ptr((void*)k->currentWeaponPtr)) {

            snprintf(buffer, sizeof(buffer), "  Weapon: %s", k->currentWeaponPtr->name);
        } else {
            snprintf(buffer, sizeof(buffer), "  Weapon: (none)");
        }

        draw_text_gl(buffer, x, y, COLOR_WHITE); y += 14;

        // Offset for the right side
        int x_right = x + 132;
        int y_right = y - 140;

        // 🛡️ Terrain Defense Display
        uint8_t effectiveDefense = calc_effective_defense(k);
        snprintf(buffer, sizeof(buffer), "Defense: %d%%", effectiveDefense);
        draw_text_gl(buffer, x_right, y_right, COLOR_WHITE);
        y_right += 14;

        // 🛡️ Equipped Armor
        if (k->ruestungAnzahl > 0) {
            draw_text_gl("Armor:", x_right, y_right, COLOR_WHITE); y_right += 14;
            for (uint8_t i = 0; i < k->ruestungAnzahl; ++i) {
                const RuestungsElement* r = k->ruestung_ptr[i];
                if (!r) continue; // safety
                snprintf(buffer, sizeof(buffer), "%s", r->name);
                draw_text_gl(buffer, x_right, y_right, COLOR_WHITE); y_right += 14;
            }
        }
    } else if (page >= 1) {
        // 🧮 Count actual wounds (exclude E_OK and C_UNVERLETZT)
        int actual_wounds = 0;
        for (uint8_t i = 0; i < TZ_COUNT; ++i) {
            if (k->zonenEffekt[i] != E_OK && k->zonenZustand[i] != C_UNVERLETZT) {
                actual_wounds++;
            }
        }

        int total_pages = (actual_wounds + MAX_WOUNDS_PER_PAGE - 1) / MAX_WOUNDS_PER_PAGE;
        if (total_pages < 1) total_pages = 1;

        // ✅ Clamp page to valid range
        if (page > total_pages) page = total_pages;

        int wound_start = (page - 1) * MAX_WOUNDS_PER_PAGE;
        int wound_end = wound_start + MAX_WOUNDS_PER_PAGE;
        int wounds_rendered = 0;

        // 🧾 Page Header
        snprintf(buffer, sizeof(buffer), "Wounds (Page %d/%d):", page, total_pages);
        draw_text_gl(buffer, x, y, COLOR_WHITE); y += 14;

        // 🚨 Wound Entries
        for (uint8_t i = 0; i < TZ_COUNT; ++i) {
            Condition c = k->zonenZustand[i];
            Effect e = k->zonenEffekt[i];

            if (e != E_OK && c != C_UNVERLETZT) {
                if (wounds_rendered >= wound_start && wounds_rendered < wound_end) {
                    snprintf(buffer, sizeof(buffer), "%s > %s (%s)", zoneNames[i], effectNames[e], conditionNames[c]);
                    draw_text_gl(buffer, x, y, COLOR_WHITE); y += 14;
                }
                wounds_rendered++;
            }
        }

        // 💀 Status
        const char* zustand = k->istTot ? "Dead" : (k->istBewusstlos ? "Out Cold" : "Able");
        y += 14;
        snprintf(buffer, sizeof(buffer), "  Status: %s", zustand);
        draw_text_gl(buffer, x, y, COLOR_WHITE);
    }
}

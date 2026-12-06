
// starting_menu.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_context.h"
#include "starting_menu.h"
#include "SDL_colors.h"
#include "OpenGL_offscreen.h"
#include "frame_time.h"
#include "hero_creation.h"
#include "OpenGL_shaders.h"

enum {  MAIN_ITEM_COUNT  =   3,
        SETUP_ITEM_COUNT =   5,
        INPUT_DELAY_MS   = 150  };

#define ANIM_SPEED        2.4f
#define MAX_SCALE         1.2f
#define MIN_SCALE         1.0f

// Create a StartMenu with GL resources
StartMenu* start_menu_create_gl(TTF_Font* font,
                                GLTexture background_gl,
                                SpriteSheet* sm_cursor_sprite) {
    StartMenu* m = calloc(1, sizeof(StartMenu));
    if (!m) return NULL;

    m->font = font;
    m->background_gl = background_gl;
    m->sm_cursor_sprite = sm_cursor_sprite;
    m->state = START_MENU_MAIN;
    m->selected_index = 0;
    m->animation_timer = 0.0f;
    m->last_input_time = 0;

    const char* main_labels[] = {"New Game", "Continue", "Quit"};

    const char* setup_labels[] = {
        "Enter Name", "Select Species", "Select Gender",
        "Select Class", "Begin Adventure"
    };

    m->main_item_count = MAIN_ITEM_COUNT;
    m->main_items = calloc(MAIN_ITEM_COUNT, sizeof(StartMenuItem));
    if (!m->main_items) goto fail;

    for (int i = 0; i < MAIN_ITEM_COUNT; ++i) {
        m->main_items[i].text = strdup(main_labels[i]);
        if (!m->main_items[i].text) goto fail;

        m->main_items[i].is_selected = (i == 0);
        m->main_items[i].scale = 1.0f;
        m->main_items[i].rect.y = 80 + i * 40;
        TTF_SizeText(font, main_labels[i],
                     &m->main_items[i].rect.w,
                     &m->main_items[i].rect.h);
    }

    m->setup_item_count = SETUP_ITEM_COUNT;
    m->setup_items = calloc(SETUP_ITEM_COUNT, sizeof(StartMenuItem));
    if (!m->setup_items) goto fail;

    for (int i = 0; i < SETUP_ITEM_COUNT; ++i) {
        m->setup_items[i].text = strdup(setup_labels[i]);
        if (!m->setup_items[i].text) goto fail;

        m->setup_items[i].is_selected = (i == 0);
        m->setup_items[i].scale = 1.0f;
        m->setup_items[i].rect.y = 80 + i * 24;
        TTF_SizeText(font, setup_labels[i],
                     &m->setup_items[i].rect.w,
                     &m->setup_items[i].rect.h);
    }

    return m;

fail:
    start_menu_destroy(m);
    return NULL;
}

void start_menu_destroy(StartMenu* m) {
    if (!m) return;

    if (m->main_items) {
        for (int i = 0; i < m->main_item_count; ++i)
            free(m->main_items[i].text);
        free(m->main_items);
    }

    if (m->setup_items) {
        for (int i = 0; i < m->setup_item_count; ++i)
            free(m->setup_items[i].text);
        free(m->setup_items);
    }

    free(m);
}

static bool is_key(SDL_Keycode code, SDL_Keycode a, SDL_Keycode b) {
    return code == a || code == b;
}

static const char* get_class_name(int index) {
    switch (index) {
        case CLASS_INFILTRATOR: return "Infiltrator";
        case CLASS_BRUTE:       return "Brute";
        case CLASS_STRIKER:     return "Striker";
        case CLASS_ZOMBIE:      return "Zombie";
        default: return "???";
    }
}

void start_menu_tick_gl(StartMenu* menu,
                        SDL_Event* event,
                        int* game_state_flag) {

    // Advance animation timer by actual frame delta
    menu->animation_timer += g_frame_time.delta_s;
    Uint32 now = g_frame_time.ticks;

    if (event->type == SDL_QUIT) {
        menu->state = START_MENU_EXIT;
        return;
    }

    // 🎮 Keyboard Input
    if (event->type == SDL_KEYDOWN &&
        now - menu->last_input_time > INPUT_DELAY_MS) {

        SDL_Keycode key = event->key.keysym.sym;
        StartMenuItem* items = (menu->state == START_MENU_MAIN)
            ? menu->main_items : menu->setup_items;
        int count = (menu->state == START_MENU_MAIN)
            ? menu->main_item_count : menu->setup_item_count;

        // 🔼 Navigate Up/Down
        if (is_key(key, SDLK_UP, SDLK_w)) {
            items[menu->selected_index].is_selected = false;
            menu->selected_index = (menu->selected_index - 1 + count) % count;
            items[menu->selected_index].is_selected = true;
            play_sound("nav");
        } else if (is_key(key, SDLK_DOWN, SDLK_s)) {
            items[menu->selected_index].is_selected = false;
            menu->selected_index = (menu->selected_index + 1) % count;
            items[menu->selected_index].is_selected = true;
            play_sound("nav");
        }

        // ⏪ Return to Main Menu
        else if (key == SDLK_ESCAPE && menu->state == START_MENU_HERO_SETUP) {
            menu->state = START_MENU_MAIN;
            menu->selected_index = 0;
            for (int i = 0; i < menu->main_item_count; ++i)
                menu->main_items[i].is_selected = (i == 0);
            SDL_StopTextInput();
            play_sound("nav");
        }

        // ⚙️ Hero Setup Logic
        else if (menu->state == START_MENU_HERO_SETUP) {
            bool is_species_selected = (menu->selected_index == 1);
            bool is_gender_selected  = (menu->selected_index == 2);
            bool is_class_selected   = (menu->selected_index == 3);

            // ◀️ Previous
            if (is_key(key, SDLK_a, SDLK_h)) {
                if (is_species_selected) {
                    selected_species = (selected_species + 2) % 3;
                    selected_gender_index = 0;
                } else if (is_gender_selected) {
                    int gender_count = get_gender_count_for_species(selected_species);
                    selected_gender_index = (selected_gender_index + gender_count - 1) % gender_count;
                } else if (is_class_selected) {
                    selected_class = (selected_class + 3) % 4;
                }
                play_sound("nav");
            }

            // ▶️ Next
            else if (is_key(key, SDLK_d, SDLK_l)) {
                if (is_species_selected) {
                    selected_species = (selected_species + 1) % 3;
                    selected_gender_index = 0;
                } else if (is_gender_selected) {
                    int gender_count = get_gender_count_for_species(selected_species);
                    selected_gender_index = (selected_gender_index + 1) % gender_count;
                } else if (is_class_selected) {
                    selected_class = (selected_class + 1) % 4;
                }
                play_sound("nav");
            }

            // ⌫ Name Input
            else if (menu->selected_index == 0 && key == SDLK_BACKSPACE) {
                int len = strlen(custom_name);
                if (len > 0) custom_name[len - 1] = '\0';
                play_sound("nav");
            }

            // ✅ Confirm Setup
            else if (key == SDLK_RETURN || key == SDLK_SPACE) {
                if (menu->selected_index == 4) {
                    *game_state_flag = MENU_NEW_GAME;
                    SDL_StopTextInput();
                }
                play_sound("confirm");
            }
        }

        // 🏁 Confirm on Main Menu
        else if (menu->state == START_MENU_MAIN &&
                 (key == SDLK_RETURN || key == SDLK_SPACE)) {
            play_sound("confirm");
            switch (menu->selected_index) {
                case 0:
                    menu->state = START_MENU_HERO_SETUP;
                    menu->selected_index = 0;
                    SDL_StartTextInput();
                    break;
                case 1:
                    *game_state_flag = MENU_CONTINUE;
                    break;
                case 2:
                    menu->state = START_MENU_EXIT;
                    return;
            }
        }

        menu->last_input_time = now;
    }

    // 🖱️ Mouse Input
    if (event->type == SDL_MOUSEMOTION || event->type == SDL_MOUSEBUTTONDOWN) {
        int mx = event->motion.x / SCALE;
        int my = event->motion.y / SCALE;

        StartMenuItem* items = (menu->state == START_MENU_MAIN)
            ? menu->main_items : menu->setup_items;
        int count = (menu->state == START_MENU_MAIN)
            ? menu->main_item_count : menu->setup_item_count;

        for (int i = 0; i < count; ++i) {
            if (menu->state == START_MENU_HERO_SETUP && i == 0) continue; // skip Name field

            SDL_Rect r = items[i].rect;
            r.x = (384 - r.w) / 2;
            r.y += (menu->state == START_MENU_HERO_SETUP) ? 24 : 0;

            if (mx >= r.x && mx <= r.x + r.w &&
                my >= r.y && my <= r.y + r.h) {
                items[menu->selected_index].is_selected = false;
                menu->selected_index = i;
                items[i].is_selected = true;

                if (event->type == SDL_MOUSEBUTTONDOWN) {
                    if (event->button.button == SDL_BUTTON_LEFT) {
                        SDL_Event fake_event = {0};
                        fake_event.type = SDL_KEYDOWN;
                        fake_event.key.keysym.sym = SDLK_RETURN;
                        start_menu_tick_gl(menu, &fake_event, game_state_flag);
                    } else if (event->button.button == SDL_BUTTON_RIGHT &&
                               menu->state == START_MENU_HERO_SETUP) {
                        if (i == 1) {
                            selected_species = (selected_species + 2) % 3;
                            selected_gender_index = 0;
                        } else if (i == 2) {
                            int gender_count = get_gender_count_for_species(selected_species);
                            selected_gender_index = (selected_gender_index + gender_count - 1) % gender_count;
                        } else if (i == 3) {
                            selected_class = (selected_class + 3) % 4;
                        }
                        play_sound("nav");
                    }
                }
            }
        }
    }

    // 📝 Text Input
    if (event->type == SDL_TEXTINPUT &&
        menu->state == START_MENU_HERO_SETUP &&
        menu->selected_index == 0) {
        if (strlen(custom_name) + strlen(event->text.text) < MAX_NAME_LEN - 1) {
            strncat(custom_name, event->text.text,
                    MAX_NAME_LEN - strlen(custom_name) - 1);
            play_sound("nav");
        }
    }

    // 🌀 Animate Menu Items
    StartMenuItem* items = (menu->state == START_MENU_MAIN)
        ? menu->main_items : menu->setup_items;
    int count = (menu->state == START_MENU_MAIN)
        ? menu->main_item_count : menu->setup_item_count;

    for (int i = 0; i < count; ++i) {
        items[i].scale = items[i].is_selected
            ? 1.0f + (MAX_SCALE - 1.0f) *
                     (0.5f + 0.5f * sinf(menu->animation_timer * ANIM_SPEED))
            : MIN_SCALE;
    }
}

void start_menu_render_gl(StartMenu* menu, float zoom) {

    float time_s = g_frame_time.ticks * 0.001f;
    float resx   = (float)g_off.width;
    float resy   = (float)g_off.height;

    // 🔲 Background quad (full screen)
    if (menu->background_gl.id) {

        menu_batch_gl.texture = menu->background_gl;
        batch_clear_gl(&menu_batch_gl);
        batch_add_quad_gl(&menu_batch_gl,
                          0, 0,
                          WINDOW_WIDTH, WINDOW_HEIGHT,
                          0, 0, 1, 1,
                          COLOR_WHITE);
        batch_flush_gl(&menu_batch_gl, g_programs[SHADER_BASIC],
                       0.0f, 0.0f, time_s, resx, resy);
    }

    // 📝 Menu items
    StartMenuItem* items = (menu->state == START_MENU_MAIN)
    ? menu->main_items : menu->setup_items;
    int count = (menu->state == START_MENU_MAIN)
    ? menu->main_item_count : menu->setup_item_count;
    const int visual_offset = (menu->state == START_MENU_HERO_SETUP) ? 24 : 0;

    batch_clear_gl(&units_batch_gl);
    batch_clear_gl(&cursor_batch_gl);

    for (int i = 0; i < count; ++i) {
        StartMenuItem* item = &items[i];
        int w = (int)(item->rect.w * item->scale * zoom);
        int h = (int)(item->rect.h * item->scale * zoom);
        int x = (384 - w) / 2;
        int y = item->rect.y + visual_offset;

        SDL_Color color = item->is_selected ? COLOR_GOLD : COLOR_ORANGE;
        char buffer[64] = {0};

        if (menu->state == START_MENU_HERO_SETUP) {
            switch (i) {
                case 0: snprintf(buffer,sizeof(buffer),"Name: %s", custom_name); break;
                case 1: snprintf(buffer,sizeof(buffer),"Species: %s", get_species_name(selected_species)); break;
                case 2: {
                    const char* gender_str = get_gender_name(selected_species, selected_gender_index);
                    snprintf(buffer,sizeof(buffer),"Gender: %s", gender_str);
                    break;
                }
                case 3: snprintf(buffer,sizeof(buffer),"Class: %s", get_class_name(selected_class)); break;
                case 4: snprintf(buffer,sizeof(buffer),"Begin Adventure"); break;
            }
            draw_text_gl(buffer, x, y, color);
        } else {
            draw_text_gl(item->text, x, y, color);
        }

        // ▶ Cursor sprite -> units_batch_gl
        if (item->is_selected && menu->sm_cursor_sprite) {
            int src_x = menu->sm_cursor_sprite->atlas_col * (TILE_SIZE * 6 + 1);
            int src_y = menu->sm_cursor_sprite->atlas_row * (TILE_SIZE + 1);

            float u0 = src_x / (float)atlas_units_width;
            float v0 = src_y / (float)atlas_units_height;
            float u1 = (src_x + TILE_SIZE) / (float)atlas_units_width;
            float v1 = (src_y + TILE_SIZE) / (float)atlas_units_height;

            float draw_x = (float)(x - TILE_SIZE);
            float draw_y = (float)y + (float)h / 2.0f - (float)TILE_SIZE / 2.0f;

            batch_add_quad_gl(&units_batch_gl,
                              draw_x, draw_y,
                              (float)TILE_SIZE, (float)TILE_SIZE,
                              u0, v0, u1, v1, COLOR_WHITE);
        }
    }

    // 📊 Stat preview bars
    if (menu->state == START_MENU_HERO_SETUP) {
        static Kaempfer cached_preview = {0};
        static bool preview_initialized = false;
        static int last_species=-1,last_gender=-1,last_class=-1;

        if (!preview_initialized ||
            selected_species!=last_species ||
            selected_gender_index!=last_gender ||
            selected_class!=last_class) {
            cached_preview = (Kaempfer){0};
        cached_preview.is_preview = true;
        cached_preview.Kraft=1;
        cached_preview.Geschwindigkeit=1;
        cached_preview.Waffenfertigkeit=1;
        cached_preview.Konstitution=1;
        cached_preview.species=selected_species;
        cached_preview.hero_class=selected_class;
        cached_preview.gender=selected_gender_index;

        apply_species_bonus(&cached_preview);
        apply_gender_bonus(&cached_preview);
        apply_class_bonus(&cached_preview);

        preview_initialized=true;
        last_species=selected_species;
        last_gender=selected_gender_index;
        last_class=selected_class;
            }

            Kaempfer* preview = &cached_preview;
            int stat_x=5, stat_y=5;
            int bar_width=150, bar_height=12;

            const char* labels[]={"Power","Speed","Skill","Cons."};
            int values[]={preview->Kraft,preview->Geschwindigkeit,
                preview->Waffenfertigkeit,preview->Konstitution};

                draw_text_gl("Hero Cradle:", stat_x, stat_y, COLOR_DRAWGRAY);

                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, g_white.id);
                GLint uTexLoc = glGetUniformLocation(g_programs[SHADER_BASIC], "u_tex");
                glUniform1i(uTexLoc, 0);


                for (int i=0;i<4;i++) {

                    char line[32];
                    int line_y=stat_y+(i+1)*20;
                    snprintf(line,sizeof(line),"%s: %d",labels[i],values[i]);
                    draw_text_gl(line, stat_x, line_y, COLOR_LABEL);

                    // Outline bar
                    batch_add_quad_gl(&solid_batch_gl,
                                      stat_x+100, line_y,
                                      bar_width, bar_height,
                                      0,0,1,1, COLOR_BAR_OUTLINE);

                    // Pick base fill color by value
                    SDL_Color bar_fill;
                    if (values[i] <= 2) {
                        bar_fill = COLOR_BAR_RED;
                    } else if (values[i] >= 9) {
                        bar_fill = COLOR_BAR_GREEN;
                    } else {
                        bar_fill = COLOR_BAR_BLUE;
                    }

                    int margin = 2; // pixels inset
                    for (int dy = 0; dy < bar_height - margin*2; dy++) {
                        float t = (float)dy / (bar_height - margin*2);
                        SDL_Color grad = {
                            (Uint8)(bar_fill.r * (1.0f - 0.2f*t)),
                            (Uint8)(bar_fill.g * (1.0f - 0.2f*t)),
                            (Uint8)(bar_fill.b * (1.0f - 0.2f*t)),
                            bar_fill.a
                        };
                        batch_add_quad_gl(&solid_batch_gl,
                                          stat_x+100+margin, line_y+margin+dy,
                                          values[i]*10 - margin*2, 1.0f,
                                          0,0,1,1, grad);
                    }
                }

                batch_flush_gl(&solid_batch_gl, g_programs[SHADER_BASIC],
                               0,0,time_s,resx,resy);
    }

    // 🖱️ Mouse cursor
    render_cursor_gl(); // -> OLD effects_batch_gl; NEW wurm_food_batch_gl

    // Flush text
    flush_text_batches(g_programs[SHADER_TEXT_RAINBOW],
                       0.0f, 0.0f,
                       g_frame_time.ticks * 0.001f,
                       (float)g_off.width,
                       (float)g_off.height);

    // Flush units batch once at the end
    batch_flush_gl(&cursor_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, time_s, resx, resy);

    batch_flush_gl(&units_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, time_s, resx, resy);

}

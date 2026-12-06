

//  dialog_box.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "dialog_box.h"
#include "InputManager.h"
#include "OpenGL_context.h"
#include "OpenGL_shaders.h"
#include "SDL.h"
#include "SDL_colors.h"
#include "frame_time.h"
#include "menu_render.h"  // for draw_rect, draw_text
#include <string.h>
#include "sprite_renderer.h"

static inline void safe_strcpy_trunc(char *dst, size_t dst_size, const char *src) {
    if (dst_size == 0) return;

    size_t len = strlen(src);
    if (len >= dst_size)
        len = dst_size - 1;

    memcpy(dst, src, len);
    dst[len] = '\0';
}

void show_dialogf(GameState* state, const char* format, ...) {
    char msg[128];

    va_list args;
    va_start(args, format);
    vsnprintf(msg, sizeof(msg), format, args);
    va_end(args);

    show_dialog(state, msg);
}

void show_dialog(GameState* state, const char* text) {
    state->menu_state = MENU_DIALOG;
    state->dialog_box.active = true;

    safe_strcpy_trunc(state->dialog_box.lines[0],
                      MAX_DIALOG_TEXT_LENGTH,
                      text);

    state->dialog_box.current_line = 0;
    state->dialog_box.total_lines  = 1;
    state->dialog_opened_at        = g_frame_time.ticks;
}

// 🗨️ Multi-line dialog support
void show_dialog_lines(GameState* state, const char** lines, int line_count) {
    state->menu_state              = MENU_DIALOG;
    state->dialog_box.active       = true;
    state->dialog_box.current_line = 0;

    state->dialog_box.total_lines =
    (line_count > MAX_DIALOG_LINES) ? MAX_DIALOG_LINES : line_count;

    for (int i = 0; i < state->dialog_box.total_lines; i++) {
        safe_strcpy_trunc(state->dialog_box.lines[i],
                          MAX_DIALOG_TEXT_LENGTH,
                          lines[i]);
    }
}

void handle_dialog_input_im(GameState* state, InputManager* input) {
    if (!state->dialog_box.active) return;

    // Ignore inputs for a short window right after opening
    Uint32 now = g_frame_time.ticks;
    if (now - state->dialog_opened_at < 120) {
        return;
    }

    if (input->space.justPressed || input->enter.justPressed) {
        if (state->dialog_box.current_line < state->dialog_box.total_lines - 1) {
            state->dialog_box.current_line++;
        } else {
            state->dialog_box.active = false;
            state->menu_state = MENU_CLOSED;
        }
    }

    if (input->escape.justPressed) {
        state->dialog_box.active = false;
        state->menu_state = MENU_CLOSED;
    }
}

static void wrap_text(const char* src,
               char out_lines[MAX_DIALOG_LINES][MAX_DIALOG_TEXT_LENGTH],
               int max_width_px,
               int* out_line_count) {

    char buffer[256];
    safe_strcpy_trunc(buffer, sizeof(buffer), src);

    char* token = strtok(buffer, " ");
    char line[256] = {0};
    int line_index = 0;

    while (token && line_index < MAX_DIALOG_LINES) {
        char test[256];

        size_t line_len = strlen(line);
        size_t tok_len  = strlen(token);

        if (line_len > sizeof(test) - 2)
            line_len = sizeof(test) - 2;
        if (tok_len > sizeof(test) - 2 - line_len)
            tok_len = sizeof(test) - 2 - line_len;

        memcpy(test, line, line_len);
        memcpy(test + line_len, token, tok_len);
        test[line_len + tok_len] = ' ';
        test[line_len + tok_len + 1] = '\0';

        int w = measure_text_width(test);

        if (w > max_width_px) {
            safe_strcpy_trunc(out_lines[line_index],
                              MAX_DIALOG_TEXT_LENGTH,
                              line);
            line_index++;

            line[0] = '\0';
        }

        size_t cur_len = strlen(line);
        if (cur_len + tok_len + 2 < sizeof(line)) {
            memcpy(line + cur_len, token, tok_len);
            line[cur_len + tok_len] = ' ';
            line[cur_len + tok_len + 1] = '\0';
        }

        token = strtok(NULL, " ");
    }

    if (line_index < MAX_DIALOG_LINES) {
        safe_strcpy_trunc(out_lines[line_index],
                          MAX_DIALOG_TEXT_LENGTH,
                          line);
        line_index++;
    }

    *out_line_count = line_index;
}

void draw_dialog_box(GameState* state, const char* override_text) {

    const int x = 16;
    const int y = WINDOW_HEIGHT - 96;
    const int w = WINDOW_WIDTH - 32;
    const int h = 80;

    // 1. Blue background first
    SDL_Color bg = (SDL_Color){0, 0, 128, 128};
    batch_add_quad_gl(&rect_batch_gl,
                      x + 2, y + 2,
                      w - 4, h - 4,
                      0,0,1,1,
                      bg);

    batch_flush_gl(&rect_batch_gl,
                   g_programs[SHADER_COLOR],
                   0,0,
                   g_frame_time.ticks * 0.001f,
                   WINDOW_WIDTH, WINDOW_HEIGHT);

    // 2. Frame on top (9-slice)
    draw_dialog_frame(x, y, w, h);

    batch_flush_gl(&units_batch_gl,
                   g_programs[SHADER_BASIC],
                   0, 0,
                   g_frame_time.ticks * 0.001f,
                   WINDOW_WIDTH, WINDOW_HEIGHT);

    // 3. Text inside inner area
    char wrapped[MAX_DIALOG_LINES][MAX_DIALOG_TEXT_LENGTH];
    int line_count = 0;

    const char* text = override_text ? override_text
    : state->dialog_box.lines[state->dialog_box.current_line];

    int text_max_width = w - 16;
    wrap_text(text, wrapped, text_max_width, &line_count);

    int ty = y + SUBTILE_SIZE + 4;

    for (int i = 0; i < line_count; i++) {
        draw_text_gl(wrapped[i], x + 12, ty, COLOR_TEXT);
        ty += 16;
    }

    draw_text_gl("▼", x + w - 20, y + h - 20, COLOR_TEXT);
}

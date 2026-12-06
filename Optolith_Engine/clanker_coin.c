
// TODO: Only End game when a button is pressed (not automatically) as soon as one End is reached.
// TODO replace 3x Buttons with BUY, SELL & EXIT sprites (from commands.png)

// 🪙 "I’d buy that for a Clanker!"

// clanker_coin.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "OpenGL_sprite_batch.h"
#include "clanker_coin.h"
#include "SDL.h"
#include "SDL_colors.h"
#include "frame_time.h"

#ifdef __EMSCRIPTEN__
// 🚫 SSE2 intrinsics not supported in WebAssembly
#else
#include <emmintrin.h>  // ✅ SSE2 intrinsics for native builds
#endif

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <math.h>

enum {
    NUM_Y_LABELS = 10,

    UPDATE_INTERVAL_MS = 250,

    VICTORY_CHANNEL = 7,

    MAX_SPARKS  = 32
};

extern GLuint g_programs[SHADER_COUNT];

float stock_values[GRID_X] = {0};
float next_stock_value = 0;

static Spark buy_sparks[MAX_SPARKS];
static Spark sell_sparks[MAX_SPARKS];

static MarkerBuffer buy_markers = {0};
static MarkerBuffer sell_markers = {0};

static float current_time = 0;
static int shock_cooldown_frames = 40;

// ✨ Spawn a spark
static void spawn_spark(Spark* sparks, int max, int x, int y, int w, int h) {
    for (int i = 0; i < max; i++) {
        if (sparks[i].lifetime <= 0) {
            sparks[i].x = x + rand() % w;
            sparks[i].y = y + rand() % h;
            sparks[i].lifetime = 10 + rand() % 10;
            break;
        }
    }
}

static void draw_sparks_gl(Spark* sparks, int count) {
    SDL_Color spark_color = COLOR_SPARK;

    #ifdef __EMSCRIPTEN__
    // Scalar fallback for WASM
    for (int i = 0; i < count; i++) {
        if (sparks[i].lifetime > 0) {
            int dx = rand() % 3 - 1;
            int dy = rand() % 3 - 1;
            batch_add_quad_gl(&clanker_solid_batch,
                              (float)(sparks[i].x + dx),
                              (float)(sparks[i].y + dy),
                              1.0f, 1.0f,
                              0,0,1,1,
                              spark_color);
            sparks[i].lifetime--;
        }
    }
    #else
    // SIMD loop still computes lifetimes, but actual draw is a quad
    int simd_limit = count - 3;
    for (int i = 0; i <= simd_limit; i += 4) {
        __m128i lifetimes = _mm_set_epi32(
            sparks[i+3].lifetime,
            sparks[i+2].lifetime,
            sparks[i+1].lifetime,
            sparks[i+0].lifetime
        );
        __m128i zero = _mm_setzero_si128();
        __m128i mask = _mm_cmpgt_epi32(lifetimes, zero);
        int active_mask = _mm_movemask_epi8(mask);
        if (active_mask == 0) continue;

        for (int j = 0; j < 4; j++) {
            if (sparks[i+j].lifetime > 0) {
                int dx = rand() % 3 - 1;
                int dy = rand() % 3 - 1;
                batch_add_quad_gl(&clanker_solid_batch,
                                  (float)(sparks[i+j].x + dx),
                                  (float)(sparks[i+j].y + dy),
                                  1.0f, 1.0f,
                                  0,0,1,1,
                                  spark_color);
                sparks[i+j].lifetime--;
            }
        }
    }
    // Tail loop
    for (int i = simd_limit + 4; i < count; i++) {
        if (sparks[i].lifetime > 0) {
            int dx = rand() % 3 - 1;
            int dy = rand() % 3 - 1;
            batch_add_quad_gl(&clanker_solid_batch,
                              (float)(sparks[i].x + dx),
                              (float)(sparks[i].y + dy),
                              1.0f, 1.0f,
                              0,0,1,1,
                              spark_color);
            sparks[i].lifetime--;
        }
    }
    #endif

}

static void draw_grid_gl(TTF_Font* font, int window_w, int window_h) {
    (void)font;
    (void)window_h;

    const int graph_top    = (int)(120 * SCALE_Y);
    const int graph_bottom = (int)(480 * SCALE_Y);
    const int graph_margin = (int)(80 * SCALE_X);

    const int graph_height = graph_bottom - graph_top;
    const int graph_width  = window_w - 2 * graph_margin;

    // Gradient background behind graph
    for (int i = 0; i < graph_height; i++) {
        int alpha = 40 + (i * 215 / graph_height);
        SDL_Color color = COLOR_DARKBLUE;
        color.a = alpha;     // override alpha

        batch_add_quad_gl(&clanker_solid_batch,
                          (float)graph_margin,
                          (float)(graph_top + i),
                          (float)graph_width,
                          1.0f,
                          0,0,1,1,
                          color);
    }

    // Compute min/max prices (same logic as before)
    float min_price, max_price;
    #ifdef __EMSCRIPTEN__
    min_price = stock_values[0];
    max_price = stock_values[0];
    for (int i = 1; i < GRID_X; i++) {
        if (stock_values[i] < min_price) min_price = stock_values[i];
        if (stock_values[i] > max_price) max_price = stock_values[i];
    }
    #else
    __m128 min_vec = _mm_loadu_ps(&stock_values[0]);
    __m128 max_vec = min_vec;
    int simd_limit = GRID_X - 3;
    for (int i = 4; i <= simd_limit; i += 4) {
        __m128 v = _mm_loadu_ps(&stock_values[i]);
        min_vec = _mm_min_ps(min_vec, v);
        max_vec = _mm_max_ps(max_vec, v);
    }
    float min_arr[4], max_arr[4];
    _mm_storeu_ps(min_arr, min_vec);
    _mm_storeu_ps(max_arr, max_vec);
    min_price = min_arr[0];
    max_price = max_arr[0];
    for (int i = 1; i < 4; i++) {
        if (min_arr[i] < min_price) min_price = min_arr[i];
        if (max_arr[i] > max_price) max_price = max_arr[i];
    }
    for (int i = simd_limit + 4; i < GRID_X; i++) {
        if (stock_values[i] < min_price) min_price = stock_values[i];
        if (stock_values[i] > max_price) max_price = stock_values[i];
    }
    #endif

    if (next_stock_value < min_price) min_price = next_stock_value;
    if (next_stock_value > max_price) max_price = next_stock_value;

    if (max_price - min_price < 10.0f) {
        float center = (max_price + min_price) / 2.0f;
        min_price = center - 5.0f;
        max_price = center + 5.0f;
    }

    float padding = (max_price - min_price) * 0.1f;
    min_price -= padding;
    max_price += padding;

    int num_y_intervals = NUM_Y_LABELS - 1;
    int box_height = graph_height / num_y_intervals;

    SDL_Color grid_color = COLOR_GRID;

    // Vertical grid lines
    for (int i = 0; i <= GRID_X; i++) {
        int x = graph_margin + i * graph_width / GRID_X;
        batch_add_quad_gl(&clanker_solid_batch,
                          (float)x, (float)graph_top,
                          1.0f, (float)graph_height,
                          0,0,1,1,
                          grid_color);
    }

    // Horizontal grid lines + dynamic labels
    for (int i = 0; i <= num_y_intervals; i++) {
        int y = graph_top + i * box_height;
        batch_add_quad_gl(&clanker_solid_batch,
                          (float)graph_margin, (float)y,
                          (float)graph_width, 1.0f,
                          0,0,1,1,
                          grid_color);

        float value = max_price - i * (max_price - min_price) / num_y_intervals;
        char buf[20];
        sprintf(buf, "$%.0f", (double)value);

        draw_text_gl(buf,
                     (int)(10 * SCALE_X),
                     y - (int)(8 * SCALE_Y),
                     COLOR_WHITE_FULL);
    }
}

// Define a vertex struct matching shader attributes
typedef struct {
    float x, y;      // a_pos
    float r, g, b, a; // a_color
    float u, v;      // a_uv
} LineVertex;

static void draw_graph_core_gl(int window_w, int window_h,
                               float min_price, float max_price, float price_range)
{
    (void)window_h;
    (void)max_price;

    const int   graph_top     = (int)(120.0f * SCALE_Y);
    const int   graph_bottom  = (int)(480.0f * SCALE_Y);
    const int   graph_margin  = (int)(80.0f  * SCALE_X);
    const int   graph_height  = graph_bottom - graph_top;
    const int   graph_width_i = window_w - 2 * graph_margin;
    const float graph_width   = (float)graph_width_i;

    float norm_buffer[GRID_X];
    int   y_buffer[GRID_X];

    #ifndef __EMSCRIPTEN__
    int simd_limit = GRID_X - 3;
    #endif

    #ifdef __EMSCRIPTEN__
    for (int i = 0; i < GRID_X; i++) {
        float norm = (stock_values[i] - min_price) / price_range;
        norm_buffer[i] = norm;
        y_buffer[i] = graph_bottom - (int)(norm * (float)graph_height);
    }
    #else
    __m128 min_vec    = _mm_set1_ps(min_price);
    __m128 range_vec  = _mm_set1_ps(price_range);
    __m128 height_vec = _mm_set1_ps((float)graph_height);
    __m128 bottom_vec = _mm_set1_ps((float)graph_bottom);

    for (int i = 0; i <= simd_limit; i += 4) {
        __m128 values = _mm_loadu_ps(&stock_values[i]);
        __m128 norm   = _mm_div_ps(_mm_sub_ps(values, min_vec), range_vec);
        __m128 y      = _mm_sub_ps(bottom_vec, _mm_mul_ps(norm, height_vec));

        _mm_storeu_ps(&norm_buffer[i], norm);

        float y_vals[4];
        _mm_storeu_ps(y_vals, y);
        for (int j = 0; j < 4; j++)
            y_buffer[i+j] = (int)y_vals[j];
    }
    for (int i = simd_limit+4; i < GRID_X; i++) {
        float norm = (stock_values[i] - min_price) / price_range;
        norm_buffer[i] = norm;
        y_buffer[i] = graph_bottom - (int)(norm * (float)graph_height);
    }
    #endif

    // Build line vertices with color + dummy UV
    LineVertex lineVertices[GRID_X];
    const float invGridX = 1.0f / (float)GRID_X;

    for (int i = 0; i < GRID_X; i++) {
        float xf = (float)graph_margin + (float)i * (graph_width * invGridX);
        float yf = (float)y_buffer[i];
        lineVertices[i].x = xf;
        lineVertices[i].y = yf;
        lineVertices[i].r = 0.0f;  // bright green
        lineVertices[i].g = 1.0f;
        lineVertices[i].b = 0.5f;
        lineVertices[i].a = 1.0f;
        lineVertices[i].u = 0.0f;  // dummy UV
        lineVertices[i].v = 0.0f;
    }

    // Draw line strip
    glUseProgram(g_programs[SHADER_BASIC]);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_white.id);
    GLint uTexLoc = glGetUniformLocation(g_programs[SHADER_BASIC], "u_tex");
    glUniform1i(uTexLoc, 0);

    glLineWidth(2.0f);

    GLuint lineVAO = 0, lineVBO = 0;
    glGenVertexArrays(1, &lineVAO);
    glGenBuffers(1, &lineVBO);

    glBindVertexArray(lineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, lineVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(lineVertices), lineVertices, GL_DYNAMIC_DRAW);

    // Attribute 0 = a_pos (vec2)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(LineVertex), (void*)0);

    // Attribute 1 = a_color (vec4)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(LineVertex), (void*)(2*sizeof(float)));

    // Attribute 2 = a_uv (vec2)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(LineVertex), (void*)(6*sizeof(float)));

    glDrawArrays(GL_LINE_STRIP, 0, GRID_X);

    glBindVertexArray(0);
    glDeleteBuffers(1, &lineVBO);
    glDeleteVertexArrays(1, &lineVAO);

    // Spike fill
    for (int i = 1; i < GRID_X-1; i++) {
        float x_left_f   = (float)graph_margin + (float)(i - 1) * (graph_width * invGridX);
        float x_center_f = (float)graph_margin + (float)i       * (graph_width * invGridX);
        float x_right_f  = (float)graph_margin + (float)(i + 1) * (graph_width * invGridX);

        int y_left   = y_buffer[i-1];
        int y_center = y_buffer[i];
        int y_right  = y_buffer[i+1];

        bool is_sharp    = (y_center < y_left - 6) && (y_center < y_right - 6);
        bool is_balanced = abs(y_left - y_right) < 20;
        if (!is_sharp || !is_balanced) continue;

        int y_base       = (y_left + y_right) / 2;
        int spike_height = y_base - y_center;
        if (spike_height < 6) continue;

        for (int dy = 0; dy < spike_height; dy++) {
            float t = (float)dy / (float)spike_height;
            int alpha = (int)((1.0f - t) * 160.0f);
            if (alpha < 0) alpha = 0;

            SDL_Color spike_color = COLOR_SPIKE;
            spike_color.a = alpha;

            int   y   = y_center + dy;
            float xs  = x_center_f - ((x_center_f - x_left_f) * t);
            float xe  = x_center_f + ((x_right_f  - x_center_f) * t);
            float w   = xe - xs;
            if (w < 1.0f) w = 1.0f;

            batch_add_quad_gl(&clanker_solid_batch,
                              xs, (float)y,
                              w, 1.0f,
                              0,0,1,1,
                              spike_color);
        }
    }

    // Buy/Sell markers (keep quads)
    float time_span  = (float)GRID_X * ((float)UPDATE_INTERVAL_MS / 1000.0f);

    float time_now   = g_frame_time.ticks * 0.001f;

    float time_start = time_now - time_span;

    int buy_count = (buy_markers.count > MAX_MARKERS) ? MAX_MARKERS : buy_markers.count;
    for (int i = 0; i < buy_count; i++) {
        int index = (buy_markers.count - buy_count + i) % MAX_MARKERS;
        float t   = buy_markers.times[index];
        if (t >= time_start) {
            float norm_time = (t - time_start) / time_span;
            float x = (float)graph_margin + norm_time * graph_width;
            int   y = graph_bottom - (int)(((buy_markers.prices[index] - min_price) / price_range) * (float)graph_height);

            SDL_Color buy_color = COLOR_BUY;
            batch_add_quad_gl(&clanker_solid_batch, x, (float)graph_bottom,
                              1.0f, (float)(y - graph_bottom),
                              0,0,1,1, buy_color);


            int dot_size = (int)(8.0f * (float)SCALE_X);
            batch_add_quad_gl(&clanker_solid_batch,
                              x - (float)(dot_size/2), (float)(y - dot_size/2), // NOLINT(bugprone-integer-division)
            (float)dot_size, (float)dot_size,
                              0,0,1,1, buy_color);
        }
    }

    int sell_count = (sell_markers.count > MAX_MARKERS) ? MAX_MARKERS : sell_markers.count;
    for (int i = 0; i < sell_count; i++) {
        int index = (sell_markers.count - sell_count + i) % MAX_MARKERS;
        float t   = sell_markers.times[index];
        if (t >= time_start) {
            float norm_time = (t - time_start) / time_span;
            float x = (float)graph_margin + norm_time * graph_width;
            int   y = graph_bottom - (int)(((sell_markers.prices[index] - min_price) / price_range) * (float)graph_height);

            SDL_Color sell_color = COLOR_SELL;
            batch_add_quad_gl(&clanker_solid_batch, x, (float)graph_bottom,
                              1.0f, (float)(y - graph_bottom),
                              0,0,1,1, sell_color);


            int dot_size = (int)(8.0f * (float)SCALE_X);
            batch_add_quad_gl(&clanker_solid_batch,
                              x - (float)(dot_size/2), (float)(y - dot_size/2), // NOLINT(bugprone-integer-division)
            (float)dot_size, (float)dot_size,
                              0,0,1,1, sell_color);
        }
    }
    // Note: flushing clanker_solid_batch happens in render_frame_gl
}

static void draw_graph_overlay_gl(TTF_Font* font, int window_w, int window_h,
                                  float min_price, float max_price, float price_range)
{
    (void)font;
    (void)window_h;
    (void)window_w;
    (void)max_price;

    const int graph_top    = (int)(120 * SCALE_Y);
    const int graph_bottom = (int)(480 * SCALE_Y);
    const int graph_margin = (int)(80 * SCALE_X);
    const int graph_height = graph_bottom - graph_top;
    const int graph_width  = WINDOW_WIDTH - 2 * graph_margin;

    int y;
    #ifdef __EMSCRIPTEN__
    // Scalar fallback
    float norm = (stock_values[GRID_X - 1] - min_price) / price_range;
    y = graph_bottom - (int)(norm * graph_height);
    #else
    // SIMD version
    __m128 value_vec  = _mm_set1_ps(stock_values[GRID_X - 1]);
    __m128 min_vec    = _mm_set1_ps(min_price);
    __m128 range_vec  = _mm_set1_ps(price_range);
    __m128 height_vec = _mm_set1_ps((float)graph_height);
    __m128 bottom_vec = _mm_set1_ps((float)graph_bottom);

    __m128 norm_vec = _mm_div_ps(_mm_sub_ps(value_vec, min_vec), range_vec);
    __m128 y_vec    = _mm_sub_ps(bottom_vec, _mm_mul_ps(norm_vec, height_vec));

    float y_float;
    _mm_store_ss(&y_float, y_vec);
    y = (int)y_float;
    #endif

    int x = graph_margin + (GRID_X - 1) * graph_width / GRID_X;

    // 🎯 Pulse animation
    int pulse = (int)((6 + 2 * sinf(current_time * 4.0f)) * SCALE_X);
    SDL_Color pulse_color = COLOR_PULSE;

    // Draw pulsing marker as a quad
    batch_add_quad_gl(&clanker_solid_batch,
                      (float)(x - pulse),
                      (float)(y - pulse),
                      (float)(pulse * 2),
                      (float)(pulse * 2),
                      0,0,1,1,
                      pulse_color);

    // Display the current stock price
    char price_buf[20];
    sprintf(price_buf, " $%.0f", (double)stock_values[GRID_X - 1]);
    draw_text_gl(price_buf,
                 x + (int)(12 * SCALE_X),
                 y - (int)(8 * SCALE_Y),
                 COLOR_YELLOW);
}

static void draw_graph_gl(TTF_Font* font, int window_w, int window_h) {
    // Recalculate min/max and price range
    float min_price = stock_values[0];
    float max_price = stock_values[0];

    for (int i = 1; i < GRID_X; i++) {
        if (stock_values[i] < min_price) min_price = stock_values[i];
        if (stock_values[i] > max_price) max_price = stock_values[i];
    }

    if (next_stock_value < min_price) min_price = next_stock_value;
    if (next_stock_value > max_price) max_price = next_stock_value;

    if (max_price - min_price < 10.0f) {
        float center = (max_price + min_price) / 2.0f;
        min_price = center - 5.0f;
        max_price = center + 5.0f;
    }

    float padding = (max_price - min_price) * 0.1f;
    min_price -= padding;
    max_price += padding;

    float price_range = max_price - min_price;

    // Set the clipping region for the graph (OpenGL scissor)
    glEnable(GL_SCISSOR_TEST);
    glScissor((int)(80 * SCALE_X),
              (int)(window_h - (120 + 360) * SCALE_Y),
              (int)(640 * SCALE_X),
              (int)(360 * SCALE_Y));

    // Draw the main graph and overlay (GL versions)
    draw_graph_core_gl(window_w, window_h, min_price, max_price, price_range);

    glDisable(GL_SCISSOR_TEST);

    draw_graph_overlay_gl(font, window_w, window_h, min_price, max_price, price_range);
}

static void draw_buttons_gl(Button* buy, Button* sell, Button* cash_out,
                            TTF_Font* font, Player player, float profit)
{
    (void)font;

    char shares_buf[50], profit_buf[50];
    sprintf(shares_buf, "%d shares", player.shares_owned);
    //sprintf(profit_buf, "+$%.0f", profit);
    snprintf(profit_buf, sizeof(profit_buf), "+$%.0f", (double)profit);

    int shares_y = BUTTON_Y + (int)(BUTTON_HEIGHT * SCALE_Y) - (int)(16 * SCALE_Y);
    int profit_y = BUTTON_Y + (int)(BUTTON_HEIGHT * SCALE_Y) + (int)(20 * SCALE_Y);

    // Text labels for shares/profit
    draw_text_gl(shares_buf, (int)(20 * SCALE_X), shares_y, COLOR_WHITE);
    draw_text_gl(profit_buf, (int)(20 * SCALE_X), profit_y, COLOR_GREEN);

    Button* buttons[3] = {buy, sell, cash_out};
    SDL_Color base_colors[3] = {
        COLOR_BUY_BASE,     // BUY: cyan-blue
        COLOR_SELL_BASE,    // SELL: soft red
        COLOR_CASHOUT_BASE  // CASH OUT: yellow
    };

    for (int i = 0; i < 3; i++) {
        Button* btn = buttons[i];
        SDL_Color base = base_colors[i];

        int w = btn->w;
        int h = btn->h;
        int x = btn->x;
        int y = btn->y;

        if (btn->pulse_frames > 0 && btn->enabled) {
            w += (int)(8 * SCALE_X);
            h += (int)(8 * SCALE_Y);
            x -= (int)(4 * SCALE_X);
            y -= (int)(4 * SCALE_Y);
            btn->pulse_frames--;
        }

        // Shadow quad
        SDL_Color shadow_color = COLOR_SHADOW_SOFT;
        batch_add_quad_gl(&clanker_solid_batch,
                          (float)(x + (int)(4 * SCALE_X)),
                          (float)(y + (int)(4 * SCALE_Y)),
                          (float)w, (float)h,
                          0,0,1,1,
                          shadow_color);

        // Button fill
        SDL_Color draw_color;
        if (!btn->enabled) {
            draw_color = COLOR_DRAWGRAY;
        } else {
            draw_color.r = btn->hovered ? base.r + 30 : base.r;
            draw_color.g = btn->hovered ? base.g + 30 : base.g;
            draw_color.b = btn->hovered ? base.b + 30 : base.b;
            draw_color.a = 255;
        }
        batch_add_quad_gl(&clanker_solid_batch,
                          (float)x,(float)y,
                          (float)w,(float)h,
                          0,0,1,1,
                          draw_color);
        // prevents Button Text to be cut off; NOTE: Wasteful Hack.
        batch_flush_gl(&clanker_solid_batch,
                       g_programs[SHADER_BASIC],
                       0, 0,
                       g_frame_time.ticks * 0.001f,   // ✅ cached frame time in seconds
                       g_off.width,
                       g_off.height);

        // Center label with offset
        const char* label = btn->label;
        SDL_Color label_color = btn->enabled ? COLOR_YELLOW : COLOR_WHITE;
        const int text_offset_x = (int)(-32 * SCALE_X);
        const int text_offset_y = (int)(-12 * SCALE_Y);

        draw_text_gl(label,
                     x + (w/2) + text_offset_x,
                     y + (h/2) + text_offset_y,
                     label_color);

    }
}

// 🖱️ Update button hover state
static void update_button_state(Button* btn, int mx, int my) {
    if (!btn->enabled) {
        btn->hovered = false;
        return;
    }
    btn->hovered = (mx > btn->x && mx < btn->x + btn->w && my > btn->y && my < btn->y + btn->h);
}

static void draw_top_data(TTF_Font* font, Player player) {

    (void)font;

    float price = stock_values[GRID_X - 1];
    float value = player.shares_owned * price;

    char buf1[100];
    sprintf(buf1, "Cash Balance    Clanker Coin     Time Wasted");
    draw_text_gl(buf1, (int)(20 * SCALE_X), (int)(20 * SCALE_Y), COLOR_WHITE);

    // Format each value separately to allow color styling
    char cash_buf[50], value_buf[50];
    //sprintf(cash_buf, "Gold $%.0f", player.cash);
    //sprintf(value_buf, "    Stock Value:  $%.0f", value);
    snprintf(cash_buf, sizeof(cash_buf), "Gold $%.0f", (double)player.cash);
    snprintf(value_buf, sizeof(value_buf), "    Stock Value:  $%.0f", (double)value);

    int label_y = (int)((60) * SCALE_Y);
    draw_text_gl(cash_buf,   (int)(20  * SCALE_X), label_y, COLOR_GREEN);
    draw_text_gl(value_buf,  (int)(220 * SCALE_X), label_y, COLOR_WHITE);

}

static void draw_flash_effect_gl(int flash_frames) {
    if (flash_frames <= 0) return;

    // 🔁 Fade-out: scale overall intensity
    float fade_factor = flash_frames / 10.0f; // assuming max 10 frames
    if (fade_factor > 1.0f) fade_factor = 1.0f;

    // 🔊 Pulse: sine wave for alpha
    int pulse_alpha = 128 + (int)(127 * sinf(flash_frames * 0.5f));

    // 🎨 Color cycle: red → orange → yellow
    SDL_Color base_color;
    switch (flash_frames % 3) {
        case 0: base_color = COLOR_RED; break;
        case 1: base_color = COLOR_ORANGE; break;
        case 2: base_color = COLOR_YELLOW; break;
    }

    // 🧮 Final alpha with fade and pulse
    int final_alpha = (int)(pulse_alpha * fade_factor);
    base_color.a = final_alpha;

    // Graph area rectangle
    int gx = (int)(80 * SCALE_X);
    int gy = (int)(120 * SCALE_Y);
    int gw = (int)(640 * SCALE_X);
    int gh = (int)(360 * SCALE_Y);

    // Draw quad over graph area
    batch_add_quad_gl(&clanker_solid_batch,
                      (float)gx, (float)gy,
                      (float)gw, (float)gh,
                      0,0,1,1,
                      base_color);
}

static void draw_timer(Uint32 game_start_time) {

    Uint32 elapsed_ms = g_frame_time.ticks - game_start_time;

    int minutes = elapsed_ms / 60000;
    int seconds = (elapsed_ms / 1000) % 60;

    char time_buf[50];
    sprintf(time_buf, "  %02d:%02d", minutes, seconds);

    int x = WINDOW_WIDTH - (int)(100 * SCALE_X) - (int)(40 * SCALE_X);
    int y = (int)(40 * SCALE_Y) + (int)(20 * SCALE_Y);

    draw_text_gl(time_buf, x, y, COLOR_WHITE);
}

bool handle_input(ClankerState* state, SDL_Event* event) {
    bool changed = false;

    int mx, my;
    SDL_GetMouseState(&mx, &my);
    mx /= SCALE;
    my /= SCALE;

    bool prev_buy = state->buy.hovered;
    bool prev_sell = state->sell.hovered;
    bool prev_cash_out = state->cash_out.hovered;

    update_button_state(&state->buy, mx, my);
    update_button_state(&state->sell, mx, my);
    update_button_state(&state->cash_out, mx, my);

    if (state->buy.hovered != prev_buy ||
        state->sell.hovered != prev_sell ||
        state->cash_out.hovered != prev_cash_out) {
        changed = true;
        }

        // 🚪 Process the single event passed in
        if (event->type == SDL_QUIT) {
            exit(0);
        } else if (event->type == SDL_MOUSEBUTTONDOWN) {
            state->mouse_down = 1;
            changed = true;
        } else if (event->type == SDL_MOUSEBUTTONUP) {
            state->mouse_down = 0;
            changed = true;

            if (state->cash_out.hovered && !state->cashing_out) {
                state->cashing_out = true;
                state->cash_out_start_time = g_frame_time.ticks;
                Mix_FadeOutMusic(4444);
                changed = true;
            }
        }

        const Uint8* keys = SDL_GetKeyboardState(NULL);
        if (keys[SDL_SCANCODE_ESCAPE] && !state->cashing_out) {
            state->cashing_out = true;
            state->cash_out_start_time = g_frame_time.ticks;
            Mix_FadeOutMusic(4444);
            changed = true;
        }

        return changed;
}

void update_game_state(ClankerState* state) {
    if (state->cashing_out || state->bankrupt_paused || state->victory_paused)
        return;

    Uint32 now = g_frame_time.ticks;

    const Uint8* keys = SDL_GetKeyboardState(NULL);

    // 💥 Bankruptcy trigger
    if (!state->bankrupt_triggered && rand() % 11011 == 0) {
        state->bankrupt_triggered = true;
        state->bankrupt_decay_phase = true;
        state->bankrupt_start_time = now;
        state->bankrupt_decay_multiplier = 1.0f;
    }

    // ⏬ Phase 1: Decay over 2 seconds
    if (state->bankrupt_decay_phase) {
        Uint32 elapsed = now - state->bankrupt_start_time;

        if (elapsed < 2000) {
            float seconds = elapsed / 1000.0f;
            state->bankrupt_decay_multiplier = powf(0.9f, seconds);
            next_stock_value *= state->bankrupt_decay_multiplier;
            stock_values[GRID_X - 1] = next_stock_value;
        } else {
            state->bankrupt_decay_phase = false;
            state->bankrupt_zero_phase = true;
            state->bankrupt_start_time = now;
            next_stock_value = 0.0f;
            stock_values[GRID_X - 1] = 0.0f;
            Mix_FadeOutMusic(4444);
        }
    }

    // ⏳ Phase 2: Hold at $0 for 1 second
    if (state->bankrupt_zero_phase) {
        Uint32 elapsed = now - state->bankrupt_start_time;
        next_stock_value = 0.0f;
        stock_values[GRID_X - 1] = 0.0f;

        if (elapsed >= 1000) {
            state->bankrupt_zero_phase = false;
            state->bankrupt_paused = true;
            state->bankrupt_start_time = now;

            play_sound("crit");
            // ✅ Reset shares to 0 — they’re worthless now
            state->player.shares_owned = 0;
        }
    }

    // 🏆 Victory trigger
    if (!state->victory_triggered && state->player.cash >= WIN_THRESHOLD) {
        state->victory_triggered = true;
        state->victory_paused = true;
        state->victory_start_time = now;
        Mix_FadeOutMusic(6666);
    }

    float price = (state->bankrupt_zero_phase || state->bankrupt_paused) ? 0.0f : stock_values[GRID_X - 1];

    state->cash_out.enabled = true;
    state->buy.enabled = (state->player.cash >= price);
    state->sell.enabled = (state->player.shares_owned > 0);

    bool buy_triggered = state->buy.enabled &&
    ((state->mouse_down && state->buy.hovered) || keys[SDL_SCANCODE_B]);
    bool sell_triggered = state->sell.enabled &&
    ((state->mouse_down && state->sell.hovered) || keys[SDL_SCANCODE_S]);

    if (buy_triggered && state->buy.pulse_frames == 0)
        state->buy.pulse_frames = 5;
    if (sell_triggered && state->sell.pulse_frames == 0)
        state->sell.pulse_frames = 5;

    if (buy_triggered)
        spawn_spark(buy_sparks, MAX_SPARKS, state->buy.x, state->buy.y, state->buy.w, state->buy.h);
    if (sell_triggered)
        spawn_spark(sell_sparks, MAX_SPARKS, state->sell.x, state->sell.y, state->sell.w, state->sell.h);

    if (now - state->last_click_time > 30) {
        if (buy_triggered) {
            state->player.cash -= price;
            state->player.shares_owned++;
            int index = buy_markers.count % MAX_MARKERS;
            buy_markers.times[index] = now / 1000.0f;
            buy_markers.prices[index] = price;
            buy_markers.count++;
            play_sound("coin");
        }

        if (sell_triggered) {
            state->player.cash += price;
            state->player.shares_owned--;
            int index = sell_markers.count % MAX_MARKERS;
            sell_markers.times[index] = now / 1000.0f;
            sell_markers.prices[index] = price;
            sell_markers.count++;
            play_sound("coin");
        }

        state->last_click_time = now;
    }

    if (now - state->last_update > UPDATE_INTERVAL_MS) {
        current_time += UPDATE_INTERVAL_MS / 1000.0f;

        // ✅ Fixed buffer shift (scalar version)
        for (int i = 0; i < GRID_X - 1; i++) {
            stock_values[i] = stock_values[i + 1];
        }

        if (!state->bankrupt_triggered) {
            float previous_value = stock_values[GRID_X - 1];
            float volatility = ((float)rand() * (1.0f / (float)RAND_MAX) * 2.0f) - 1.0f;
            float temp_next = next_stock_value * (1.0f + volatility * 0.5f);

            temp_next *= 1.00056f;
            float baseline = 80.0f;     // BUG can be EXPLOITed to farm money ez...
            temp_next += (baseline - temp_next) * 0.005f;

            if (rand() % 20 == 0)
                temp_next *= (rand() % 2) ? 1.5f : 0.5f;

            if (temp_next < 1.0f)
                temp_next = 1.0f;

            next_stock_value = temp_next;
            stock_values[GRID_X - 1] = next_stock_value;

            if (shock_cooldown_frames > 0) {
                shock_cooldown_frames--;
            //} else if (fabs(temp_next - previous_value) > 24.0f && state->flash_frames <= 0) {
            } else if (fabsf(temp_next - previous_value) > 24.0f && state->flash_frames <= 0) {
                state->flash_frames = 10;
                shock_cooldown_frames = 60;
                play_sound("magic_blaze");
            }
        }

        state->last_update = now;
    }
}

void render_frame_gl(ClankerState* state, GLTexture background_gl) {

    float time_s = g_frame_time.ticks * 0.001f;

    float resx   = (float)g_off.width;
    float resy   = (float)g_off.height;

    SDL_Color white = COLOR_WHITE;

    // Background
    clanker_bg_batch.texture = background_gl;
    batch_clear_gl(&clanker_bg_batch);
    batch_add_quad_gl(&clanker_bg_batch,
                      0, 0,
                      WINDOW_WIDTH, WINDOW_HEIGHT,
                      0.0f, 0.0f, 1.0f, 1.0f,
                      white);
    batch_flush_gl(&clanker_bg_batch, g_programs[SHADER_BASIC], 0, 0, time_s, resx, resy);

    // batch clear
    batch_clear_gl(&clanker_solid_batch);
    batch_clear_gl(&cursor_batch_gl);

    // Top data (text)
    draw_top_data(default_font, state->player);

    // Grid first (quads)
    draw_grid_gl(default_font, WINDOW_WIDTH, WINDOW_HEIGHT);
    batch_flush_gl(&clanker_solid_batch, g_programs[SHADER_BASIC], 0,0, time_s, resx, resy);

    // Graph line (GL_LINES) on top
    glEnable(GL_SCISSOR_TEST);
    glScissor((int)(80 * SCALE_X),
              (int)(WINDOW_HEIGHT - (120 + 360) * SCALE_Y),
              (int)(640 * SCALE_X),
              (int)(360 * SCALE_Y));

    draw_graph_gl(default_font, WINDOW_WIDTH, WINDOW_HEIGHT);

    glDisable(GL_SCISSOR_TEST);

    // Buttons (quads + text)
    float price  = stock_values[GRID_X - 1];
    float value  = state->player.shares_owned * price;
    float total  = state->player.cash + value;
    float profit = total;

    draw_buttons_gl(&state->buy, &state->sell, &state->cash_out,
                    default_font, state->player, profit);

    // Sparks (quads)
    draw_sparks_gl(buy_sparks,  MAX_SPARKS);
    draw_sparks_gl(sell_sparks, MAX_SPARKS);

    // Timer text
    draw_timer(state->game_start_time);

    // Overlays (victory/cash-out/bankruptcy)
    if (state->victory_paused) {
        static bool victory_played = false;
        if (!victory_played) { play_sound_on_channel("victory_2", VICTORY_CHANNEL); victory_played = true; }

        draw_text_gl("You broke the bank! No liquidity left.",
                     (int)(87 * SCALE_X), (int)(302 * SCALE_Y), COLOR_BLACK);
        draw_text_gl("You broke the bank! No liquidity left.",
                     (int)(85 * SCALE_X), (int)(300 * SCALE_Y), COLOR_YELLOW);

        char cash_buf[100], shares_buf[100];
        //sprintf(cash_buf,   "Final Cash: $%.0f", state->player.cash);
        snprintf(cash_buf, sizeof(cash_buf), "Final Cash: $%.0f", (double)state->player.cash);

        sprintf(shares_buf, "Shares Owned: %d", state->player.shares_owned);

        draw_text_gl(cash_buf,   (int)(280 * SCALE_X), (int)(330 * SCALE_Y), COLOR_GREEN);
        draw_text_gl(shares_buf, (int)(280 * SCALE_X), (int)(360 * SCALE_Y), COLOR_WHITE);
    }

    if (state->cashing_out) {
        draw_text_gl("CASHING OUT...", (int)(280 * SCALE_X), (int)(270 * SCALE_Y), COLOR_YELLOW);

        char cash_buf[100], shares_buf[100];
        //sprintf(cash_buf,   "Cash: $%.0f", state->player.cash);
        snprintf(cash_buf, sizeof(cash_buf), "Cash: $%.0f", (double)state->player.cash);

        sprintf(shares_buf, "Unsold Shares: %d", state->player.shares_owned);

        draw_text_gl(cash_buf,   (int)(280 * SCALE_X), (int)(300 * SCALE_Y), COLOR_GREEN);
        draw_text_gl(shares_buf, (int)(280 * SCALE_X), (int)(330 * SCALE_Y), COLOR_WHITE);
    }

    if (state->bankrupt_paused) {
        SDL_Color overlay = COLOR_OVERLAY;
        batch_add_quad_gl(&clanker_solid_batch, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, 0,0,1,1, overlay);

        draw_text_gl("BANKRUPTCY!", (int)(280 * SCALE_X), (int)(270 * SCALE_Y), COLOR_RED);
        draw_text_gl("Stock collapsed to $0", (int)(280 * SCALE_X), (int)(300 * SCALE_Y), COLOR_WHITE);
        draw_text_gl("Game Over...", (int)(280 * SCALE_X), (int)(330 * SCALE_Y), COLOR_YELLOW);
    }

    // Flash effect
    draw_flash_effect_gl(state->flash_frames);
    if (state->flash_frames > 0) state->flash_frames--;

    // Flush solid batch (buttons, sparks, overlays, flash)
    batch_flush_gl(&clanker_solid_batch, g_programs[SHADER_BASIC], 0,0, time_s, resx, resy);

    // Flush text
    flush_text_batches(g_programs[SHADER_BASIC],
                       0.0f, 0.0f,
                       time_s,
                       resx,
                       resy);

    // Cursor
    render_cursor_gl();
    batch_flush_gl(&cursor_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, time_s, resx, resy);
}

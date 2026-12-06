
//  ChessGameState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "ChessGameState.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "SDL.h"
#include "SDL_colors.h"
#include "chess_game.h"
#include "chess_render.h"
#include "config.h"
#include <stdlib.h>
#include "frame_time.h"
#include "sprite_renderer.h"

enum { CHESS_IDLE_DURATION = 500 };
enum { CHESS_MOVE_DURATION = 250 };

// Helpers
static void build_anim_steps_for_move(ChessGameWrapper* w, const ChessMove* m) {
    w->anim_step_count = 0;
    w->anim_step_index = 0;

    int fx = m->from_x;
    int fy = m->from_y;
    int tx = m->to_x;
    int ty = m->to_y;

    int dx = tx - fx;
    int dy = ty - fy;

    int step_x = (dx > 0) - (dx < 0);
    int step_y = (dy > 0) - (dy < 0);

    int adx = dx >= 0 ? dx : -dx;

    // 0) KNIGHT SPECIAL CASE — two straight segments
    ChessPiece* p = chess_game_get_piece_ptr(w->game, fx, fy);
    if (p && p->type == PIECE_KNIGHT) {

        //int dx = tx - fx; BUG
        //int dy = ty - fy;

        // Knight always moves 2 in one axis, 1 in the other
        // Determine which axis is the "1-step" axis
        if (abs(dx) == 1 && abs(dy) == 2) {
            // First move horizontally by 1
            ChessAnimStep* s1 = &w->anim_steps[w->anim_step_count++];
            s1->from_x = fx;
            s1->from_y = fy;
            s1->to_x   = fx + (dx > 0 ? 1 : -1);
            s1->to_y   = fy;

            // Then move vertically by 2
            ChessAnimStep* s2 = &w->anim_steps[w->anim_step_count++];
            s2->from_x = s1->to_x;
            s2->from_y = s1->to_y;
            s2->to_x   = s1->to_x;
            s2->to_y   = fy + (dy > 0 ? 2 : -2);
        }
        else if (abs(dx) == 2 && abs(dy) == 1) {
            // First move vertically by 1
            ChessAnimStep* s1 = &w->anim_steps[w->anim_step_count++];
            s1->from_x = fx;
            s1->from_y = fy;
            s1->to_x   = fx;
            s1->to_y   = fy + (dy > 0 ? 1 : -1);

            // Then move horizontally by 2
            ChessAnimStep* s2 = &w->anim_steps[w->anim_step_count++];
            s2->from_x = s1->to_x;
            s2->from_y = s1->to_y;
            s2->to_x   = fx + (dx > 0 ? 2 : -2);
            s2->to_y   = s1->to_y;
        }

        return;
    }

    // 1) Straight move (rook, queen, king, pawn)
    if (dx == 0 || dy == 0) {
        ChessAnimStep* s = &w->anim_steps[w->anim_step_count++];
        s->from_x = fx;
        s->from_y = fy;
        s->to_x   = tx;
        s->to_y   = ty;
        return;
    }

    // 2) Diagonal zig‑zag (bishop, queen diagonal, pawn capture)
    int steps = adx; // bishop moves always satisfy adx == ady
    int cx = fx;
    int cy = fy;

    for (int i = 0; i < steps; ++i) {

        // Horizontal step
        ChessAnimStep* h = &w->anim_steps[w->anim_step_count++];
        h->from_x = cx;
        h->from_y = cy;
        h->to_x   = cx + step_x;
        h->to_y   = cy;
        cx = h->to_x;
        cy = h->to_y;

        // Vertical step
        ChessAnimStep* v = &w->anim_steps[w->anim_step_count++];
        v->from_x = cx;
        v->from_y = cy;
        v->to_x   = cx;
        v->to_y   = cy + step_y;
        cx = v->to_x;
        cy = v->to_y;
    }

    // 3) Safety: ensure final matches target
    if ((cx != tx || cy != ty) &&
        w->anim_step_count < (int)(sizeof(w->anim_steps) / sizeof(w->anim_steps[0])))
    {
        ChessAnimStep* s = &w->anim_steps[w->anim_step_count++];
        s->from_x = cx;
        s->from_y = cy;
        s->to_x   = tx;
        s->to_y   = ty;
    }
}

static void chess_start_move_animation(ChessGameWrapper* w,
                                       const ChessMove* m,
                                       bool is_ai_move) {
    w->animating_move  = true;
    w->anim_move_is_ai = is_ai_move;
    w->anim_move       = *m;

    build_anim_steps_for_move(w, m);
    w->anim_step_index = 0;

    ChessPiece*       p_logic = chess_game_get_piece_ptr(w->game, m->from_x, m->from_y);
    ChessPieceVisual* v       = &w->visuals[m->from_y][m->from_x];

    if (!p_logic || p_logic->type == PIECE_NONE) return;

    v->render_x = m->from_x * TILE_SIZE;
    v->render_y = m->from_y * TILE_SIZE;
    v->start_x  = v->render_x;
    v->start_y  = v->render_y;
    v->target_x = v->render_x;
    v->target_y = v->render_y;
    v->move_t   = 1.0f;
    v->move_duration = 0.18f;
    v->is_moving     = false;
}

// Internal helpers
static const char* assign_display_name(ChessPieceType t, ChessColor c, bool ks) {

    // WHITE
    if (c == CHESS_WHITE) {

        if (t == PIECE_KING)   return "King of Guardiana";
        if (t == PIECE_QUEEN)  return "Queen of Guardiana";

        if (t == PIECE_ROOK)   return ks ? "Adam"           : "Guntz";
        if (t == PIECE_BISHOP) return ks ? "Torasu"         : "Lowe";
        if (t == PIECE_KNIGHT) return ks ? "Earnest"        : "Pelle";

        if (t == PIECE_PAWN)   return "Foot Soldier";
    }

    // BLACK
    if (c == CHESS_BLACK) {

        if (t == PIECE_KING)   return "Darksol";
        if (t == PIECE_QUEEN)  return "Mishaela";

        if (t == PIECE_ROOK)   return ks ? "Torch Eye"        : "Artillery";
        if (t == PIECE_BISHOP) return ks ? "Dark Priest"      : "High Priest";
        if (t == PIECE_KNIGHT) return ks ? "Durahan"          : "Rune Knight";

        if (t == PIECE_PAWN)   return "Dark Dwarf";
    }

    return "Unknown Unit";
}

static void chess_sync_piece_render_positions(ChessGameWrapper* w){

    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {

            ChessPiece*       logic = chess_game_get_piece_ptr(w->game, x, y);
            ChessPieceVisual* vis   = &w->visuals[y][x];

            if (!logic || logic->type == PIECE_NONE) {
                memset(vis, 0, sizeof(*vis));
                continue;
            }

            vis->display_name = assign_display_name(
                logic->type,
                logic->color,
                piece_is_kings_side(logic)
            );

            vis->render_x = x * TILE_SIZE;
            vis->render_y = y * TILE_SIZE;

            vis->start_x  = vis->render_x;
            vis->start_y  = vis->render_y;
            vis->target_x = vis->render_x;
            vis->target_y = vis->render_y;

            vis->move_t        = 1.0f;
            vis->move_duration = 0.2f;
            vis->is_moving     = false;
            vis->direction     = DIR_DOWN;

            // ⭐ Restore staggered idle animation
            vis->anim_offset     = rand() % 500;
            vis->current_frame   = 0;
            vis->frame_duration  = 0;
            vis->last_frame_time = g_frame_time.ticks - vis->anim_offset;
        }
    }
}

static bool chess_advance_move_animation(ChessGameWrapper* w, float dt) {
    if (!w->animating_move) return false;
    if (w->anim_step_index >= w->anim_step_count) {
        w->animating_move = false;
        return false;
    }

    ChessAnimStep* step = &w->anim_steps[w->anim_step_index];

    ChessPiece*       p_logic = chess_game_get_piece_ptr(w->game,
                                                         w->anim_move.from_x,
                                                         w->anim_move.from_y);
    ChessPieceVisual* v       = &w->visuals[w->anim_move.from_y][w->anim_move.from_x];

    if (!p_logic || p_logic->type == PIECE_NONE) {
        chess_game_apply_move(w->game, &w->anim_move);
        chess_sync_piece_render_positions(w);
        w->animating_move = false;
        return true;
    }

    if (!v->is_moving) {
        v->start_x = v->render_x;
        v->start_y = v->render_y;
        v->target_x = step->to_x * TILE_SIZE;
        v->target_y = step->to_y * TILE_SIZE;
        v->move_t = 0.0f;
        v->move_duration = 0.18f;
        v->is_moving = true;

        int dx = step->to_x - step->from_x;
        int dy = step->to_y - step->from_y;
        if (dx > 0)      v->direction = DIR_RIGHT;
        else if (dx < 0) v->direction = DIR_LEFT;
        else if (dy > 0) v->direction = DIR_DOWN;
        else if (dy < 0) v->direction = DIR_UP;
    }

    v->move_t += dt / v->move_duration;
    if (v->move_t > 1.0f) v->move_t = 1.0f;

    v->render_x = lerp(v->start_x, v->target_x, v->move_t);
    v->render_y = lerp(v->start_y, v->target_y, v->move_t);

    if (v->move_t >= 1.0f) {
        v->is_moving = false;
        w->anim_step_index++;

        if (w->anim_step_index >= w->anim_step_count) {
            chess_game_apply_move(w->game, &w->anim_move);
            chess_sync_piece_render_positions(w);
            w->animating_move = false;
            return true;
        }
    }

    return false;
}

// for Arrow
static void chess_build_preview_path(ChessGameWrapper* w, const ChessMove* m) {
    w->preview_step_count = 0;
    w->preview_active = false;

    int fx = m->from_x;
    int fy = m->from_y;
    int tx = m->to_x;
    int ty = m->to_y;

    int dx = tx - fx;
    int dy = ty - fy;

    int step_x = (dx > 0) - (dx < 0);
    int step_y = (dy > 0) - (dy < 0);

    ChessPiece* p = chess_game_get_piece_ptr(w->game, fx, fy);

    // 1) KNIGHT — tile-by-tile L-shape (always 3 steps)
    if (p && p->type == PIECE_KNIGHT) {
        int cx = fx;
        int cy = fy;

        // Case A: 1 in x, 2 in y
        if (abs(dx) == 1 && abs(dy) == 2) {
            int mid_x = fx + step_x;
            int mid_y = fy;

            // Step 1: origin → mid_x,fy
            w->preview_steps[w->preview_step_count++] = (ChessAnimStep){
                .from_x = cx, .from_y = cy,
                .to_x   = mid_x, .to_y = mid_y
            };

            cx = mid_x;
            cy = mid_y;

            // Step 2: mid → mid + 1 tile toward final y
            int mid2_y = cy + (dy > 0 ? 1 : -1);

            w->preview_steps[w->preview_step_count++] = (ChessAnimStep){
                .from_x = cx, .from_y = cy,
                .to_x   = cx, .to_y   = mid2_y
            };

            cy = mid2_y;

            // Step 3: mid2 → final
            w->preview_steps[w->preview_step_count++] = (ChessAnimStep){
                .from_x = cx, .from_y = cy,
                .to_x   = tx, .to_y   = ty
            };
        }
        // Case B: 2 in x, 1 in y
        else if (abs(dx) == 2 && abs(dy) == 1) {
            int mid_x = fx;
            int mid_y = fy + step_y;

            // Step 1: origin → fx,mid_y
            w->preview_steps[w->preview_step_count++] = (ChessAnimStep){
                .from_x = cx, .from_y = cy,
                .to_x   = mid_x, .to_y = mid_y
            };

            cx = mid_x;
            cy = mid_y;

            // Step 2: mid → mid + 1 tile toward final x
            int mid2_x = cx + (dx > 0 ? 1 : -1);

            w->preview_steps[w->preview_step_count++] = (ChessAnimStep){
                .from_x = cx, .from_y = cy,
                .to_x   = mid2_x, .to_y = cy
            };

            cx = mid2_x;

            // Step 3: mid2 → final
            w->preview_steps[w->preview_step_count++] = (ChessAnimStep){
                .from_x = cx, .from_y = cy,
                .to_x   = tx, .to_y   = ty
            };
        }

        w->preview_active = (w->preview_step_count > 0);
        return;
    }

    // 2) STRAIGHT LINES — rook, queen, king, pawn (tile-by-tile)
    if (dx == 0 || dy == 0) {
        int cx = fx;
        int cy = fy;

        while ((cx != tx || cy != ty) &&
            w->preview_step_count < (int)(sizeof(w->preview_steps) / sizeof(w->preview_steps[0]))) {

            int nx = cx + step_x;
        int ny = cy + step_y;

        w->preview_steps[w->preview_step_count++] = (ChessAnimStep){
            .from_x = cx, .from_y = cy,
            .to_x   = nx, .to_y   = ny
        };

        cx = nx;
        cy = ny;
            }

            w->preview_active = (w->preview_step_count > 0);
            return;
    }

    // 3) DIAGONAL — bishop, queen diag, pawn capture (zig-zag)
    int adx = dx >= 0 ? dx : -dx;
    int steps = adx; // bishop moves always satisfy |dx| == |dy|
    int cx = fx;
    int cy = fy;

    for (int i = 0;
         i < steps &&
         w->preview_step_count + 2 <= (int)(sizeof(w->preview_steps) / sizeof(w->preview_steps[0]));
    ++i) {

        // Horizontal step
        int nx = cx + step_x;
        int ny = cy;

        w->preview_steps[w->preview_step_count++] = (ChessAnimStep){
            .from_x = cx, .from_y = cy,
            .to_x   = nx, .to_y   = ny
        };

        cx = nx;
        cy = ny;

        // Vertical step
        nx = cx;
        ny = cy + step_y;

        w->preview_steps[w->preview_step_count++] = (ChessAnimStep){
            .from_x = cx, .from_y = cy,
            .to_x   = nx, .to_y   = ny
        };

        cx = nx;
        cy = ny;
    }

    // Safety: ensure final matches target
    if ((cx != tx || cy != ty) &&
        w->preview_step_count < (int)(sizeof(w->preview_steps) / sizeof(w->preview_steps[0]))) {

        w->preview_steps[w->preview_step_count++] = (ChessAnimStep){
            .from_x = cx, .from_y = cy,
            .to_x   = tx, .to_y   = ty
        };
        }

        w->preview_active = (w->preview_step_count > 0);
}

// AI difficulty
static const char* DIFF_NAMES[] = {
    "Electronic Computer",      // depth 0
    "Optronic Computer",        // depth 1
    "Positronic Computer",      // depth 2
    "Cybertronic Computer",     // depth 3
    "Moleculartronic Computer"  // depth 4
};
static const int DIFF_COUNT = 5;

// BUG memory leak sometimes; Indirect leak of 9 bytes from "A I T h r e a d" + '\0'
/* //TODO change stuff to this form:
if (w->ai_thread) {
    SDL_WaitThread(w->ai_thread, NULL);
    w->ai_thread = NULL;
}

w->ai_thinking = false;
w->ai_move_ready = false;
*/
static int ai_thread_func(void* data) {
    ChessGameWrapper* w = (ChessGameWrapper*)data;

    ChessGame* ai_game = chess_game_clone(w->game);

    // Force the cloned game to use the frozen turn
    chess_game_force_turn(ai_game, w->ai_expected_turn);

    ChessMove best;
    if (chess_ai_find_best_move(w->ai, ai_game, &best)) {
        w->ai_best_move = best;
        w->ai_move_ready = true;
    }

    chess_game_destroy(ai_game);
    w->ai_thinking = false;
    return 0;
}

#define GLYPH_WIDTH 8

static void wrap_fen_text(const char* src,
                          char out_lines[8][256],
                          int max_width_px,
                          int* out_count) {

    const int char_px = GLYPH_WIDTH; // approximate glyph width
    int max_chars = max_width_px / char_px;
    if (max_chars <= 0) max_chars = 1;

    int len = (int)strlen(src);
    int line = 0;
    int pos = 0;

    while (pos < len && line < 8) {
        int remaining = len - pos;
        int take = remaining < max_chars ? remaining : max_chars;

        memcpy(out_lines[line], src + pos, take);
        out_lines[line][take] = '\0';

        pos += take;
        line++;
    }

    *out_count = line;
}

static inline void safe_strcpy_trunc(char *dst, size_t dst_size, const char *src) {
    if (dst_size == 0) return;

    size_t len = strlen(src);
    if (len >= dst_size)
        len = dst_size - 1;

    memcpy(dst, src, len);
    dst[len] = '\0';
}

static void wrap_chess_text(const char* src,
                            char out_lines[16][256],
                            int max_width_px,
                            int* out_count) {

    const int char_px = GLYPH_WIDTH;
    int max_chars = max_width_px / char_px;
    if (max_chars <= 4) max_chars = 4;

    char buffer[512];
    safe_strcpy_trunc(buffer, sizeof(buffer), src);

    char* token = strtok(buffer, " ");
    char line[512] = {0};
    int line_len   = 0;
    int line_index = 0;

    while (token && line_index < 16) {
        int token_len = (int)strlen(token);
        int extra     = (line_len == 0 ? token_len : token_len + 1);

        if (line_len + extra > max_chars) {
            safe_strcpy_trunc(out_lines[line_index],
                              256,
                              line);
            line_index++;

            line[0] = '\0';
            line_len = 0;
        }

        if (line_len == 0) {
            int copy_len = token_len;
            if (copy_len > (int)sizeof(line) - 1)
                copy_len = sizeof(line) - 1;

            memcpy(line, token, copy_len);
            line[copy_len] = '\0';
            line_len = copy_len;
        } else {
            int space_needed = 1 + token_len;
            if (line_len + space_needed > (int)sizeof(line) - 1)
                space_needed = (int)sizeof(line) - 1 - line_len;

            if (space_needed > 0) {
                line[line_len] = ' ';
                int copy_len = space_needed - 1;
                memcpy(line + line_len + 1, token, copy_len);
                line[line_len + 1 + copy_len] = '\0';
                line_len += space_needed;
            }
        }

        token = strtok(NULL, " ");
    }

    if (line_len > 0 && line_index < 16) {
        safe_strcpy_trunc(out_lines[line_index],
                          256,
                          line);
        line_index++;
    }

    *out_count = line_index;
}

static void chess_draw_dialog_box(ChessGameWrapper* w) {

    char buffer[256];
    snprintf(buffer, sizeof(buffer), "%s", w->dialog_text);

    // Split dialog text by newline
    char* raw_lines[8];
    int raw_count = 0;

    char* token = strtok(buffer, "\n");
    while (token && raw_count < 8) {
        raw_lines[raw_count++] = token;
        token = strtok(NULL, "\n");
    }

    // --- Layout constants ---
    const int max_fen_lines = 3;
    const int line_height   = 20;

    // Extra height if FEN input is active (3 lines max)
    float extra_fen_height = w->fen_input_active ? (float)(max_fen_lines * line_height) : 0.0f;

    float box_h = 40.0f + raw_count * (float)line_height + extra_fen_height;

    // Position and size
    const int x     = 20;
    const int y     = WINDOW_HEIGHT - (int)box_h - 20;
    const int w_box = WINDOW_WIDTH - 40;
    const int h_box = (int)box_h;

    // 1) Blue background
    SDL_Color bg = (SDL_Color){0, 0, 128, 128};
    batch_add_quad_gl(&rect_batch_gl,
                      x + 2, y + 2,
                      w_box - 4, h_box - 4,
                      0,0,1,1,
                      bg);

    batch_flush_gl(&rect_batch_gl,
                   g_programs[SHADER_COLOR],
                   0,0,
                   g_frame_time.ticks * 0.001f,
                   WINDOW_WIDTH, WINDOW_HEIGHT);

    // 2) Fancy 9-slice frame
    draw_dialog_frame(x, y, w_box, h_box);

    batch_flush_gl(&units_batch_gl,
                   g_programs[SHADER_BASIC],
                   0, 0,
                   g_frame_time.ticks * 0.001f,
                   WINDOW_WIDTH, WINDOW_HEIGHT);

    // 3) Wrapped dialog text
    int text_x = x + SUBTILE_SIZE + 4;
    int text_y = y + SUBTILE_SIZE + 4;

    int max_text_width = w_box - (SUBTILE_SIZE * 2) - 16;

    for (int i = 0; i < raw_count; i++) {

        char wrapped[16][256];
        int wrapped_count = 0;

        wrap_chess_text(raw_lines[i], wrapped, max_text_width, &wrapped_count);

        for (int j = 0; j < wrapped_count; j++) {
            draw_text_gl(wrapped[j], text_x, text_y, COLOR_WHITE);
            text_y += line_height;
        }
    }

    // 4) FEN input (wrapped, max 3 lines, no yellow "FEN:" label)
    if (w->fen_input_active) {

        char fen_lines[8][256];
        int fen_count = 0;

        int max_fen_width = w_box - (SUBTILE_SIZE * 2) - 16;

        wrap_fen_text(w->fen_input_buffer, fen_lines, max_fen_width, &fen_count);

        if (fen_count > max_fen_lines)
            fen_count = max_fen_lines;

        for (int i = 0; i < fen_count; i++) {
            draw_text_gl(fen_lines[i], text_x, text_y, COLOR_WHITE);
            text_y += line_height;
        }

        // Blinking cursor — stays on last visible line
        if ((SDL_GetTicks() / 500) % 2 == 0) {

            if (fen_count > 0) {
                const char* last = fen_lines[fen_count - 1];
                int last_len = (int)strlen(last);
                int cursor_x = text_x + last_len * GLYPH_WIDTH;
                draw_text_gl("_", cursor_x, text_y - line_height, COLOR_WHITE);
            } else {
                draw_text_gl("_", text_x, text_y - line_height, COLOR_WHITE);
            }
        }
    }

    // 5) RPG-style continue arrow ▼
    draw_text_gl("▼",
                 x + w_box - SUBTILE_SIZE - 12,
                 y + h_box - SUBTILE_SIZE - 16,
                 COLOR_LIGHTGRAY);
}


static const char* chess_piece_type_to_string(ChessPieceType t) {
    switch (t) {
        case PIECE_KING:   return "KING";
        case PIECE_QUEEN:  return "QUEEN";
        case PIECE_ROOK:   return "ROOK";
        case PIECE_BISHOP: return "BISHOP";
        case PIECE_KNIGHT: return "KNIGHT";
        case PIECE_PAWN:   return "PAWN";
        default:           return "UNKNOWN";
    }
}

static void chess_wrapper_reset(ChessGameWrapper* w) {
    chess_game_reset(w->game);
    chess_sync_piece_render_positions(w);

    w->game_over = false;
    w->waiting_for_ack = false;

    w->hover_x = -1;
    w->hover_y = -1;

    w->legal_count = 0;

    w->dragging = false;
    w->anim_t = 0.0f;

    w->fen_input_active = false;
    w->fen_input_len = 0;
    w->fen_input_buffer[0] = '\0';

    // Clear selection inside the chess engine
    chess_game_clear_selection(w->game);
}

static void chess_update_piece_anim(ChessPieceVisual* v, bool moving) {
    Uint32 now      = g_frame_time.ticks;
    Uint32 duration = moving ? CHESS_MOVE_DURATION : CHESS_IDLE_DURATION;

    if (now - v->last_frame_time >= duration) {
        v->current_frame   = (v->current_frame + 1) % 2;
        v->last_frame_time = now;
        v->frame_duration  = duration;
    }
}

ChessGame* chess_state_get_game(GameStateInterface* state) {
    ChessGameWrapper* w = (ChessGameWrapper*)state;
    return w->game;
}

bool chess_game_finished(GameStateInterface* state) {
    ChessGameWrapper* w = (ChessGameWrapper*)state;
    return w->base.finished;
}

int  chess_state_get_hover_x(const ChessGameWrapper* w) { return w->hover_x; }
int  chess_state_get_hover_y(const ChessGameWrapper* w) { return w->hover_y; }
bool chess_state_is_dragging(const ChessGameWrapper* w) { return w->dragging; }

// Finished callback
static bool chess_is_finished(GameStateInterface* self) {
    if (self->has_been_popped) return false;
    return self->finished;
}

// Music per turn
static void chess_update_music_for_turn(const ChessGame* game) {
    ChessTurn t = chess_game_get_turn(game);

    if (t == TURN_WHITE) {
        play_music_endless("true_love");
    } else {
        play_music_endless("night_of_the_streets");
    }
}

// Input handling
static void handle_middle_click(ChessGameWrapper* w, int mx, int my) {

    // If dialog already open, ignore further clicks
    if (w->dialog_active)
        return;

    int bx = (mx - w->offset_x) / TILE_SIZE;
    int by = (my - w->offset_y) / TILE_SIZE;

    if (bx < 0 || bx >= w->board_w) return;
    if (by < 0 || by >= w->board_h) return;

    ChessPiece*       p_logic  = chess_game_get_piece_ptr(w->game, bx, by);
    ChessPieceVisual* p_visual = &w->visuals[by][bx];

    if (!p_logic || p_logic->type == PIECE_NONE)
        return;

    const char* type_name = chess_piece_type_to_string(p_logic->type);
    const char* display   = p_visual->display_name ? p_visual->display_name : "Unknown Unit";

    // Build the dialog text
    snprintf(w->dialog_text, sizeof(w->dialog_text),
             "%s\nType: %s",
             display,
             type_name);

    // Activate dialog mode
    w->dialog_active = true;
}

static void handle_mouse_click(ChessGameWrapper* w, int mx, int my, bool left) {

    // If game is over or a move is currently animating, ignore clicks
    if (w->game_over || w->animating_move)
        return;

    ChessTurn turn = chess_game_get_turn(w->game);

    // 1) Block input if AI controls this side
    if ((turn == TURN_WHITE && w->ai_plays_white) ||
        (turn == TURN_BLACK && w->ai_plays_black)) {
        return;
        }

        // 2) Block input if this is a network game and it's NOT our color's turn
        if (w->is_network_game) {
            bool i_am_white = w->net_i_am_white;
            bool my_turn =
            (turn == TURN_WHITE && i_am_white) ||
            (turn == TURN_BLACK && !i_am_white);

            if (!my_turn)
                return;
        }

        int bx = (mx - w->offset_x) / TILE_SIZE;
        int by = (my - w->offset_y) / TILE_SIZE;

        if (bx < 0 || bx >= w->board_w) return;
        if (by < 0 || by >= w->board_h) return;

        if (left) {

            // NO SELECTION YET → TRY TO SELECT A PIECE
            if (!chess_game_has_selection(w->game)) {

                if (chess_game_select_square(w->game, bx, by)) {
                    play_sound("open");

                    w->legal_count =
                    chess_game_get_legal_moves_for_selected(
                        w->game,
                        w->legal_moves
                    );
                }

            } else {

                // SPECIAL CASE: King selected → click rook to castle
                {
                    int sel_x, sel_y;
                    chess_game_get_selection(w->game, &sel_x, &sel_y);

                    ChessPiece* sel_piece = chess_game_get_piece_ptr(w->game, sel_x, sel_y);
                    ChessPiece* clicked   = chess_game_get_piece_ptr(w->game, bx, by);

                    if (sel_piece &&
                        sel_piece->type == PIECE_KING &&
                        clicked &&
                        clicked->type == PIECE_ROOK &&
                        clicked->color == sel_piece->color &&
                        sel_y == by)   // must be same rank
                    {
                        for (int i = 0; i < w->legal_count; i++) {
                            ChessMove* m = &w->legal_moves[i];

                            if (m->is_castling) {

                                // Kingside castle: rook on file 7
                                if (bx == 7 && m->to_x == 6) {

                                    // NETWORK: send move to peer
                                    if (w->is_network_game && w->net) {
                                        NetMovePacket mp;
                                        mp.from_x = m->from_x;
                                        mp.from_y = m->from_y;
                                        mp.to_x   = m->to_x;
                                        mp.to_y   = m->to_y;
                                        chessnet_send_move(w->net, &mp);
                                    }

                                    chess_start_move_animation(w, m, false);
                                    chess_game_clear_selection(w->game);
                                    w->legal_count = 0;
                                    return;
                                }

                                // Queenside castle: rook on file 0
                                if (bx == 0 && m->to_x == 2) {

                                    // NETWORK: send move to peer
                                    if (w->is_network_game && w->net) {
                                        NetMovePacket mp;
                                        mp.from_x = m->from_x;
                                        mp.from_y = m->from_y;
                                        mp.to_x   = m->to_x;
                                        mp.to_y   = m->to_y;
                                        chessnet_send_move(w->net, &mp);
                                    }

                                    chess_start_move_animation(w, m, false);
                                    chess_game_clear_selection(w->game);
                                    w->legal_count = 0;
                                    return;
                                }
                            }
                        }
                    }
                }

                // PIECE IS SELECTED → TRY TO APPLY A NORMAL MOVE (ANIMATED)
                for (int i = 0; i < w->legal_count; i++) {

                    if (w->legal_moves[i].to_x == bx &&
                        w->legal_moves[i].to_y == by) {

                        ChessMove* m = &w->legal_moves[i];

                    // NETWORK: send move to peer
                    if (w->is_network_game && w->net) {
                        NetMovePacket mp;
                        mp.from_x = m->from_x;
                        mp.from_y = m->from_y;
                        mp.to_x   = m->to_x;
                        mp.to_y   = m->to_y;
                        chessnet_send_move(w->net, &mp);
                    }

                    // Start animated move for the player
                    chess_start_move_animation(w, m, false);
                    break;
                        }
                }

                // CLEAR SELECTION AFTER ATTEMPTING MOVE
                chess_game_clear_selection(w->game);
                w->legal_count = 0;
            }

        } else {
            // RIGHT CLICK → CLEAR SELECTION
            chess_game_clear_selection(w->game);
            w->legal_count = 0;
        }
}

static void handle_event(GameStateInterface* self, SDL_Event* e) {
    ChessGameWrapper* w = (ChessGameWrapper*)self;
    if (!w || !w->game) return;

    // DIALOG MODE: block all chess input until closed
    //if (w->dialog_active) {
    if (w->dialog_active && !w->fen_input_active) {

        // Close dialog on ANY key or mouse button
        if (e->type == SDL_KEYDOWN || e->type == SDL_MOUSEBUTTONDOWN) {
            w->dialog_active = false;
        }

        return; // block all other input
    }

    // GAME OVER: wait for ENTER or ESC
    if (w->waiting_for_ack) {

        if (e->type == SDL_KEYDOWN) {
            SDL_Keycode key = e->key.keysym.sym;

            if (key == SDLK_ESCAPE) {

                // Ensure AI thread is finished before leaving state
                if (w->ai_thinking && w->ai_thread) {
                    SDL_WaitThread(w->ai_thread, NULL);
                    w->ai_thread    = NULL;
                    w->ai_thinking  = false;
                    w->ai_move_ready = false;
                }

                self->finished = true;   // exit game state
            }
            else if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                chess_wrapper_reset(w);
            }
        }

        return; // block all other input
    }

    // Capture text input for FEN
    if (w->fen_input_active) {

        if (e->type == SDL_KEYDOWN) {
            SDL_Keycode key = e->key.keysym.sym;

            // Cancel
            if (key == SDLK_ESCAPE) {
                w->fen_input_active = false;
                SDL_StopTextInput();   // ← DISABLE TEXT INPUT
                return;
            }

            // Confirm + load FEN
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                chess_game_load_fen(w->game, w->fen_input_buffer);
                chess_sync_piece_render_positions(w);

                w->fen_input_active = false;
                SDL_StopTextInput();   // ← DISABLE TEXT INPUT

                snprintf(w->dialog_text, sizeof(w->dialog_text),
                         "FEN loaded.");
                w->dialog_active = true;
                return;
            }

            // Backspace
            if (key == SDLK_BACKSPACE && w->fen_input_len > 0) {
                w->fen_input_len--;
                w->fen_input_buffer[w->fen_input_len] = '\0';
                return;
            }
        }

        // Text input
        if (e->type == SDL_TEXTINPUT) {
            if (w->fen_input_len < (int)sizeof(w->fen_input_buffer) - 1) {
                strcat(w->fen_input_buffer, e->text.text);
                w->fen_input_len += strlen(e->text.text);
            }
        }

        return; // block normal input while typing FEN
    }

    // NORMAL GAME INPUT
    switch (e->type) {

        case SDL_MOUSEMOTION: {
            int mx = e->motion.x / SCALE;
            int my = e->motion.y / SCALE;

            int bx = (mx - w->offset_x) / TILE_SIZE;
            int by = (my - w->offset_y) / TILE_SIZE;

            if (bx >= 0 && bx < w->board_w &&
                by >= 0 && by < w->board_h) {
                w->hover_x = bx;
            w->hover_y = by;
                } else {
                    w->hover_x = -1;
                    w->hover_y = -1;
                }
        } break;

        case SDL_MOUSEBUTTONDOWN: {
            int mx = e->button.x / SCALE;
            int my = e->button.y / SCALE;

            bool left   = (e->button.button == SDL_BUTTON_LEFT);
            bool right  = (e->button.button == SDL_BUTTON_RIGHT);
            bool middle = (e->button.button == SDL_BUTTON_MIDDLE);

            // BLOCK HUMAN CLICKS IF AI CONTROLS THIS SIDE
            ChessTurn turn = chess_game_get_turn(w->game);
            bool ai_turn =
            (turn == TURN_WHITE && w->ai_plays_white) ||
            (turn == TURN_BLACK && w->ai_plays_black);

            if (ai_turn)
                return; // ignore human input

            // Middle-click → unit info popup
            if (middle) {
                    handle_middle_click(w, mx, my);
                    return; // block normal click logic
                }

                // Left/right click → normal chess input
                if (left || right) {
                    handle_mouse_click(w, mx, my, left);
                }
        } break;

        case SDL_KEYDOWN: {
            SDL_Keycode key = e->key.keysym.sym;

            switch (key) {

                case SDLK_ESCAPE: {

                    // Ensure AI thread is finished before leaving state
                    if (w->ai_thinking && w->ai_thread) {
                        SDL_WaitThread(w->ai_thread, NULL);
                        w->ai_thread    = NULL;
                        w->ai_thinking  = false;
                        w->ai_move_ready = false;
                    }

                    self->finished = true;
                } break;

                // *** F1 AI-TOGGLE ***
                case SDLK_F1: {

                    // Toggle AI for both sides
                    w->ai_plays_white = !w->ai_plays_white;
                    w->ai_plays_black = !w->ai_plays_black;

                    snprintf(w->dialog_text, sizeof(w->dialog_text),
                             "AI toggled: White=%s, Black=%s",
                             w->ai_plays_white ? "ON" : "OFF",
                             w->ai_plays_black ? "ON" : "OFF");

                    w->dialog_active = true;

                    // If AI was thinking, cancel it cleanly
                    if (w->ai_thinking && w->ai_thread) {
                        SDL_WaitThread(w->ai_thread, NULL);
                        w->ai_thread    = NULL;
                        w->ai_thinking  = false;
                    }
                    w->ai_move_ready = false;

                } break;

                // *** F2 DIFFICULTY CYCLE ***
                case SDLK_F2: {

                    // If AI is currently thinking, wait for it to finish
                    if (w->ai_thinking && w->ai_thread) {
                        SDL_WaitThread(w->ai_thread, NULL);
                        w->ai_thread    = NULL;
                        w->ai_thinking  = false;
                        w->ai_move_ready = false;
                    }

                    // Now it's safe to change difficulty / recreate AI
                    w->ai_difficulty = (w->ai_difficulty + 1) % DIFF_COUNT;

                    chess_ai_destroy(w->ai);
                    ChessAIConfig cfg = { .max_depth = w->ai_difficulty };
                    w->ai = chess_ai_create(&cfg);

                    snprintf(w->dialog_text, sizeof(w->dialog_text),
                             "AI Difficulty: %s",
                             DIFF_NAMES[w->ai_difficulty]);

                    w->dialog_active = true;

                } break;

                // *** F4 UNDO MOVE ***
                case SDLK_F4: {

                    // If AI is thinking, wait for it to finish
                    if (w->ai_thinking && w->ai_thread) {
                        SDL_WaitThread(w->ai_thread, NULL);
                        w->ai_thread    = NULL;
                        w->ai_thinking  = false;
                        w->ai_move_ready = false;
                    }

                    if (chess_game_undo_move(w->game)) {

                        // Reset visuals
                        chess_sync_piece_render_positions(w);

                        // Clear animations and previews
                        w->animating_move = false;
                        w->preview_active = false;
                        chess_game_clear_selection(w->game);

                        // Reset AI state
                        w->ai_thinking       = false;
                        w->ai_move_ready     = false;
                        w->ai_preview_active = false;
                        w->ai_preview_delay  = 0.0f;
                        w->ai_post_delay     = 0.0f;

                        snprintf(w->dialog_text, sizeof(w->dialog_text),
                                 "Move undone.");
                        w->dialog_active = true;
                    }

                } break;

                case SDLK_F5: {
                    w->fen_input_active = true;
                    w->fen_input_len = 0;
                    w->fen_input_buffer[0] = '\0';

                    SDL_StartTextInput();   // ← ENABLE TEXT INPUT

                    snprintf(w->dialog_text, sizeof(w->dialog_text),
                             "Enter FEN");
                    w->dialog_active = true;
                } break;

                // *** F6 LOAD TEST FEN ***
                case SDLK_F6: {

                    // Stop AI if running
                    if (w->ai_thinking && w->ai_thread) {
                        SDL_WaitThread(w->ai_thread, NULL);
                        w->ai_thread    = NULL;
                        w->ai_thinking  = false;
                        w->ai_move_ready = false;
                    }

                    chess_game_load_fen(w->game, "r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 2 3"); // Example: Puzzle
                    chess_sync_piece_render_positions(w);

                    snprintf(w->dialog_text, sizeof(w->dialog_text),
                             "Loaded test FEN.");
                    w->dialog_active = true;

                } break;

                default:
                    break;
            }
        } break;

                default:
                    break;
    }
}

static void update(GameStateInterface* self, Uint32 delta_ms) {
    ChessGameWrapper* w = (ChessGameWrapper*)self;
    if (!w->game) return;

    float dt = delta_ms / 1000.0f;

    w->anim_t += dt;

    if (w->check_flash_t > 0.0f) {
        w->check_flash_t -= dt;
        if (w->check_flash_t < 0.0f)
            w->check_flash_t = 0.0f;
    }

    // 1) Advance move animation (player or AI)
    if (w->animating_move) {
        bool finished = chess_advance_move_animation(w, dt);

        // Update per-piece idle/move frames
        for (int y = 0; y < 8; y++) {
            for (int x = 0; x < 8; x++) {
                ChessPiece*       logic = chess_game_get_piece_ptr(w->game, x, y);
                ChessPieceVisual* vis   = &w->visuals[y][x];

                if (!logic || logic->type == PIECE_NONE) continue;
                chess_update_piece_anim(vis, vis->is_moving);
            }
        }

        if (finished) {
            ChessMove* m = &w->anim_move;

            // PLAY SOUND AT END OF ANIMATION (player + AI)
            if (m->is_capture)
                play_sound("hit");
            else
                play_sound("footsteps");

            // COMMON POST-MOVE LOGIC (player + AI)
            chess_update_music_for_turn(w->game);

            ChessColor next =
            (chess_game_get_turn(w->game) == TURN_WHITE)
            ? CHESS_WHITE : CHESS_BLACK;

            if (chess_game_is_in_check(w->game, next)) {
                play_sound("crit");
                w->check_flash_t = 0.4f;
            }

            if (chess_game_is_checkmate(w->game, next)) {
                w->game_over       = true;
                w->waiting_for_ack = true;
                w->winner          = (next == CHESS_WHITE ? CHESS_BLACK : CHESS_WHITE);

                if (w->winner == CHESS_WHITE)
                    play_sound("victory_2");
                else
                    play_sound("defeat_2");
            }
            else if (chess_game_is_stalemate(w->game, next)) {
                w->game_over       = true;
                w->waiting_for_ack = true;
                w->winner          = -1;
                play_sound("defeat_1");
            }

            // AI-specific cleanup
            if (w->anim_move_is_ai) {
                w->ai_move_ready = false;
                w->ai_thinking   = false;
            }
        }

        return; // While animating, do nothing else
    }

    // 2) Idle animations
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            ChessPiece*       logic = chess_game_get_piece_ptr(w->game, x, y);
            ChessPieceVisual* vis   = &w->visuals[y][x];

            if (!logic || logic->type == PIECE_NONE) continue;
            chess_update_piece_anim(vis, vis->is_moving);
        }
    }

    // 2.5) Player move preview arrow
    {
        w->preview_active = false;

        if (chess_game_has_selection(w->game) &&
            w->hover_x >= 0 && w->hover_x < w->board_w &&
            w->hover_y >= 0 && w->hover_y < w->board_h) {

            for (int i = 0; i < w->legal_count; ++i) {
                ChessMove* m = &w->legal_moves[i];

                if (m->to_x == w->hover_x && m->to_y == w->hover_y) {
                    chess_build_preview_path(w, m);
                    break;
                }
            }
            }
    }

    // 3) AI preview phase
    if (w->ai_preview_active) {
        w->ai_preview_delay -= dt;

        if (w->ai_preview_delay <= 0.0f) {
            w->ai_preview_active = false;
            w->ai_preview_delay  = 0.0f;

            chess_start_move_animation(w, &w->ai_best_move, true);
        }

        return;
    }

    // 4) AI finished thinking → start preview
    if (w->ai_move_ready && w->ai_post_delay <= 0.0f) {
        w->ai_preview_active = true;
        w->ai_preview_delay  = 0.25f;
        return;
    }

    // 5) AI post-think delay
    if (w->ai_post_delay > 0.0f) {
        w->ai_post_delay -= dt;

        if (w->ai_post_delay <= 0.0f) {
            w->ai_post_delay     = 0.0f;
            w->ai_preview_active = true;
            w->ai_preview_delay  = 0.25f;
        }

        return;
    }

    // 5.5) NETWORKING: receive opponent moves + DISCONNECT DETECTION
    if (w->is_network_game && !w->game_over) {

        Uint32 now = SDL_GetTicks();

        // If we have no net object at all → hard disconnect
        if (!w->net) {
            w->game_over = true;
            w->winner    = -2;
            play_sound("defeat_1");
            return;
        }

        // If connection flag is false, start or continue grace period
        if (!w->net->connected) {

            // Start grace period only once, and only if JS actually reported a close
            if (!w->net_disconnected && w->net->js_reported_close) {
                w->net_disconnected        = true;
                w->net_disconnect_start_ms = now;
            }

            // If grace period is active, check timeout
            if (w->net_disconnected) {
                Uint32 elapsed = now - w->net_disconnect_start_ms;
                if (elapsed >= w->net_grace_ms) {
                    w->game_over = true;
                    w->winner    = -2;
                    play_sound("defeat_1");
                    return;
                }
            }

            // Still within grace window → just skip net processing this frame
            return;
        } else {
            // connection is healthy again → clear any pending disconnect
            w->net_disconnected        = false;
            w->net_disconnect_start_ms = 0;
        }

        // Poll for incoming packets
        NetPacketHeader hdr;
        NetMovePacket   mp;

        if (chessnet_poll_packet(w->net, &hdr, &mp, sizeof(mp))) {
            if (hdr.type == NET_PACKET_MOVE) {
                ChessMove m = {0};
                m.from_x = mp.from_x;
                m.from_y = mp.from_y;
                m.to_x   = mp.to_x;
                m.to_y   = mp.to_y;

                chess_start_move_animation(w, &m, false);
            }
        }

        // Skip AI logic in network games
        return;
    }

    // 6) AI logic (offline only)
    if (!w->game_over) {

        if (w->is_network_game) {
            return; // no AI in network games
        }

        ChessTurn turn = chess_game_get_turn(w->game);
        bool ai_turn =
        (turn == TURN_WHITE && w->ai_plays_white) ||
        (turn == TURN_BLACK && w->ai_plays_black);

        if (ai_turn && !w->ai_thinking && !w->ai_move_ready) {

            if (w->ai_thread) {
                SDL_WaitThread(w->ai_thread, NULL);
                w->ai_thread = NULL;
            }

            w->ai_expected_turn = turn;
            w->ai_thinking      = true;
            w->ai_thread        = SDL_CreateThread(ai_thread_func, "AIThread", w);
        }
    }
}

// Render
static void render(GameStateInterface* self) {
    ChessGameWrapper* w = (ChessGameWrapper*)self;

    gl_begin_frame();

    // Board, pieces, highlights, etc.
    chess_render_gl(w->game, w);

    // Dialog overlay on top
    if (w->dialog_active) {
        chess_draw_dialog_box(w);
    }

    GLuint prog = g_programs[SHADER_BASIC];

    flush_text_batches(prog,
                       0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                       (float)g_off.width,
                       (float)g_off.height);

    gl_end_frame(); // swap buffers here
}

// Enter / Exit
static void chess_on_enter(GameStateInterface* self) {
    ChessGameWrapper* w = (ChessGameWrapper*)self;

    //g_post_shader_override = SHADER_CRT;

    chess_update_music_for_turn(w->game);
}

static void chess_on_exit(GameStateInterface* self) {
    ChessGameWrapper* w = (ChessGameWrapper*)self;
    if (!w) return;

    // Make sure any AI thread is finished before freeing resources
    if (w->ai_thinking && w->ai_thread) {
        SDL_WaitThread(w->ai_thread, NULL);
        w->ai_thread    = NULL;
        w->ai_thinking  = false;
        w->ai_move_ready = false;
    }

    // Destroy AI instance if it exists
    if (w->ai) {
        chess_ai_destroy(w->ai);
        w->ai = NULL;
    }

    SDL_PauseAudio(1);
    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    if (w->game) {
        chess_game_destroy(w->game);
        w->game = NULL;
    }

    clear_text_cache();
    clear_text_batches();

    //g_post_shader_override = SHADER_PRESENT;

    // Close the network connection
    if (w->is_network_game && w->net) {
        chessnet_close(w->net); w->net = NULL;
    }

    free(w);
}

// Factory
GameStateInterface* create_chess_game_state(void) {
    ChessGameWrapper* w = calloc(1, sizeof(ChessGameWrapper));
    if (!w) return NULL;

    // GAME CONFIG
    ChessGameConfig game_cfg = {
        .grid_width  = 8,
        .grid_height = 8,
        .rng_seed    = 0,
    };

    w->game = chess_game_create(&game_cfg);
    if (!w->game) {
        free(w);
        return NULL;
    }

    chess_sync_piece_render_positions(w);

    w->board_w = game_cfg.grid_width;
    w->board_h = game_cfg.grid_height;

    w->hover_x  = -1;
    w->hover_y  = -1;
    w->dragging = false;
    w->anim_t   = 0.0f;
    w->legal_count = 0;
    w->check_flash_t = 0.0f;

    int board_px = 8 * TILE_SIZE;
    w->offset_x = (WINDOW_WIDTH  - board_px) / 2;
    w->offset_y = (WINDOW_HEIGHT - board_px) / 2;

    w->base.is_finished  = chess_is_finished;
    w->base.finished     = false;
    w->base.on_enter     = chess_on_enter;
    w->base.update       = update;
    w->base.render       = render;
    w->base.on_exit      = chess_on_exit;
    w->base.handle_event = handle_event;

    // AI CONFIG
    w->ai_difficulty = 3; // default = Cybertronic Computer (depth 3)
    ChessAIConfig ai_cfg = { .max_depth = w->ai_difficulty };
    w->ai = chess_ai_create(&ai_cfg);
    w->ai_plays_white = false;
    w->ai_plays_black = true;

    return (GameStateInterface*)w;
}

GameStateInterface* create_chess_game_state_net(ChessNetConnection* net,
                                                bool i_am_white) {
    ChessGameWrapper* w = calloc(1, sizeof(ChessGameWrapper));
    if (!w) return NULL;

    ChessGameConfig game_cfg = {
        .grid_width  = 8,
        .grid_height = 8,
        .rng_seed    = 0,
    };

    w->game = chess_game_create(&game_cfg);
    if (!w->game) {
        free(w);
        return NULL;
    }

    chess_sync_piece_render_positions(w);

    w->board_w = game_cfg.grid_width;
    w->board_h = game_cfg.grid_height;

    // Common initialization
    w->hover_x  = -1;
    w->hover_y  = -1;
    w->dragging = false;
    w->anim_t   = 0.0f;
    w->legal_count = 0;
    w->check_flash_t = 0.0f;

    w->ai_preview_active = false;
    w->ai_preview_delay  = 0.0f;
    w->ai_post_delay     = 0.0f;
    w->ai_move_ready     = false;
    w->ai_thinking       = false;
    w->ai_thread         = NULL;

    // Center board
    int board_px = 8 * TILE_SIZE;
    w->offset_x = (WINDOW_WIDTH  - board_px) / 2;
    w->offset_y = (WINDOW_HEIGHT - board_px) / 2;

    // GameState interface
    w->base.is_finished  = chess_is_finished;
    w->base.finished     = false;
    w->base.on_enter     = chess_on_enter;
    w->base.update       = update;
    w->base.render       = render;
    w->base.on_exit      = chess_on_exit;
    w->base.handle_event = handle_event;

    // No AI in network games
    w->ai = NULL;
    w->ai_plays_white = false;
    w->ai_plays_black = false;

    // Networking
    w->is_network_game = true;
    w->net             = net;
    w->net_i_am_white  = i_am_white;
    w->net_connected   = (net != NULL);

    w->net_disconnected        = false;
    w->net_disconnect_start_ms = 0;
    w->net_grace_ms            = 2000; // 2 seconds grace period

    return (GameStateInterface*)w;
}


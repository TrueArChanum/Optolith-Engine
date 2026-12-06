
//  chess_render.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "chess_render.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "OpenGL_sprite_batch.h"
#include "sprite_renderer.h"
#include "SDL_colors.h"
#include "frame_time.h"
#include "config.h"
#include "game_init.h"
#include "terrain_render.h"
#include "terrain_types.h"
#include "chess_game.h"
#include "ChessGameState.h"

// Board rendering (reuse terrain system, centered)
static const TileTemplate chess_light_template = {
    .subtiles = {
        { 44, 44, 44 },
        { 44, 44, 44 },
        { 44, 44, 44 }
    },
    .hflip = { {0} },
    .vflip = { {0} }
};

static const TileTemplate chess_dark_template = {
    .subtiles = {
        {  0,  1,  2 },
        { 16, 17, 18 },
        { 32, 33, 34 }
    },
    .hflip = { {0} },
    .vflip = { {0} }
};

static inline int atlas_sector_index(int subtile_id, int sector_x, int sector_y) {
    int local_x = subtile_id % 16;
    int local_y = subtile_id / 16;
    return (sector_y * 16 + local_y) * 32 + (sector_x * 16 + local_x);
}

static void draw_chess_template(const TileTemplate* tmpl,
                                int world_x, int world_y) {

    for (int sy = 0; sy < 3; sy++) {
        for (int sx = 0; sx < 3; sx++) {

            uint8_t subtile_id = tmpl->subtiles[sy][sx];

            int atlas_index = atlas_sector_index(
                subtile_id,
                SECTOR_TERRAIN_1_X,
                SECTOR_TERRAIN_1_Y
            );

            int src_x = (atlas_index % 32) * SUBTILE_SIZE;
            int src_y = (atlas_index / 32) * SUBTILE_SIZE;

            float u0 = src_x / (float)atlas_terrain_width;
            float v0 = src_y / (float)atlas_terrain_height;
            float u1 = (src_x + SUBTILE_SIZE) / (float)atlas_terrain_width;
            float v1 = (src_y + SUBTILE_SIZE) / (float)atlas_terrain_height;

            int dst_x = world_x + sx * SUBTILE_SIZE;
            int dst_y = world_y + sy * SUBTILE_SIZE;

            batch_add_quad_gl(
                &terrain_batch_gl,
                dst_x, dst_y,
                SUBTILE_SIZE, SUBTILE_SIZE,
                u0, v0, u1, v1,
                COLOR_WHITE
            );
        }
    }
}

static void draw_board_tiles(const ChessGameWrapper* w) {

    int offset_x = w->offset_x;
    int offset_y = w->offset_y;

    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {

            bool dark = ((x + y) & 1);
            const TileTemplate* tmpl =
            dark ? &chess_dark_template : &chess_light_template;

            int world_x = offset_x + x * TILE_SIZE;
            int world_y = offset_y + y * TILE_SIZE;

            draw_chess_template(tmpl, world_x, world_y);
        }
    }

    // ❌ NO clear
    // ❌ NO flush
}

// Piece rendering (centered, units atlas)
static void draw_piece(const ChessGameWrapper* w,
                       const ChessPiece*       p,
                       const ChessPieceVisual* v,
                       int board_x, int board_y)
{
    (void)board_x;
    (void)board_y;

    if (!p || p->type == PIECE_NONE)
        return;

    SpriteSheet* sprite = NULL;

    if (p->color == CHESS_WHITE) {
        switch (p->type) {
            case PIECE_KING:   sprite = chess_white_king;   break;
            case PIECE_QUEEN:  sprite = chess_white_queen;  break;
            case PIECE_ROOK:   sprite = piece_is_kings_side(p) ? chess_white_rook_K   : chess_white_rook_Q;   break;
            case PIECE_BISHOP: sprite = piece_is_kings_side(p) ? chess_white_bishop_K : chess_white_bishop_Q; break;
            case PIECE_KNIGHT: sprite = piece_is_kings_side(p) ? chess_white_knight_K : chess_white_knight_Q; break;
            case PIECE_PAWN:   sprite = chess_white_pawn;   break;
            default: return;
        }
    } else {
        switch (p->type) {
            case PIECE_KING:   sprite = chess_black_king;   break;
            case PIECE_QUEEN:  sprite = chess_black_queen;  break;
            case PIECE_ROOK:   sprite = piece_is_kings_side(p) ? chess_black_rook_K   : chess_black_rook_Q;   break;
            case PIECE_BISHOP: sprite = piece_is_kings_side(p) ? chess_black_bishop_K : chess_black_bishop_Q; break;
            case PIECE_KNIGHT: sprite = piece_is_kings_side(p) ? chess_black_knight_K : chess_black_knight_Q; break;
            case PIECE_PAWN:   sprite = chess_black_pawn;   break;
            default: return;
        }
    }

    if (!sprite || !v) return;

    int  base_index = 0;
    bool flip_h     = false;

    switch (v->direction) {
        case DIR_DOWN:  base_index = 0; break;      // frames 0–1
        case DIR_LEFT:  base_index = 2; break;      // frames 2–3
        case DIR_RIGHT: base_index = 2; flip_h = true; break;
        case DIR_UP:    base_index = 4; break;      // frames 4–5
        default:        base_index = 0; break;
    }

    int padding = 1;
    int frame   = base_index + v->current_frame;

    int unit_x = sprite->atlas_col * (TILE_SIZE * 6 + padding);
    int unit_y = sprite->atlas_row * (TILE_SIZE + padding);

    SDL_Rect src;
    src.x = unit_x + frame * TILE_SIZE;
    src.y = unit_y;
    src.w = TILE_SIZE;
    src.h = TILE_SIZE;

    float u0 = src.x / (float)atlas_units_width;
    float v0 = src.y / (float)atlas_units_height;
    float u1 = (src.x + src.w) / (float)atlas_units_width;
    float v1 = (src.y + src.h) / (float)atlas_units_height;

    if (flip_h) {
        float tmp = u0;
        u0 = u1;
        u1 = tmp;
    }

    float dst_x = w->offset_x + v->render_x;
    float dst_y = w->offset_y + v->render_y;

    SDL_Color tint = COLOR_WHITE;

    batch_add_quad_gl(&units_batch_gl,
                      dst_x, dst_y,
                      (float)src.w,
                      (float)src.h,
                      u0, v0, u1, v1,
                      tint);
}

static void draw_pieces(const ChessGame* game, const ChessGameWrapper* w)
{
    (void)game;

    int ax = -1, ay = -1;
    ChessPiece*       active_logic  = NULL;
    const ChessPieceVisual* active_visual = NULL;

    if (w->animating_move) {
        ax = w->anim_move.from_x;
        ay = w->anim_move.from_y;
        active_logic  = chess_game_get_piece_ptr(w->game, ax, ay);
        active_visual = &w->visuals[ay][ax];
    } else if (chess_game_get_selection(w->game, &ax, &ay)) {
        active_logic  = chess_game_get_piece_ptr(w->game, ax, ay);
        active_visual = &w->visuals[ay][ax];
    }

    // Draw non-active pieces
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            if (x == ax && y == ay) continue;

            ChessPiece*       p_logic  = chess_game_get_piece_ptr(w->game, x, y);
            const ChessPieceVisual* p_visual = &w->visuals[y][x];

            if (!p_logic || p_logic->type == PIECE_NONE) continue;

            draw_piece(w, p_logic, p_visual, x, y);
        }
    }

    // Draw active piece last
    if (active_logic && active_visual && active_logic->type != PIECE_NONE) {
        draw_piece(w, active_logic, active_visual, ax, ay);
    }
}

// Highlights (selection / hover / legal moves, centered)
static void draw_frame_background(const ChessGameWrapper* w) {
    int board_px = 8 * TILE_SIZE;

    int fm = 12;      // frame margin
    int ex = 1;      // 1px expansion

    SDL_Color frame_col  = (SDL_Color){120, 72, 32, 255};
    SDL_Color bevel_light = (SDL_Color){180, 130, 80, 255};
    SDL_Color bevel_dark  = (SDL_Color){70,  40,  20, 255};

    int x = w->offset_x;
    int y = w->offset_y;

    // Main frame rectangles
    batch_add_quad_gl(&rect_batch_gl,
                      x - fm - ex, y - fm - ex,
                      board_px + (fm + ex)*2, fm + ex,
                      0,0,1,1, frame_col);

    batch_add_quad_gl(&rect_batch_gl,
                      x - fm - ex, y + board_px,
                      board_px + (fm + ex)*2, fm + ex,
                      0,0,1,1, frame_col);

    batch_add_quad_gl(&rect_batch_gl,
                      x - fm - ex, y - ex,
                      fm + ex, board_px + ex*2,
                      0,0,1,1, frame_col);

    batch_add_quad_gl(&rect_batch_gl,
                      x + board_px, y - ex,
                      fm + ex, board_px + ex*2,
                      0,0,1,1, frame_col);

    // Bevel: top (light)
    batch_add_quad_gl(&rect_batch_gl,
                      x - fm - ex, y - fm - ex,
                      board_px + (fm + ex)*2, 2,
                      0,0,1,1, bevel_light);

    // Bevel: left (light)
    batch_add_quad_gl(&rect_batch_gl,
                      x - fm - ex, y - fm - ex,
                      2, board_px + (fm + ex)*2,
                      0,0,1,1, bevel_light);

    // Bevel: bottom (dark)
    batch_add_quad_gl(&rect_batch_gl,
                      x - fm - ex, y + board_px + fm - 1,
                      board_px + (fm + ex)*2, 2,
                      0,0,1,1, bevel_dark);

    // Bevel: right (dark)
    batch_add_quad_gl(&rect_batch_gl,
                      x + board_px + fm - 1, y - fm - ex,
                      2, board_px + (fm + ex)*2,
                      0,0,1,1, bevel_dark);
}

static void draw_board_indices(const ChessGameWrapper* w) {
    int board_px = 8 * TILE_SIZE;
    int fm = 8; // frame margin

    int x0 = w->offset_x;
    int y0 = w->offset_y;

    SDL_Color bevel_light = (SDL_Color){180, 130, 80, 255};

    // Files (a–h) at bottom
    for (int x = 0; x < 8; x++) {
        char buf[2] = { 'a' + x, 0 };

        int tx = x0 + x * TILE_SIZE + TILE_SIZE / 2 - 3; // center text
        int ty = y0 + board_px + 1;                      // just below board

        draw_text_gl(buf, tx, ty, bevel_light);
    }

    // Ranks (1–8) on left
    for (int y = 0; y < 8; y++) {
        char buf[2] = { '8' - y, 0 };

        int tx = x0 - fm - 1;                            // left of board
        int ty = y0 + y * TILE_SIZE + TILE_SIZE / 2 - 5; // center text

        draw_text_gl(buf, tx, ty, bevel_light);
    }
}

static void draw_selection(const ChessGameWrapper* w) {
    int sx, sy;
    if (!chess_game_get_selection(w->game, &sx, &sy))
        return;

    SDL_Color col = (SDL_Color){255, 255, 0, 180};

    int dst_x = w->offset_x + sx * TILE_SIZE;
    int dst_y = w->offset_y + sy * TILE_SIZE;

    batch_add_quad_gl(
        &rect_batch_gl,
        dst_x,
        dst_y,
        TILE_SIZE,
        TILE_SIZE,
        0, 0, 1, 1,
        col
    );
}

static void draw_hover(const ChessGameWrapper* w) {
    int x = w->hover_x;
    int y = w->hover_y;

    if (x < 0 || x >= 8 || y < 0 || y >= 8)
        return;

    SDL_Color col = (SDL_Color){255, 255, 255, 40};

    int dst_x = w->offset_x + x * TILE_SIZE;
    int dst_y = w->offset_y + y * TILE_SIZE;

    batch_add_quad_gl(
        &rect_batch_gl,
        dst_x,
        dst_y,
        TILE_SIZE,
        TILE_SIZE,
        0, 0, 1, 1,
        col
    );
}

static void draw_legal_moves(const ChessGameWrapper* w) {
    if (w->legal_count <= 0)
        return;

    SDL_Color col = (SDL_Color){0, 255, 0, 120};

    for (int i = 0; i < w->legal_count; i++) {
        int x = w->legal_moves[i].to_x;
        int y = w->legal_moves[i].to_y;

        int dst_x = w->offset_x + x * TILE_SIZE;
        int dst_y = w->offset_y + y * TILE_SIZE;

        batch_add_quad_gl(
            &rect_batch_gl,
            dst_x,
            dst_y,
            TILE_SIZE,
            TILE_SIZE,
            0, 0, 1, 1,
            col
        );
    }
}

static void draw_ai_preview(const ChessGameWrapper* w) {
    if (!w->ai_preview_active)
        return;

    // Colors for preview
    SDL_Color from_col = (SDL_Color){255, 255, 0, 160};   // yellow
    SDL_Color to_col   = (SDL_Color){255, 128, 0, 160};   // orange

    int fx = w->ai_best_move.from_x;
    int fy = w->ai_best_move.from_y;
    int tx = w->ai_best_move.to_x;
    int ty = w->ai_best_move.to_y;

    int from_x = w->offset_x + fx * TILE_SIZE;
    int from_y = w->offset_y + fy * TILE_SIZE;

    int to_x = w->offset_x + tx * TILE_SIZE;
    int to_y = w->offset_y + ty * TILE_SIZE;

    // Draw FROM square
    batch_add_quad_gl(
        &rect_batch_gl,
        from_x, from_y,
        TILE_SIZE, TILE_SIZE,
        0, 0, 1, 1,
        from_col
    );

    // Draw TO square
    batch_add_quad_gl(
        &rect_batch_gl,
        to_x, to_y,
        TILE_SIZE, TILE_SIZE,
        0, 0, 1, 1,
        to_col
    );
}

// Draw a full 24×24 arrow frame (straight, corner, arrowhead)
static void draw_arrow_frame(const ChessGameWrapper* w,
                             SpriteSheet* sprite,
                             int frame_index,
                             float dst_x, float dst_y,
                             bool flip_h, bool flip_v,
                             SDL_Color tint) {

    (void)w;

    int padding = 1;

    int unit_x = sprite->atlas_col * (TILE_SIZE * 6 + padding);
    int unit_y = sprite->atlas_row * (TILE_SIZE + padding);

    SDL_Rect src;
    src.x = unit_x + frame_index * TILE_SIZE;
    src.y = unit_y;
    src.w = TILE_SIZE;
    src.h = TILE_SIZE;

    float u0 = src.x / (float)atlas_units_width;
    float v0 = src.y / (float)atlas_units_height;
    float u1 = (src.x + src.w) / (float)atlas_units_width;
    float v1 = (src.y + src.h) / (float)atlas_units_height;

    if (flip_h) { float t = u0; u0 = u1; u1 = t; }
    if (flip_v) { float t = v0; v0 = v1; v1 = t; }

    batch_add_quad_gl(&units_batch_gl,
                      dst_x, dst_y,
                      (float)src.w, (float)src.h,
                      u0, v0, u1, v1,
                      tint);
}

static void draw_move_arrow(const ChessGameWrapper* w) {

    if (!w->preview_active || w->preview_step_count <= 0)
        return;

    //SDL_Color tint = COLOR_WHITE;
    SDL_Color tint = {255, 255, 255, 128};   // 128 = 50% alpha

    float ts = (float)TILE_SIZE;

    // 1) START TILE (shifted straight-segment)
    {
        ChessAnimStep first = w->preview_steps[0];
        float sx = w->offset_x + first.from_x * ts;
        float sy = w->offset_y + first.from_y * ts;

        int dx = first.to_x - first.from_x;
        int dy = first.to_y - first.from_y;

        // RIGHT
        if (dx > 0) {
            // draw horizontal segment shifted right by 8px
            draw_arrow_frame(w, chess_arrow_head,
                             1,          // horizontal frame
                             sx + 8,     // shift right
                             sy,
                             false, false,
                             tint);
        }
        // LEFT
        else if (dx < 0) {
            draw_arrow_frame(w, chess_arrow_head,
                             1,
                             sx - 8,     // shift left
                             sy,
                             true, false, // flip horizontally
                             tint);
        }
        // DOWN
        else if (dy > 0) {
            draw_arrow_frame(w, chess_arrow_head,
                             2,          // vertical frame
                             sx,
                             sy + 8,     // shift down
                             false, false,
                             tint);
        }
        // UP
        else if (dy < 0) {
            draw_arrow_frame(w, chess_arrow_head,
                             2,
                             sx,
                             sy - 8,     // shift up
                             false, true, // flip vertically
                             tint);
        }
    }

    // 2) BODY SEGMENTS (straight + corners)
    for (int i = 1; i < w->preview_step_count; i++) {

        ChessAnimStep s = w->preview_steps[i];

        float x0 = w->offset_x + s.from_x * ts;
        float y0 = w->offset_y + s.from_y * ts;

        bool flip_h = false;
        bool flip_v = false;

        // TURN DETECTION
        if (i > 0) {
            ChessAnimStep prev = w->preview_steps[i - 1];

            int dx_prev = prev.to_x - prev.from_x;
            int dy_prev = prev.to_y - prev.from_y;

            int dx_curr = s.to_x - s.from_x;
            int dy_curr = s.to_y - s.from_y;

            bool is_turn = (dx_prev != dx_curr) || (dy_prev != dy_curr);

            if (is_turn) {
                float cx = w->offset_x + prev.to_x * ts;
                float cy = w->offset_y + prev.to_y * ts;

                // CORNER ORIENTATION TABLE (unchanged)
                if (dx_prev == 0 && dy_prev > 0 && dx_curr > 0 && dy_curr == 0) { flip_h = false; flip_v = false; }
                else if (dx_prev > 0 && dy_prev == 0 && dx_curr == 0 && dy_curr > 0) { flip_h = true; flip_v = true; }
                else if (dx_prev == 0 && dy_prev < 0 && dx_curr > 0 && dy_curr == 0) { flip_h = false; flip_v = true; }
                else if (dx_prev > 0 && dy_prev == 0 && dx_curr == 0 && dy_curr < 0) { flip_h = true; flip_v = false; }
                else if (dx_prev == 0 && dy_prev > 0 && dx_curr < 0 && dy_curr == 0) { flip_h = true; flip_v = false; }
                else if (dx_prev < 0 && dy_prev == 0 && dx_curr == 0 && dy_curr > 0) { flip_h = false; flip_v = true; }
                else if (dx_prev == 0 && dy_prev < 0 && dx_curr < 0 && dy_curr == 0) { flip_h = true; flip_v = true; }
                else if (dx_prev < 0 && dy_prev == 0 && dx_curr == 0 && dy_curr < 0) { flip_h = false; flip_v = false; }

                draw_arrow_frame(w, chess_arrow_head, 3, cx, cy, flip_h, flip_v, tint);
                continue;
            }
        }

        // STRAIGHT SEGMENTS
        bool horizontal = (s.from_y == s.to_y);
        bool vertical   = (s.from_x == s.to_x);

        if (horizontal) {
            flip_h = (s.to_x < s.from_x);
            draw_arrow_frame(w, chess_arrow_head, 1, x0, y0, flip_h, false, tint);
        }
        else if (vertical) {
            flip_v = (s.to_y < s.from_y);
            draw_arrow_frame(w, chess_arrow_head, 2, x0, y0, false, flip_v, tint);
        }
    }

    // 3) ARROWHEAD
    {
        ChessAnimStep last = w->preview_steps[w->preview_step_count - 1];

        float hx = w->offset_x + last.to_x * ts;
        float hy = w->offset_y + last.to_y * ts;

        int dx = last.to_x - last.from_x;
        int dy = last.to_y - last.from_y;

        if (dx != 0) {
            bool flip_h = (dx > 0);
            draw_arrow_frame(w, chess_arrow_head, 5, hx, hy, flip_h, false, tint);
        }
        else {
            bool flip_v = (dy < 0);
            draw_arrow_frame(w, chess_arrow_head, 4, hx, hy, false, flip_v, tint);
        }
    }
}

void chess_render_gl(const ChessGame* game, const ChessGameWrapper* w) {

    float time_s = g_frame_time.ticks * 0.001f;
    float resx   = (float)g_off.width;
    float resy   = (float)g_off.height;

    // 0) RED FLASH OVERLAY + FRAME BACKGROUND
    batch_clear_gl(&rect_batch_gl);

    if (w->check_flash_t > 0.0f) {
        float alpha = w->check_flash_t / 0.4f;
        SDL_Color flash = (SDL_Color){255, 0, 0, (Uint8)(alpha * 180)};

        batch_add_quad_gl(&rect_batch_gl,
                          0, 0,
                          resx, resy,
                          0, 0, 1, 1,
                          flash);
    }

    // Frame background (also into rect_batch_gl)
    draw_frame_background(w);

    // 1) BOARD TILES
    batch_clear_gl(&terrain_batch_gl);
    draw_board_tiles(w);        // fills terrain_batch_gl

    // FLUSH BACKGROUND LAYERS
    // (flash + frame, then tiles)
    if (rect_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&rect_batch_gl, g_programs[SHADER_BASIC],
                       0, 0, time_s, resx, resy);
    }

    if (terrain_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&terrain_batch_gl, g_programs[SHADER_BASIC],
                       0, 0, time_s, resx, resy);
    }

    // 2) HIGHLIGHTS (on top of tiles)
    batch_clear_gl(&rect_batch_gl);

    draw_legal_moves(w);
    draw_selection(w);
    draw_hover(w);
    draw_ai_preview(w);
    // (all of these add to rect_batch_gl)

    // 3) PIECES + ARROW (arrow below pieces)
    batch_clear_gl(&units_batch_gl);

    // Arrow first (so pieces can appear on top if overlapping)
    draw_move_arrow(w);

    // Then pieces
    draw_pieces(game, w);

    // 4) CURSOR (effects batch) cursor_batch_gl
    batch_clear_gl(&cursor_batch_gl); // was effects_batch_gl
    render_cursor_gl();

    // 5) BOARD INDICES (text)
    draw_board_indices(w);

    // 6) GAME OVER TEXT
    if (w->game_over) {
        const char* msg =
        (w->winner == CHESS_WHITE) ? "The Forces of Light stand triumphant!" :
        (w->winner == CHESS_BLACK) ? "The Forces of Darkness have claimed victory!" :
        "The battle ends in a fateful stalemate…";

        draw_text_gl(msg, w->offset_x - 55, w->offset_y + 70, COLOR_GOLD);
        draw_text_gl("Press <ENTER> to restart.", w->offset_x + 10, w->offset_y + 90, COLOR_WHITE);
        draw_text_gl("Press <ESC> to ragequit...", w->offset_x + 10, w->offset_y + 110, COLOR_LIGHTGRAY);
    }

    // CENTRALIZED FLUSHING (TOP LAYERS)
    // Highlights (rects on top of tiles)
    if (rect_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&rect_batch_gl, g_programs[SHADER_BASIC],
                       0, 0, time_s, resx, resy);
    }

    // Pieces + arrow
    if (units_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&units_batch_gl, g_programs[SHADER_BASIC],
                       0, 0, time_s, resx, resy);
    }

    // Cursor
    if (cursor_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&cursor_batch_gl, g_programs[SHADER_BASIC],
                       0, 0, time_s, resx, resy);
    }

    // Text (indices + game over)
    flush_text_batches(g_programs[SHADER_BASIC],
                       0, 0, time_s, resx, resy);
}



//  shaia_tile_renderer.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shaia_tile_renderer.h"
#include "OpenGL_shaders.h"
#include "SDL.h"
#include "frame_time.h"
#include "shaia_animations.h"
#include "shaia_game.h"
#include "shaia_tile_types.h"
#include "OpenGL_sprite_batch.h"

//NOTE:
/*
Assets/background/sprites_dungeon ⛧ ls
shaia_atlas_tile.png
Fake‑3D tile faces
📐 Atlas layout

512×512
Row 0:  TOP_n   : 32×16 each,  y = 0
Row 1:  FRONT_n : 32×32 each,  y = 16

Column n:
n = 0 : empty/alpha
n = 1 : TILE_SOLID
n = 2 : TILE_CRUMBLE
n = 3 : TILE_CRUMBLE (broken)
n = 4 : TILE_SLASHABLE
n = 5 : TILE_SLASHABLE (broken)
n = 5 : TILE_BASHABLE
n = 6 : TILE_BASHABLE (broken)
n = 7 : TILE_RESPAWN
n = 8 : TILE_RESPAWN (broken)
n = 9 : TILE_SLOPE_L1
n = 10 : TILE_SLOPE_L2
n = 11: TILE_SLOPE_R1
n = 12 : TILE_SLOPE_R2

Row 2:  LEFT_n  : 16×48 each,  y = 48
n = 0 : empty/alpha
n = 1 : TILE_SOLID
n = 2 : TILE_CRUMBLE
n = 3 : TILE_CRUMBLE (broken)
n = 4 : TILE_SLASHABLE
n = 5 : TILE_SLASHABLE (broken)
n = 5 : TILE_BASHABLE
n = 6 : TILE_BASHABLE (broken)
n = 7 : TILE_RESPAWN
n = 8 : TILE_RESPAWN (broken)
n = 9 : TILE_SLOPE_L1
n = 10 : TILE_SLOPE_R1
//we only have 1x FACE per lower SLOPE!
*/

static GLuint g_tileset = 0;
static int g_cols = 1;
static int g_rows = 1;
static float g_du = 1.0f;
static float g_dv = 1.0f;

static ShaiaTileMap* g_map = NULL;

void shaia_tiles_init(GLuint tex, int cols, int rows) {

    g_tileset = tex;
    g_cols = cols;
    g_rows = rows;

    g_du = 1.0f / (float)cols;
    g_dv = 1.0f / (float)rows;
}

void shaia_tiles_set_map(ShaiaTileMap* map) {
    g_map = map;
}

static int visual_id(ShaiaTile* t) {

    switch (t->type) {
        case TILE_SOLID:
            return 0; //NOTE: or 1 to make it visual

        case TILE_CRUMBLE:
            if (t->state == 0) return 2;
            if (t->state == 1) return 3;
            return 0;

        case TILE_SLASHABLE:
            if (t->state == 0) return 4;
            if (t->state == 1) return 5;
            return 0;

        case TILE_BASHABLE:
            if (t->state == 0) return 6;
            if (t->state == 1) return 7;
            return 0;

        case TILE_RESPAWN:
            if (t->state == 0) return 8;
            if (t->state == 1) return 9;
            return 0;

        case TILE_SLOPE_L1: return 10;
        case TILE_SLOPE_L2: return 11;
        case TILE_SLOPE_R1: return 12;
        case TILE_SLOPE_R2: return 13;

        default:
            return 0;
    }
}

static void update_tile(ShaiaTile* t, float dt) {

    switch (t->type) {

        case TILE_CRUMBLE:
            if (t->state == 1) {
                t->timer -= dt;
                if (t->timer <= 0) {
                    t->type  = TILE_EMPTY;
                    t->state = 0;
                }
            }
            break;

        case TILE_RESPAWN:
            if (t->state == 1) {              // cracking
                t->timer -= dt;
                if (t->timer <= 0) {
                    // crumble finished → become empty, but start respawn timer
                    t->type  = TILE_EMPTY;
                    t->state = 2;              // special marker: "respawn pending"
                    t->timer = TILE_RESPAWN_DELAY;
                }
            }
            break;

        case TILE_EMPTY:
            // Only respawn tiles use state=2
            if (t->state == 2) {              // waiting to respawn
                t->timer -= dt;
                if (t->timer <= 0) {
                    t->type  = TILE_RESPAWN;   // restore original type
                    t->state = 0;              // intact
                }
            }
            break;

        default:
            break;
    }
}

void shaia_tiles_update(float dt) {

    if (!g_map) return;

    for (int y = 0; y < g_map->height; y++) {
        for (int x = 0; x < g_map->width; x++) {
            update_tile(&g_map->tiles[y * g_map->width + x], dt);
        }
    }
}

// Fake‑3D tile faces
typedef struct {
    float u0, v0, u1, v1;
    int   w, h;
} FaceUV;

typedef struct {
    FaceUV top;
    FaceUV front;
    FaceUV left;
    FaceUV right; // NOTE: used ONLY for RIGHT_FACE of SLOPE_R1
} TileFaces;

static TileFaces g_faces[16];

// Helper to build UVs from pixel coords
static FaceUV make_uv(int px, int py, int w, int h, int atlas_w, int atlas_h) {

    FaceUV f;
    f.u0 = (float)px / (float)atlas_w;
    f.v0 = (float)py / (float)atlas_h;
    f.u1 = (float)(px + w) / (float)atlas_w;
    f.v1 = (float)(py + h) / (float)atlas_h;
    f.w  = w;
    f.h  = h;
    return f;
}

void shaia_tiles_init_faces(void) {

    const int ATLAS_W = 512;
    const int ATLAS_H = 512;

    const int TOP_W   = 32;
    const int TOP_H   = 16;
    const int TOP_Y   = 0;

    const int FRONT_W = 32;
    const int FRONT_H = 32;
    const int FRONT_Y = 16;

    const int LEFT_W  = 16;
    const int LEFT_H  = 48;
    const int LEFT_Y  = 48;

    int col;

    // Clear all faces
    for (col = 0; col < 16; ++col) {
        g_faces[col].top   = (FaceUV){0,0,0,0, 0,0};
        g_faces[col].front = (FaceUV){0,0,0,0, 0,0};
        g_faces[col].left  = (FaceUV){0,0,0,0, 0,0};
        g_faces[col].right = (FaceUV){0,0,0,0, 0,0};
    }

    // Fill columns 1..13 (0 stays empty/alpha)
    for (col = 1; col <= 13; ++col) {

        int top_x   = col * TOP_W;     // 32 px per column
        int front_x = col * FRONT_W;   // 32 px per column
        int left_x  = col * LEFT_W;    // 16 px per column

        g_faces[col].top =
        make_uv(top_x, TOP_Y, TOP_W, TOP_H, ATLAS_W, ATLAS_H);

        g_faces[col].front =
        make_uv(front_x, FRONT_Y, FRONT_W, FRONT_H, ATLAS_W, ATLAS_H);

        g_faces[col].left =
        make_uv(left_x, LEFT_Y, LEFT_W, LEFT_H, ATLAS_W, ATLAS_H);
    }

    // NOTE: RIGHT face for SLOPE_R1 (visual_id 12)
    // Atlas: row 2, column 11 (right next to L1's left face)
    g_faces[12].right = make_uv(11 * LEFT_W, LEFT_Y, LEFT_W, LEFT_H,
                                ATLAS_W, ATLAS_H);

}

static inline bool is_empty_tile(int x, int y) {
    if (!g_map) return true;
    if (x < 0 || y < 0 || x >= g_map->width || y >= g_map->height)
        return true;
    return g_map->tiles[y * g_map->width + x].type == TILE_EMPTY;
}

void shaia_tiles_render(SpriteBatchGL* batch,
                        float cam_x, float cam_y,
                        float resx, float resy) {

    if (!g_map) return;

    batch_clear_gl(batch);
    batch_set_texture_gl(batch, g_tileset);

    int start_x = (int)(cam_x / TILE_SIZE) - 2;
    int start_y = (int)(cam_y / TILE_SIZE) - 2;

    int end_x = start_x + (int)(resx / TILE_SIZE) + 4;
    int end_y = start_y + (int)(resy / TILE_SIZE) + 4;

    if (start_x < 0) start_x = 0;
    if (start_y < 0) start_y = 0;
    if (end_x > g_map->width)  end_x = g_map->width;
    if (end_y > g_map->height) end_y = g_map->height;

    // PASS 1: TOP + FRONT + top-like fillers
    for (int y = start_y; y < end_y; y++) {
        for (int x = start_x; x < end_x; x++) {

            ShaiaTile* t = &g_map->tiles[y * g_map->width + x];
            if (t->type == TILE_EMPTY)
                continue;

            int id = visual_id(t);
            if (id < 0 || id >= 16)
                continue;

            TileFaces* f = &g_faces[id];
            if (f->front.w == 0)
                continue;

            float px = x * TILE_SIZE - cam_x;
            float py = y * TILE_SIZE - cam_y;

            float front_y = py + 24.0f;
            float top_y   = py + 24.0f;
            float left_y  = py +  8.0f;

            bool empty_above = is_empty_tile(x, y - 1);
            bool empty_left  = is_empty_tile(x - 1, y);
            bool empty_right = is_empty_tile(x + 1, y);

            bool is_slope =
                (t->type == TILE_SLOPE_L1) ||
                (t->type == TILE_SLOPE_L2) ||
                (t->type == TILE_SLOPE_R1) ||
                (t->type == TILE_SLOPE_R2);

            // TOP FACE
            if (empty_above && f->top.w > 0) {
                batch_add_quad_gl(batch,
                                  px,
                                  top_y - f->top.h,
                                  f->top.w, f->top.h,
                                  f->top.u0, f->top.v0, f->top.u1, f->top.v1,
                                  (SDL_Color){255,255,255,255});
            }

            // HACK Tiny-gap rule: extend TOP 16px to the left (non-slope only)
            // BUT do NOT extend if above-left tile is R1 (prevents 16x16 artifact)
            bool above_left_is_R1 = false;
            if (y > 0 && x > 0) {
                ShaiaTile* alt = &g_map->tiles[(y - 1) * g_map->width + (x - 1)];
                above_left_is_R1 = (alt->type == TILE_SLOPE_R1);
            }

            if (!is_slope &&
                empty_above &&
                f->top.w > 0 &&
                !empty_left &&
                !above_left_is_R1) {

                bool left_is_L2 = false;
                ShaiaTile* lt = &g_map->tiles[y * g_map->width + (x - 1)];
                left_is_L2 = (lt->type == TILE_SLOPE_L2);

                if (!left_is_L2) {
                    int ext_w  = 16;
                    int ext_h  = f->top.h;

                    float u_mid = f->top.u0 + (f->top.u1 - f->top.u0) * 0.5f;

                    batch_add_quad_gl(batch,
                                      px - ext_w,
                                      top_y - f->top.h,
                                      ext_w, ext_h,
                                      f->top.u0, f->top.v0,
                                      u_mid,   f->top.v1,
                                      (SDL_Color){255,255,255,255});
                }
            }

            // HACK RIGHT-SIDE FILLER for block LEFT of R2 (top-like)
            if (!is_slope && empty_above && f->top.w > 0) {
                bool right_is_R2 = false;
                if (!empty_right) {
                    ShaiaTile* rt = &g_map->tiles[y * g_map->width + (x + 1)];
                    right_is_R2 = (rt->type == TILE_SLOPE_R2);
                }

                if (right_is_R2) {
                    int ext_h = 16;

                    for (int i = 0; i < ext_h; i++) {
                        int row_h = 1;
                        int row_y = (int)(left_y - ext_h + 16) + i;
                        int row_w = f->left.w - i;

                        int row_x = (int)(px + f->front.w - row_w);

                        float v0 = f->left.v0 + ((float)i / (float)f->left.h) * (f->left.v1 - f->left.v0);
                        float v1 = f->left.v0 + ((float)(i + 1) / (float)f->left.h) * (f->left.v1 - f->left.v0);

                        batch_add_quad_gl(batch,
                                          (float)row_x,
                                          (float)row_y,
                                          (float)row_w, (float)row_h,
                                          f->left.u0, v0,
                                          f->left.u1, v1,
                                          (SDL_Color){255,255,255,255});

                        // MIRROR HACK
                        int row_x_mirrored = (int)(px + f->front.w);

                        batch_add_quad_gl(batch,
                                          (float)row_x_mirrored,
                                          (float)row_y,
                                          (float)row_w, (float)row_h,
                                          f->left.u0, v0,
                                          f->left.u1, v1,
                                          (SDL_Color){255,255,255,255});
                    }
                }
            }

            // FRONT FACE
            batch_add_quad_gl(batch,
                              px,
                              front_y,
                              f->front.w, f->front.h,
                              f->front.u0, f->front.v0, f->front.u1, f->front.v1,
                              (SDL_Color){255,255,255,255});
        }
    }

    // PASS 2: LEFT + RIGHT faces (drawn on top of everything)
    for (int y = start_y; y < end_y; y++) {
        for (int x = start_x; x < end_x; x++) {

            ShaiaTile* t = &g_map->tiles[y * g_map->width + x];
            if (t->type == TILE_EMPTY)
                continue;

            int id = visual_id(t);
            if (id < 0 || id >= 16)
                continue;

            TileFaces* f = &g_faces[id];
            if (f->front.w == 0)
                continue;

            float px = x * TILE_SIZE - cam_x;
            float py = y * TILE_SIZE - cam_y;

            float left_y  = py +  8.0f;

            bool empty_above = is_empty_tile(x, y - 1);
            bool empty_left  = is_empty_tile(x - 1, y);
            bool empty_right = is_empty_tile(x + 1, y);

            bool is_slope =
                (t->type == TILE_SLOPE_L1) ||
                (t->type == TILE_SLOPE_L2) ||
                (t->type == TILE_SLOPE_R1) ||
                (t->type == TILE_SLOPE_R2);

            // LEFT FACE
            if (f->left.w > 0) {

                if (empty_left) {
                    int visible_h = f->left.h;

                    if (!empty_above) {
                        visible_h = 32;
                    }

                    float uv_cut = (float)visible_h / (float)f->left.h;
                    float v1 = f->left.v0 + (f->left.v1 - f->left.v0) * uv_cut;

                    batch_add_quad_gl(batch,
                                      px - f->left.w,
                                      left_y + (f->left.h - visible_h),
                                      f->left.w, visible_h,
                                      f->left.u0, v1 - (v1 - f->left.v0), f->left.u1, v1,
                                      (SDL_Color){255,255,255,255});
                } else {
                    // HACK Special case: LEFT tile is L2 → 16x16 triangle on LEFT FACE
                    bool left_is_L2 = false;
                    if (!empty_left) {
                        ShaiaTile* lt = &g_map->tiles[y * g_map->width + (x - 1)];
                        left_is_L2 = (lt->type == TILE_SLOPE_L2);
                    }

                    if (!is_slope && empty_above && f->top.w > 0 && left_is_L2) {
                        int ext_h = 16;

                        for (int i = 0; i < ext_h; i++) {
                            int row_h = 1;
                            int row_y = (int)(left_y - ext_h + 16) + i;
                            int row_w = f->left.w - i;
                            int row_x = (int)(px - f->left.w) + i;

                            float v0 = f->left.v0 + ((float)i / (float)f->left.h) * (f->left.v1 - f->left.v0);
                            float v1 = f->left.v0 + ((float)(i + 1) / (float)f->left.h) * (f->left.v1 - f->left.v0);

                            batch_add_quad_gl(batch,
                                              (float)row_x,
                                              (float)row_y,
                                              (float)row_w, (float)row_h,
                                              f->left.u0, v0,
                                              f->left.u1, v1,
                                              (SDL_Color){255,255,255,255});
                        }
                    }
                }
            }

            // RIGHT FACE for R1 slopes only
            if (t->type == TILE_SLOPE_R1) {

                FaceUV* rf = &f->right;

                if (rf->w > 0 && empty_right) {

                    int visible_h = rf->h;
                    if (!empty_above)
                        visible_h = 32;

                    float uv_cut = (float)visible_h / (float)rf->h;
                    float v1 = rf->v0 + (rf->v1 - rf->v0) * uv_cut;

                    batch_add_quad_gl(batch,
                                      px + f->front.w,
                                      left_y + (rf->h - visible_h),
                                      rf->w, visible_h,
                                      rf->u0, rf->v0,
                                      rf->u1, v1,
                                      (SDL_Color){255,255,255,255});
                }
            }
        }
    }

    batch_flush_gl(batch, g_programs[SHADER_BASIC],
                   0, 0,
                   g_frame_time.ticks * 0.001f,
                   resx, resy);
}


// portrait.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "portrait.h"
#include <iso646.h>
#include <string.h>
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "sprite_renderer.h"   // for ui_batch_gl, SpriteBatchGL, GLTexture
#include "OpenGL_texture.h"

//TODO put em in the correct spot!
GLTexture g_portrait_sheet1 = {0};
GLTexture g_portrait_sheet2 = {0};
GLTexture g_portrait_frame = {0};


/* TODO
e.g.
typedef struct {
    GLTexture portrait_sheet1;
    GLTexture portrait_sheet2;

    SpriteBatchGL portraits;

    uint32_t last_frame_change;
    int idle_frame;
} PortraitSystem;

and
PortraitSystem portraits; to RendererContext or RendererBatches.
Replace globals with:
#define portrait_sheet1   (g_ctx.portraits.portrait_sheet1)
#define portrait_sheet2   (g_ctx.portraits.portrait_sheet2)
#define portraits_batch_gl (g_ctx.portraits.portraits)
#define portrait_idle_frame (g_ctx.portraits.idle_frame)

. Initialize everything in renderer_init
batch_init_gl(&portraits_batch_gl, g_white, 128);
portraits_batch_gl.batch.debug_name = "portraits_batch_gl";

portrait_sheet1 = gl_create_texture_from_png("Assets/Portraits_1.png");
portrait_sheet2 = gl_create_texture_from_png("Assets/Portraits_2.png");

g_ctx.portraits.last_frame_change = 0;
g_ctx.portraits.idle_frame = 0;



void portrait_update_animation(void) {
uint32_t now = SDL_GetTicks();
if (now - g_ctx.portraits.last_frame_change > 500) {
    g_ctx.portraits.idle_frame = (rand() & 1);
    g_ctx.portraits.last_frame_change = now;
    }
}

*/

// Compute UV coordinates inside the spritesheet
PortraitUV portrait_get_uv(int sheet, int index, int frame_offset) {
    PortraitUV uv = {0, 0, PORTRAIT_FRAME_W, PORTRAIT_FRAME_H};

    if (sheet < 0 || sheet > 1) return uv;
    if (index < 0 || index > 49) return uv;

    int global_frame = index * PORTRAIT_FRAMES_PER_CHAR + frame_offset;

    int col = global_frame % PORTRAIT_SHEET_COLUMNS;
    int row = global_frame / PORTRAIT_SHEET_COLUMNS;

    uv.x = PORTRAIT_ROW_PAD_START + col * (PORTRAIT_FRAME_W + PORTRAIT_ROW_PADDING);
    uv.y = PORTRAIT_COL_PAD_START + row * (PORTRAIT_FRAME_H + PORTRAIT_COL_PADDING);

    return uv;
}

// Player portrait selection
int portrait_get_player(GameState* g) {
    if (!g || !g->player) return -1;

    switch (g->player->gender) {
        case GENDER_MALE:       return MAKE_PORTRAIT(PORTRAIT_SHEET1, 0);
        case GENDER_FEMALE:     return MAKE_PORTRAIT(PORTRAIT_SHEET1, 24);
        case GENDER_BINARY:     return MAKE_PORTRAIT(PORTRAIT_SHEET1, 42);
        case GENDER_TERNARY:    return MAKE_PORTRAIT(PORTRAIT_SHEET1, 2);
        case GENDER_QUANTUM:    return MAKE_PORTRAIT(PORTRAIT_SHEET1, 29);
        case GENDER_PRIMORDIAL: return MAKE_PORTRAIT(PORTRAIT_SHEET2, 15);
        case GENDER_UNDEFINED:  return MAKE_PORTRAIT(PORTRAIT_SHEET1, 43);
        case GENDER_TRANSGENDER:return MAKE_PORTRAIT(PORTRAIT_SHEET1, 32);
        default: return -1;
    }
}

// Target portrait selection (NPCs, bosses, enemies)
int portrait_get_target(GameState* g) {
    if (!g || !g->player) return -1;

    int px = g->player->position.x / TILE_SIZE;
    int py = g->player->position.y / TILE_SIZE;

    Waffe* weapon = get_equipped_weapon(g->player);
    if (!weapon) return -1;

    Direction dir = get_target_dir(g);
    TargetResult result = get_unit_in_direction(g, px, py, dir, weapon);

    if (!result.unit || result.index < 0) return -1;

    // Vendor NPCs
    if (result.isVendor && result.index >= 0 && result.index < MAX_INTERACTABLES) {
        InteractableNPC* npc = &g->interactables[result.index];
        if (!npc->active || npc->type != INTERACTABLE_VENDOR) return 49;

        switch (npc->vendor_type) {
            case VENDOR_TYPE_ALCHEMIST: return MAKE_PORTRAIT(PORTRAIT_SHEET1, 45);
            case VENDOR_TYPE_ARMOUR:    return MAKE_PORTRAIT(PORTRAIT_SHEET1, 3);
            case VENDOR_TYPE_WEAPON:    return MAKE_PORTRAIT(PORTRAIT_SHEET1, 18);
            default: return 49;
        }
    }

    // Bosses
    if (result.isBoss && result.index >= 0 && result.index < MAX_BOSSES) {
        BossUnit* boss = &g->bosses[result.index];
        Kaempfer* k = boss->kaempfer_ptr;
        if (!k || !k->name) return 49;

        if (strcmp(k->name, "Succubus") == 0)
            return MAKE_PORTRAIT(PORTRAIT_SHEET2, 35);

        if (strcmp(k->name, "Shaia") == 0)
            return MAKE_PORTRAIT(PORTRAIT_SHEET2, 45);

        return 49; // fallback for Kraken, Tentacles, etc.
    }

    // Generic enemies
    return 49;
}

static void portrait_render_frame(int dst_x, int dst_y)
{
    GLTexture* tex = &g_portrait_frame;
    if (!tex->id) return;

    // Frame size (adjust to your PNG)
    const int fw = 56;
    const int fh = 72;

    // If batch texture differs, flush first
    if (portraits_batch_gl.texture.id != tex->id &&
        portraits_batch_gl.batch.vertex_count > 0)
    {
        batch_flush_gl(&portraits_batch_gl, g_programs[SHADER_BASIC],
                       0, 0, 0, g_off.width, g_off.height);
    }

    portraits_batch_gl.texture = *tex;

    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 1.0f;
    float v1 = 1.0f;

    SDL_Color white = {255,255,255,255};

    batch_add_quad_gl(&portraits_batch_gl,
                      dst_x - 4, dst_y - 4,   // small offset so frame surrounds portrait
                      fw, fh,
                      u0, v0, u1, v1,
                      white);
}

void portrait_render_gl(int encoded_portrait,
                        int frame_offset,
                        int dst_x, int dst_y)
{
    if (encoded_portrait < 0) return;

    int sheet = GET_PORTRAIT_SHEET(encoded_portrait);
    int index = GET_PORTRAIT_INDEX(encoded_portrait);
    if (sheet < 0 || sheet > 1) return;

    PortraitUV uv = portrait_get_uv(sheet, index, frame_offset);

    GLTexture* tex = (sheet == PORTRAIT_SHEET1)
    ? &g_portrait_sheet1
    : &g_portrait_sheet2;

    if (!tex->id) return;

    if (portraits_batch_gl.texture.id != tex->id &&
        portraits_batch_gl.batch.vertex_count > 0)
    {
        batch_flush_gl(&portraits_batch_gl, g_programs[SHADER_BASIC],
                       0, 0, 0, g_off.width, g_off.height);
    }

    portraits_batch_gl.texture = *tex;

    float u0 = (float)uv.x / tex->width;
    float v0 = (float)uv.y / tex->height;
    float u1 = (float)(uv.x + uv.w) / tex->width;
    float v1 = (float)(uv.y + uv.h) / tex->height;

    SDL_Color white = {255,255,255,255};

    batch_add_quad_gl(&portraits_batch_gl,
                      dst_x, dst_y,
                      uv.w, uv.h,
                      u0, v0, u1, v1,
                      white);

    // Draw frame on top
    portrait_render_frame(dst_x, dst_y);
}



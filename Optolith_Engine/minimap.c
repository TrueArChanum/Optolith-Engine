
//  minimap.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "minimap.h"

#include "memguard.h"
#include "tile.h"              // Tile, get_tile()
#include "OpenGL_context.h"    // draw_rect_gl()
#include "SDL.h"

// Logical resolution is 384x216
#define MINIMAP_TILE_SIZE   2
#define MINIMAP_VIEW        32
#define MINIMAP_SIZE        (MINIMAP_VIEW * MINIMAP_TILE_SIZE)

static inline bool minimap_in_bounds(int dx, int dy, int half) {
    return dx >= -half && dx < half && dy >= -half && dy < half;
}

// Top-right corner in logical space
static const int MINIMAP_X = 384 - MINIMAP_SIZE - 4;
static const int MINIMAP_Y = 4;

static SDL_Color rgb(int r, int g, int b) {
    SDL_Color c = { (Uint8)r, (Uint8)g, (Uint8)b, 255 };
    return c;
}

static SDL_Color terrain_color(int t) {
    switch (t) {
        case 0: return rgb(0x33, 0xaa, 0x55);
        case 1: return rgb(0x22, 0xaa, 0x33);
        case 2: return rgb(0x99, 0x66, 0x44);
        case 3: return rgb(0x88, 0x88, 0x88);
        case 4: return rgb(0xcc, 0xcc, 0xcc);
        case 5: return rgb(0x00, 0x00, 0xff);
        case 6: return rgb(0xee, 0xdd, 0xcc);
        default: return rgb(0, 0, 0);
    }
}

static SDL_Color house_tile_color(int type) {
    if (type == HOUSE_FLOOR || type == HOUSE_FLOOR_ALT) {
        return rgb(0x99, 0xcc, 0xff);
    }
    if (type >= HOUSE_WALL_LOWER_TOP && type <= HOUSE_WALL_UPPER_CORNER_BOTTOM_RIGHT) {
        return rgb(0x00, 0x33, 0x66);
    }
    if (type == HOUSE_WATER) {
        return rgb(0x00, 0x66, 0xcc);
    }
    return rgb(0, 0, 0);
}

static void draw_house_like(const House* h, int px, int py, int half) {
    if (!h) return;

    for (int i = 0; i < h->num_tiles; i++) {
        const HouseTile* t = &h->tiles[i];

        SDL_Color c = house_tile_color(t->type);
        if (c.a == 0) continue;

        // Compute relative tile offset
        int dx = t->x - px;
        int dy = t->y - py;

        // Clamp to minimap window
        if (!minimap_in_bounds(dx, dy, half)) continue;

        // Convert to minimap pixel coords
        int mx = MINIMAP_X + (dx + half) * MINIMAP_TILE_SIZE;
        int my = MINIMAP_Y + (dy + half) * MINIMAP_TILE_SIZE;

        draw_rect_gl(mx, my, MINIMAP_TILE_SIZE, MINIMAP_TILE_SIZE, c);
    }
}

void minimap_render(GameState* game) {
    if (!game || !game->player) return;

    const int half = MINIMAP_VIEW / 2;

    int px = game->player->position.x / TILE_SIZE;
    int py = game->player->position.y / TILE_SIZE;

    // Background
    draw_rect_gl(MINIMAP_X, MINIMAP_Y, MINIMAP_SIZE, MINIMAP_SIZE, rgb(0, 80, 0));

    // ─────────────────────────────── Terrain ───────────────────────────────
    for (int dy = -half; dy < half; dy++) {
        for (int dx = -half; dx < half; dx++) {

            int tx = px + dx;
            int ty = py + dy;

            Tile* tile = get_tile(tx, ty);
            if (!tile) continue;

            SDL_Color c = terrain_color(tile->terrain_type);

            int mx = MINIMAP_X + (dx + half) * MINIMAP_TILE_SIZE;
            int my = MINIMAP_Y + (dy + half) * MINIMAP_TILE_SIZE;

            draw_rect_gl(mx, my, MINIMAP_TILE_SIZE, MINIMAP_TILE_SIZE, c);
        }
    }

    // ─────────────────────────────── Houses ───────────────────────────────
    draw_house_like(game->village_house,   px, py, half);
    draw_house_like(game->basement_house,  px, py, half);

    if (game->is_in_cave &&
        game->current_cave_level >= 1 &&
        game->current_cave_level < MAX_CAVE_LEVELS) {
        draw_house_like(game->cave_levels[game->current_cave_level], px, py, half);
        }

        draw_house_like(game->cave, px, py, half); // handcrafted cave

        // ─────────────────────────────── Enemies ───────────────────────────────
        for (int i = 0; i < game->enemy_count; i++) {
            Unit* u = &game->enemy_units[i];

            if (!u) continue;
            if (is_poisoned_ptr(u)) continue;
            if (!u->movement) continue;
            if (is_poisoned_ptr(u->movement)) continue;

            int dx = u->movement->logical_x - px;
            int dy = u->movement->logical_y - py;

            if (!minimap_in_bounds(dx, dy, half)) continue;

            int mx = MINIMAP_X + (dx + half) * MINIMAP_TILE_SIZE;
            int my = MINIMAP_Y + (dy + half) * MINIMAP_TILE_SIZE;

            draw_rect_gl(mx, my, MINIMAP_TILE_SIZE, MINIMAP_TILE_SIZE, rgb(255, 0, 0));
        }

        // ─────────────────────────────── NPCs ───────────────────────────────
        for (int i = 0; i < MAX_INTERACTABLES; i++) {
            InteractableNPC* npc = &game->interactables[i];
            if (!npc->active || !npc->unit.movement) continue;

            int dx = npc->unit.movement->logical_x - px;
            int dy = npc->unit.movement->logical_y - py;

            if (!minimap_in_bounds(dx, dy, half)) continue;

            int mx = MINIMAP_X + (dx + half) * MINIMAP_TILE_SIZE;
            int my = MINIMAP_Y + (dy + half) * MINIMAP_TILE_SIZE;

            draw_rect_gl(mx, my, MINIMAP_TILE_SIZE, MINIMAP_TILE_SIZE, rgb(180, 180, 180));
        }

        // ─────────────────────────────── Bosses ───────────────────────────────
        for (int i = 0; i < game->boss_count; i++) {
            BossUnit* b = &game->bosses[i];
            if (!b->active || !b->unit.movement) continue;

            int dx = b->unit.movement->logical_x - px;
            int dy = b->unit.movement->logical_y - py;

            if (!minimap_in_bounds(dx, dy, half)) continue;

            int mx = MINIMAP_X + (dx + half) * MINIMAP_TILE_SIZE;
            int my = MINIMAP_Y + (dy + half) * MINIMAP_TILE_SIZE;

            draw_rect_gl(mx, my, MINIMAP_TILE_SIZE, MINIMAP_TILE_SIZE, rgb(192, 0, 255));
        }

        // ─────────────────────────────── Player marker ───────────────────────────────
        draw_rect_gl(
            MINIMAP_X + half * MINIMAP_TILE_SIZE,
            MINIMAP_Y + half * MINIMAP_TILE_SIZE,
            MINIMAP_TILE_SIZE, MINIMAP_TILE_SIZE,
            rgb(255, 255, 255)
        );
}

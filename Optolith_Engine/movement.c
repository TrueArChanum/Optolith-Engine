
//  movement.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "movement.h"
#include "SDL.h"
#include "rules.h"
#include "config.h"
#include "tile.h"
#include "push.h"
#include "memguard.h"

enum { COST_SCALE = 100 };

void movement_init(Movement* m, int tile_x, int tile_y,
                   void (*on_start)(struct Unit*), void (*on_end)(struct Unit*)) {

    m->logical_x = tile_x;
    m->logical_y = tile_y;
    m->render_x  = tile_x * TILE_SIZE;
    m->render_y  = tile_y * TILE_SIZE;

    m->start_x = tile_x;
    m->start_y = tile_y;
    m->target_x = tile_x;
    m->target_y = tile_y;

    m->state = MOVE_IDLE;
    m->step = 0;
    m->move_frames = 0;

    m->mode = MOVE_MODE_DEFAULT;

    m->on_move_start = on_start;
    m->on_move_end   = on_end;
    m->owner = NULL;

    // Dash-related flags: set to valid booleans
    m->queued_dash = false;
    m->dash_dir = DOWN;

    m->footstep_timer = 0;
    m->last_movement_sound_time = 0;

}

MoveResult movement_start(Movement* m, Direction dir) {
    if (m->state == MOVE_MOVING) return MOVE_BLOCKED;

    int next_x = m->logical_x;
    int next_y = m->logical_y;

    switch (dir) {
        case UP:    next_y--; break;
        case DOWN:  next_y++; break;
        case LEFT:  next_x--; break;
        case RIGHT: next_x++; break;
        default: return MOVE_BLOCKED;
    }

    #ifndef WORLD_IS_UNLIMITED
    if (next_x < 0 || next_y < 0 || next_x >= 512 || next_y >= 512) {
        return MOVE_BLOCKED;
    }
    #endif

    Tile* tile = get_tile(next_x, next_y);
    if (!tile) return MOVE_BLOCKED;

    int terrain_cost = 255;

    switch (m->mode) {
        case MOVE_MODE_FLYING:
            terrain_cost = 100;
            break;

        case MOVE_MODE_AQUATIC: {
            bool is_water = (tile->terrain_type == TERRAIN_WATER);
            bool can_crawl = false;

            if (m->owner && m->owner->kaempfer_ptr) {
                Kaempfer* k = m->owner->kaempfer_ptr;
                can_crawl = k->canCrawlOnLand;
            }

            if (is_water) {
                terrain_cost = 100;
            } else if (can_crawl) {
                terrain_cost = tile->movement_cost + 5;
                // Block if terrain is effectively impassable (e.g. hills/mountains)
                if (terrain_cost >= 255) terrain_cost = 255;
            } else {
                terrain_cost = 255; // hard block
            }

            break;
        }

        case MOVE_MODE_DEFAULT:
        default:
            terrain_cost = tile->movement_cost;
            break;
    }

    if (terrain_cost >= 255) return MOVE_BLOCKED;

    // 🐢 Base movement frames from terrain
    m->move_frames = (BASE_MOVE_FRAMES * terrain_cost + COST_SCALE / 10) / COST_SCALE;
    if (m->move_frames < 5) m->move_frames = 5;

    // 💥 Apply leg injury malus if needed
    if (m->owner && m->owner->kaempfer_ptr && m->mode == MOVE_MODE_DEFAULT) {
        Kaempfer* k = m->owner->kaempfer_ptr;
        if (!kannLaufen(k)) {
            m->move_frames *= 2; // 🐌 Slow down due to leg injuries
        }
    }

    m->state = MOVE_MOVING;
    m->direction = dir;
    m->start_x = m->render_x;
    m->start_y = m->render_y;
    m->target_x = next_x * TILE_SIZE;
    m->target_y = next_y * TILE_SIZE;
    m->step = 0;
    m->logical_x = next_x;
    m->logical_y = next_y;

    if (m->on_move_start && m->owner) m->on_move_start(m->owner);

    return MOVE_OK;
}


void movement_update(Movement* m) {
    // 🛡️ Validate movement pointer
    if (!m || is_poisoned_ptr(m)) {
        //SDL_Log("⚠️ movement_update: NULL or poisoned Movement");
        return;
    }

    // 🛡️ Only update if actively moving
    if (m->state != MOVE_MOVING) return;

    m->step++;

    int delta_x = m->target_x - m->start_x;
    int delta_y = m->target_y - m->start_y;

    if (m->move_frames == 0) {
        //SDL_Log("❌ move_frames is zero for unit — skipping movement update");
        return;
    }

    // 🧮 Interpolate render position
    m->render_x = m->start_x + (delta_x * m->step + m->move_frames / 2) / m->move_frames;
    m->render_y = m->start_y + (delta_y * m->step + m->move_frames / 2) / m->move_frames;

    // 🧹 Finalize movement
    if (m->step >= m->move_frames) {
        m->state = MOVE_IDLE;
        m->render_x = m->target_x;
        m->render_y = m->target_y;

        // 🧩 Trigger movement end callback
        if (m->on_move_end && m->owner && !is_poisoned_ptr(m->owner)) {
            m->on_move_end(m->owner);
        }

        // 🎯 Final sync with Kaempfer
        if (m->owner && !is_poisoned_ptr(m->owner)) {
            Unit* u = m->owner;
            if (u->kaempfer_ptr && !is_poisoned_ptr(u->kaempfer_ptr)) {
                Kaempfer* k = u->kaempfer_ptr;
                k->position.x = m->logical_x * TILE_SIZE;
                k->position.y = m->logical_y * TILE_SIZE;
            }
        }

        // 🚀 Handle queued dash for AI
        if (m->queued_dash != 0) {
            m->queued_dash = false;
            if (movement_start(m, m->dash_dir) == MOVE_OK) {
                m->move_frames = MAX(3, m->move_frames / 2);
                if (m->owner) {
                    m->owner->anim_state = STATE_MOVING;
                    m->owner->direction  = m->dash_dir;
                }
            }
        }
    }
}

MoveResult movement_force_start_with_speed(Movement* m, Direction dir, int frames) {
    if (m->state == MOVE_MOVING) return MOVE_BLOCKED;

    int next_x = m->logical_x + direction_dx(dir);
    int next_y = m->logical_y + direction_dy(dir);

    m->logical_x = next_x;
    m->logical_y = next_y;
    m->target_x = next_x * TILE_SIZE;
    m->target_y = next_y * TILE_SIZE;
    m->start_x = m->render_x;
    m->start_y = m->render_y;
    m->step = 0;
    m->move_frames = frames > 0 ? frames : 6;  // fallback

    m->state = MOVE_MOVING;
    m->direction = dir;

    if (m->on_move_start && m->owner) m->on_move_start(m->owner);
    return MOVE_OK;
}

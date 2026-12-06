
//  projectile.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "projectile.h"
#include "SDL_colors.h"
#include "game_init.h"
#include "rules.h"
#include "movement.h"
#include "memguard.h"
#include "OpenGL_sprite_batch.h"
#include <math.h>

Projectile projectiles[MAX_PROJECTILES];

// 🧭 Sprite lookup by type
static SpriteSheet* get_projectile_sheet(const char* type) {
    if (!type) return arrow_sheet;
    if (strcmp(type, "katana")      == 0) return katana_sheet;
    if (strcmp(type, "flail")       == 0) return flail_sheet;
    if (strcmp(type, "spear")       == 0) return spear_sheet;
    if (strcmp(type, "fist")        == 0) return fist_sheet;
    if (strcmp(type, "arrow")       == 0) return arrow_sheet;
    if (strcmp(type, "fangs")       == 0) return fangs_sheet;
    if (strcmp(type, "shuriken")    == 0) return shuriken_sheet;
    return arrow_sheet;
}

// 📐 Fast inverse square root
static float Q_rsqrt(float number) {
    union {
        float f;
        uint32_t i;
    } conv;

    float x2;
    const float threehalfs = 1.5F;

    x2 = number * 0.5F;
    conv.f = number;
    conv.i = 0x5f3759df - (conv.i >> 1);
    conv.f = conv.f * (threehalfs - (x2 * conv.f * conv.f));

    return conv.f;
}

// 🧭 Helper to determine direction between two movement tiles
Direction compute_facing_toward(Movement* target, Movement* source) {
    if (!target || !source) return DOWN;
    int dx = target->logical_x - source->logical_x;
    int dy = target->logical_y - source->logical_y;
    if (abs(dx) > abs(dy)) return (dx > 0) ? RIGHT : LEFT;
    return (dy > 0) ? DOWN : UP;
}

void init_projectile_system(void) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        projectiles[i].active      = false;
        projectiles[i].weapon      = NULL;
        projectiles[i].owns_weapon = false;
        projectiles[i].sheet       = NULL;
        projectiles[i].base_u      = 0.0f;
        projectiles[i].base_v      = 0.0f;
        projectiles[i].stride_u    = 0.0f;
        projectiles[i].stride_v    = 0.0f;
    }
}

void clear_all_projectiles(void) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        projectiles[i].active = false;
        if (projectiles[i].owns_weapon && projectiles[i].weapon && !is_poisoned_ptr(projectiles[i].weapon)) {
            safe_free((void**)&projectiles[i].weapon);
            projectiles[i].owns_weapon = false;
        } else {
            projectiles[i].weapon = NULL;
        }
    }
}

void update_projectiles(float dt) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!projectiles[i].active) continue;

        Projectile* p = &projectiles[i];

        p->x += p->velocity_x * dt;
        p->y += p->velocity_y * dt;

        p->frame_timer += dt;
        if (p->frame_timer >= 0.1f) {
            p->frame = (p->frame + 1) % 6;
            p->frame_timer = 0.0f;
        }

        p->life_timer += dt;

        if (p->life_timer >= p->lifetime) {
            p->active = false;

            if (p->owns_weapon && p->weapon && !is_poisoned_ptr(p->weapon)) {
                safe_free((void**)&p->weapon);
                p->owns_weapon = false;
            } else {
                p->weapon = NULL;
            }

            continue;
        }

        if (p->weapon && !is_poisoned_ptr((void*)p->weapon) && p->weapon->rangeMax >= 3) {
            float dx = p->target_x - p->x;
            float dy = p->target_y - p->y;
            float dist_squared = dx * dx + dy * dy;
            if (dist_squared < 64.0f) {
                p->active = false;

                if (p->owns_weapon && p->weapon && !is_poisoned_ptr(p->weapon)) {
                    safe_free((void**)&p->weapon);
                    p->owns_weapon = false;
                } else {
                    p->weapon = NULL;
                }
            }
        }
    }
}

// ✅ All coordinate math explicitly cast to signed int and float
// Prevents overflow when attacker or target is in negative chunk (e.g. UP/LEFT from origin)
// - Casts TILE_SIZE, SPRITE_ELEVATION_Y, and rng_range() to int
// - Uses logical_x instead of render_x for safe world-space targeting
// - Ensures all positions are stored as float to avoid wraparound
void create_projectile(Kaempfer* attacker, Unit* attacker_unit,
                       Kaempfer* target, Unit* target_unit) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!projectiles[i].active) {
            Projectile* p = &projectiles[i];
            Movement* am = attacker_unit->movement;
            Movement* tm = target_unit->movement;
            if (!am || !tm) return;

            p->attacker = attacker;
            p->target   = target;

            const Waffe* source_weapon = get_equipped_weapon(attacker);
            if (source_weapon && !is_poisoned_ptr((void*)source_weapon)) {
                p->weapon = malloc(sizeof(Waffe));
                if (p->weapon) {
                    memcpy(p->weapon, source_weapon, sizeof(Waffe));
                    p->owns_weapon = true;
                } else {
                    p->weapon = NULL;
                    p->owns_weapon = false;
                }
            } else {
                p->weapon = NULL;
                p->owns_weapon = false;
            }

            // ✅ Cache the sprite sheet once here
            p->sheet = get_projectile_sheet(p->weapon ? p->weapon->projectileType : NULL);

            // ✅ Precompute atlas UV base + stride if sheet is valid
            if (p->sheet) {
                int padding = 1;
                int unit_x = p->sheet->atlas_col * (TILE_SIZE * 6 + padding);
                int unit_y = p->sheet->atlas_row * (TILE_SIZE + padding);

                p->base_u   = unit_x / (float)atlas_units_width;
                p->base_v   = unit_y / (float)atlas_units_height;
                p->stride_u = TILE_SIZE / (float)atlas_units_width;
                p->stride_v = TILE_SIZE / (float)atlas_units_height;
            } else {
                p->base_u = p->base_v = p->stride_u = p->stride_v = 0.0f;
            }

            attacker_unit->direction = compute_facing_toward(tm, am);

            int ax = (int)(am->logical_x) * (int)TILE_SIZE + (int)(TILE_SIZE / 2);
            int ay = (int)(am->logical_y) * (int)TILE_SIZE + (int)(TILE_SIZE / 2) - (int)SPRITE_ELEVATION_Y;

            int nudge = (int)(TILE_SIZE / 6);
            switch (attacker_unit->direction) {
                case UP:    ay -= nudge; break;
                case DOWN:  ay += nudge; break;
                case LEFT:  ax -= nudge; break;
                case RIGHT: ax += nudge; break;
                default: break;
            }

            int scatter_x = (int)rng_range(&world_rng, TILE_SIZE / 2);
            int scatter_y = (int)rng_range(&world_rng, TILE_SIZE / 2);

            #define PROJECTILE_OFFSET 6.0f
            p->start_x = (float)(ax + scatter_x) - PROJECTILE_OFFSET;
            p->start_y = (float)(ay + scatter_y) - PROJECTILE_OFFSET;

            #define TILE_CENTER_OFFSET 12.0f
            p->target_x = (float)(tm->logical_x * TILE_SIZE) + TILE_CENTER_OFFSET;
            p->target_y = (float)(tm->logical_y * TILE_SIZE) + TILE_CENTER_OFFSET - (float)SPRITE_ELEVATION_Y;

            p->x = p->start_x;
            p->y = p->start_y;

            // 🧮 Compute velocity
            float dx = p->target_x - p->start_x;
            float dy = p->target_y - p->start_y;
            float dist_squared = dx * dx + dy * dy;

            if (dist_squared < 1.0f) {
                p->active = false;
                return;
            }

            float distance = 1.0f / Q_rsqrt(dist_squared);
            p->speed = 600.0f;
            p->velocity_x = (dx / distance) * p->speed;
            p->velocity_y = (dy / distance) * p->speed;

            p->frame        = 0;
            p->frame_timer  = 0.0f;
            p->life_timer   = 0.0f;

            int travel_px = (p->weapon && p->weapon->rangeMax == 1) ? 30 :
            (p->weapon && p->weapon->rangeMax == 2) ? 60 : 96;
            p->lifetime = (float)travel_px / p->speed;

            p->active = true;

            GameState* state = get_game_state();
            int sound_x = (int)(am->logical_x * TILE_SIZE);
            int sound_y = (int)(am->logical_y * TILE_SIZE);

            if (p->weapon && p->weapon->attackSound)
                play_sound_near_player(state, sound_x, sound_y, p->weapon->attackSound);
            else
                play_sound_near_player(state, sound_x, sound_y, "fangs");

            break;
        }
    }
}

void render_projectiles_gl(void) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!projectiles[i].active) continue;

        Projectile* p = &projectiles[i];
        SpriteSheet* sheet = p->sheet;
        if (!sheet || !sheet->gltex.id) continue;

        // WORLD-SPACE position
        float world_x = p->x;
        float world_y = p->y;

        int frame = p->frame;

        float u0 = p->base_u + frame * p->stride_u;
        float v0 = p->base_v;
        float u1 = u0 + p->stride_u;
        float v1 = v0 + p->stride_v;

        //float angle_rad = atan2f(p->velocity_y, p->velocity_x) + M_PI_2;  // BUG
        //float angle_deg = angle_rad * 180.0f / M_PI;
        float angle_rad = atan2f(p->velocity_y, p->velocity_x) + 1.57079632679f;
        float angle_deg = angle_rad * 57.2957795131f;  // 180/pi

        float draw_x = world_x - (TILE_SIZE / 2.0f);
        float draw_y = world_y - (TILE_SIZE / 2.0f);

        batch_add_rotated_quad_gl(&projectiles_batch_gl,
                                  draw_x, draw_y,
                                  (float)TILE_SIZE, (float)TILE_SIZE,
                                  u0, v0, u1, v1,
                                  COLOR_WHITE,
                                  angle_deg);
    }
}

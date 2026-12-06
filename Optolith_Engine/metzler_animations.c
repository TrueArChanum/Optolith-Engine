
// metzler_animations.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_animations.h"
#include "asset_manager.h"
#include <SDL2/SDL.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

MetzlerEnemySprites g_imp_sprites;   // storage

bool metzler_load_all_enemies(void)
{
    // Imp atlas (names like: imp_walk_F_, imp_attack_FL_, imp_pain_B_, imp_death_default_, imp_gib_)
    if (!metzler_load_enemy_sprites("Atlas_Imp.png",
        "Atlas_Imp.txt",
        &g_imp_sprites))
    {
        SDL_Log("Failed to load Imp sprites");
        return false;
    }

    // Later: load more enemies here (Zombie, etc.)

    return true;
}

// Compute Doom-style 8-direction index
int metzler_compute_dir(float enemy_angle, float dx, float dz)
{
    // Angle from enemy → player, same convention as everywhere else
    float angle_to_player = atan2f(dx, dz);

    // Player direction in enemy's local space
    float rel = angle_to_player - enemy_angle;

    // Normalize to [0, 2π)
    const float TAU = 6.28318530718f;
    while (rel < 0.0f)   rel += TAU;
    while (rel >= TAU)   rel -= TAU;

    // 8 directions around the enemy – use nearest sector
    float sector = rel * (8.0f / TAU);   // [0,8)
    int dir = (int)floorf(sector + 0.5f); // round to nearest

    return dir & 7; // wrap 0–7
}

static void mirror_anim(MetzlerAnimation* dst, const MetzlerAnimation* src)
{
    // shallow copy basic fields
    dst->name        = src->name ? strdup(src->name) : NULL;
    dst->frame_count = src->frame_count;
    dst->frame_time  = src->frame_time;

    if (src->frame_count <= 0 || !src->frames) {
        dst->frames = NULL;
        return;
    }

    dst->frames = (MetzlerFrame*)malloc(sizeof(MetzlerFrame) * src->frame_count);
    for (int i = 0; i < src->frame_count; i++) {
        dst->frames[i] = src->frames[i];
        dst->frames[i].mirror = true;   // key part
    }
}

//
// Helper: map normalized animation name → pointer inside MetzlerEnemySprites
// Normalized names are like:
//   walk_F, walk_FL, walk_L, walk_BL, walk_B
//   attack_F, attack_FL, attack_L, attack_BL, attack_B
//   pain_F, pain_FL, pain_L, pain_BL, pain_B
//   death_default, death_alt, gib
//
static MetzlerAnimation* find_anim(MetzlerEnemySprites* e, const char* name)
{
    // Walk
    if (strcmp(name, "walk_F")  == 0) return &e->walk[DIR_F];
    if (strcmp(name, "walk_FL") == 0) return &e->walk[DIR_FL];
    if (strcmp(name, "walk_L")  == 0) return &e->walk[DIR_L];
    if (strcmp(name, "walk_BL") == 0) return &e->walk[DIR_BL];
    if (strcmp(name, "walk_B")  == 0) return &e->walk[DIR_B];

    // Attack
    if (strcmp(name, "attack_F")  == 0) return &e->attack[DIR_F];
    if (strcmp(name, "attack_FL") == 0) return &e->attack[DIR_FL];
    if (strcmp(name, "attack_L")  == 0) return &e->attack[DIR_L];
    if (strcmp(name, "attack_BL") == 0) return &e->attack[DIR_BL];
    if (strcmp(name, "attack_B")  == 0) return &e->attack[DIR_B];

    // Pain
    if (strcmp(name, "pain_F")  == 0) return &e->pain[DIR_F];
    if (strcmp(name, "pain_FL") == 0) return &e->pain[DIR_FL];
    if (strcmp(name, "pain_L")  == 0) return &e->pain[DIR_L];
    if (strcmp(name, "pain_BL") == 0) return &e->pain[DIR_BL];
    if (strcmp(name, "pain_B")  == 0) return &e->pain[DIR_B];

    // Death / Gib
    if (strncmp(name, "death", 5) == 0) return &e->death; // death_default, death_alt, etc.
    if (strncmp(name, "gib",   3) == 0) return &e->gib;

    return NULL;
}

//
// Normalize raw atlas entry name:
//   "imp_walk_F_"          → "walk_F"
//   "imp_attack_FL_"       → "attack_FL"
//   "imp_pain_B_"          → "pain_B"
//   "imp_death_default_"   → "death_default"
//   "imp_gib_"             → "gib"
//
static void normalize_anim_name(char* anim_name)
{
    // Strip enemy prefix up to first underscore
    char* first_underscore = strchr(anim_name, '_');
    if (first_underscore) {
        char* base = first_underscore + 1; // skip the underscore
        memmove(anim_name, base, strlen(base) + 1);
    }

    // Strip trailing underscore if present
    size_t len = strlen(anim_name);
    if (len > 0 && anim_name[len - 1] == '_') {
        anim_name[len - 1] = '\0';
    }
}


// Load atlas + metadata
bool metzler_load_enemy_sprites(
    const char* png,
    const char* txt,
    MetzlerEnemySprites* out_enemy)
{
    memset(out_enemy, 0, sizeof(*out_enemy));

    // Load atlas texture
    out_enemy->atlas = asset_load_texture(png);
    if (!out_enemy->atlas.id) {
        SDL_Log("Failed to load enemy atlas: %s", png);
        return false;
    }

    // Load metadata text
    uint32_t txt_size = 0;
    uint8_t* txt_data = asset_load_raw(txt, &txt_size);
    if (!txt_data) {
        SDL_Log("Failed to load enemy atlas metadata: %s", txt);
        return false;
    }

    char* text = (char*)malloc(txt_size + 1);
    memcpy(text, txt_data, txt_size);
    text[txt_size] = '\0';
    free(txt_data);

    // Parse header
    int sprite_size = 0, rows = 0, cols = 0;
    char* cursor = text;

    sscanf(cursor, "sprite_size %d", &sprite_size);
    cursor = strchr(cursor, '\n');
    if (!cursor) { free(text); return false; }
    cursor++;

    // padding line may exist; we can skip it if present
    if (strncmp(cursor, "padding", 7) == 0) {
        int padding = 0;
        sscanf(cursor, "padding %d", &padding);
        cursor = strchr(cursor, '\n');
        if (!cursor) { free(text); return false; }
        cursor++;
    }

    sscanf(cursor, "rows %d", &rows);
    cursor = strchr(cursor, '\n');
    if (!cursor) { free(text); return false; }
    cursor++;

    sscanf(cursor, "cols %d", &cols);
    cursor = strchr(cursor, '\n');
    if (!cursor) { free(text); return false; }
    cursor++;

    float atlas_w = (float)(cols * sprite_size);
    float atlas_h = (float)(rows * sprite_size);

    // Parse animation entries
    char raw_name[256];
    int row = 0, frame_count = 0;

    while (sscanf(cursor, "%255s %d %d", raw_name, &row, &frame_count) == 3)
    {
        char anim_name[256];
        strncpy(anim_name, raw_name, sizeof(anim_name));
        anim_name[sizeof(anim_name) - 1] = '\0';

        // Normalize: strip enemy prefix + trailing underscore
        normalize_anim_name(anim_name);

        MetzlerAnimation* a = find_anim(out_enemy, anim_name);
        if (!a) {
            SDL_Log("Unknown animation '%s' (raw '%s') in %s",
                    anim_name, raw_name, txt);
        } else {
            if (a->name) free(a->name);
            a->name        = strdup(anim_name);
            a->frame_count = frame_count;
            a->frame_time  = 0.08f;

            if (a->frames) free(a->frames);
            a->frames = (MetzlerFrame*)malloc(sizeof(MetzlerFrame) * frame_count);

            for (int i = 0; i < frame_count; i++) {
                MetzlerFrame* fr = &a->frames[i];
                fr->tex    = out_enemy->atlas;
                fr->width  = sprite_size;
                fr->height = sprite_size;
                fr->mirror = false;

                int px = i * sprite_size;
                int py = row * sprite_size;

                fr->u0 = (float)px / atlas_w;
                fr->v0 = (float)py / atlas_h;
                fr->u1 = (float)(px + sprite_size) / atlas_w;
                fr->v1 = (float)(py + sprite_size) / atlas_h;
                // sprite‑sheet alignment
                fr->pivot_x = sprite_size * 0.5f;   // centered horizontally
                fr->pivot_y = 0.0f;                 // bottom of frame

            }
        }

        char* next = strchr(cursor, '\n');
        if (!next) break;
        cursor = next + 1;

        // HACK
        if (strncmp(anim_name, "attack", 6) == 0) {
            a->frame_time = 0.08f * 2.0f;   // ⬅ half speed (slower)
        }
    }

    // Build right-facing directions by mirroring left ones

    // Walk
    if (out_enemy->walk[DIR_FL].frame_count > 0)
        mirror_anim(&out_enemy->walk[DIR_FR], &out_enemy->walk[DIR_FL]);
    if (out_enemy->walk[DIR_L].frame_count > 0)
        mirror_anim(&out_enemy->walk[DIR_R],  &out_enemy->walk[DIR_L]);
    if (out_enemy->walk[DIR_BL].frame_count > 0)
        mirror_anim(&out_enemy->walk[DIR_BR], &out_enemy->walk[DIR_BL]);

    // Attack
    if (out_enemy->attack[DIR_FL].frame_count > 0)
        mirror_anim(&out_enemy->attack[DIR_FR], &out_enemy->attack[DIR_FL]);
    if (out_enemy->attack[DIR_L].frame_count > 0)
        mirror_anim(&out_enemy->attack[DIR_R],  &out_enemy->attack[DIR_L]);
    if (out_enemy->attack[DIR_BL].frame_count > 0)
        mirror_anim(&out_enemy->attack[DIR_BR], &out_enemy->attack[DIR_BL]);

    // Pain
    if (out_enemy->pain[DIR_FL].frame_count > 0)
        mirror_anim(&out_enemy->pain[DIR_FR], &out_enemy->pain[DIR_FL]);
    if (out_enemy->pain[DIR_L].frame_count > 0)
        mirror_anim(&out_enemy->pain[DIR_R],  &out_enemy->pain[DIR_L]);
    if (out_enemy->pain[DIR_BL].frame_count > 0)
        mirror_anim(&out_enemy->pain[DIR_BR], &out_enemy->pain[DIR_BL]);

    printf("Imp atlas texture id = %u\n", g_imp_sprites.atlas.id);

    free(text);
    return true;
}

// Free all animations
void metzler_free_enemy_sprites(MetzlerEnemySprites* e)
{
    if (!e) return;

    // Free all animations
    MetzlerAnimation* list[] = {
        // walk
        &e->walk[0], &e->walk[1], &e->walk[2], &e->walk[3],
        &e->walk[4], &e->walk[5], &e->walk[6], &e->walk[7],

        // attack
        &e->attack[0], &e->attack[1], &e->attack[2], &e->attack[3],
        &e->attack[4], &e->attack[5], &e->attack[6], &e->attack[7],

        // pain
        &e->pain[0], &e->pain[1], &e->pain[2], &e->pain[3],
        &e->pain[4], &e->pain[5], &e->pain[6], &e->pain[7],

        // single-direction
        &e->death,
        &e->gib
    };

    int count = (int)(sizeof(list) / sizeof(list[0]));

    for (int i = 0; i < count; i++) {
        MetzlerAnimation* a = list[i];
        if (a->name)   free(a->name);
        if (a->frames) free(a->frames);
        a->name        = NULL;
        a->frames      = NULL;
        a->frame_count = 0;
        a->frame_time = 0.0f;

    }

    if (e->atlas.id) {
        glDeleteTextures(1, &e->atlas.id);
        e->atlas.id = 0;
    }
}

void metzler_free_all_enemies(void)
{
    metzler_free_enemy_sprites(&g_imp_sprites);
    // free other enemy types here...
}


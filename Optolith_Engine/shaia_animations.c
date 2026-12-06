
//  shaia_animations.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/*
⚠️ ATLAS SIZE WARNING
Large sprite atlases become inefficient past ~4096×4096.
Example: 3072×6144 = 18.8 MP → ~75 MB VRAM (RGBA8).
Issues:
- Approaches GPU max texture size on older hardware.
- Wastes VRAM if packing is loose.
- Slows loading and increases memory fragmentation.
- Hard to maintain as animations grow.
Recommendation:
Split animations into multiple atlases by category
(common, damage, combat, special, etc.).
Keep each atlas < ~4096×4096 and ~20–30 MB VRAM.
*/

#include "shaia_animations.h"
#include "asset_manager.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ShaiaAnimations g_shaia_anims;
ShaiaAnimations g_skeleton_anims;

// Bank-aware animation lookup
static ShaiaAnimation* find_anim_shaia(ShaiaAnimations* bank, const char* name) {
    // 🧾 atlas_common
    if (strcmp(name, "common_00_idle_stand_A") == 0) return &bank->idle_A;
    if (strcmp(name, "common_00_idle_stand_B") == 0) return &bank->idle_B;
    if (strcmp(name, "common_00_idle_stand_C") == 0) return &bank->idle_C;

    if (strcmp(name, "common_01_crouch_to_idle") == 0) return &bank->crouch_to_idle;
    if (strcmp(name, "common_01_idle_crouch") == 0) return &bank->idle_crouch;
    if (strcmp(name, "common_01_idle_to_crouch") == 0) return &bank->idle_to_crouch;

    if (strcmp(name, "common_03_turn_crouch") == 0) return &bank->turn_crouch;
    if (strcmp(name, "common_03_turn_stand_A") == 0) return &bank->turn_stand_A;
    if (strcmp(name, "common_03_turn_stand_B") == 0) return &bank->turn_stand_B;

    if (strcmp(name, "common_04_back") == 0) return &bank->back;

    if (strcmp(name, "common_11_walk") == 0) return &bank->walk;
    if (strcmp(name, "common_12_run") == 0) return &bank->run;
    if (strcmp(name, "common_13_break") == 0) return &bank->break_anim;

    if (strcmp(name, "common_21_jump") == 0) return &bank->jump;
    if (strcmp(name, "common_21_jump_begin") == 0) return &bank->jump_begin;
    if (strcmp(name, "common_21_jump_down") == 0) return &bank->jump_down;
    if (strcmp(name, "common_21_jump_up") == 0) return &bank->jump_up;

    if (strcmp(name, "common_22_landing") == 0) return &bank->landing;

    if (strcmp(name, "common_31_guard_stand") == 0) return &bank->guard_stand_idle;
    if (strcmp(name, "common_31_guard_stand_hit") == 0) return &bank->guard_stand_hit;

    if (strcmp(name, "common_32_guard_crouch") == 0) return &bank->guard_crouch_idle;
    if (strcmp(name, "common_32_guard_crouch_hit") == 0) return &bank->guard_crouch_hit;

    if (strcmp(name, "common_12_guard_dash") == 0) return &bank->guard_dash;

    // ⭐ alternative XX jump set
    if (strcmp(name, "common_XX_jump") == 0) return &bank->xx_jump;
    if (strcmp(name, "common_XX_jump_down") == 0) return &bank->xx_jump_down;
    if (strcmp(name, "common_XX_jump_up") == 0) return &bank->xx_jump_up;
    if (strcmp(name, "common_XX_landing") == 0) return &bank->xx_landing;

    // 🧾 atlas_damage
    if (strcmp(name, "damage_01_damage_head") == 0) return &bank->damage_head;
    if (strcmp(name, "damage_02_damage_body") == 0) return &bank->damage_body;
    if (strcmp(name, "damage_03_damage_crouch") == 0) return &bank->damage_crouch;

    if (strcmp(name, "damage_11_blow_air") == 0) return &bank->blow_air;
    if (strcmp(name, "damage_11_blow_begin") == 0) return &bank->blow_begin;
    if (strcmp(name, "damage_11_blow_landing_A") == 0) return &bank->blow_landing_A;
    if (strcmp(name, "damage_11_blow_lying_A") == 0) return &bank->blow_lying_A;

    if (strcmp(name, "damage_12_blow_landing_B") == 0) return &bank->blow_landing_B;
    if (strcmp(name, "damage_12_blow_lying_B") == 0) return &bank->blow_lying_B;

    if (strcmp(name, "damage_13_standup") == 0) return &bank->standup;

    if (strcmp(name, "damage_21_stun") == 0) return &bank->stun;
    if (strcmp(name, "damage_22_bind") == 0) return &bank->bind;
    if (strcmp(name, "damage_23_electric") == 0) return &bank->electric;

    if (strcmp(name, "damage_24_blow_burn_begin") == 0) return &bank->blowburn_begin;
    if (strcmp(name, "damage_24_blowburn_air") == 0) return &bank->blowburn_air;

    return NULL;
}

static ShaiaAnimation* find_anim_skeleton(ShaiaAnimations* bank, const char* name) {
    // 🧾 skeleton_common
    if (strcmp(name, "common_01_idle") == 0) return &bank->idle_A;
    if (strcmp(name, "common_03_turn_stand") == 0) return &bank->turn_stand_A;
    if (strcmp(name, "common_11_walk") == 0) return &bank->walk;

    if (strcmp(name, "common_21_jump") == 0) return &bank->jump;
    if (strcmp(name, "common_21_jump_begin") == 0) return &bank->jump_begin;
    if (strcmp(name, "common_21_jump_down") == 0) return &bank->jump_down;
    if (strcmp(name, "common_21_jump_up") == 0) return &bank->jump_up;

    if (strcmp(name, "common_22_landing") == 0) return &bank->landing;

    if (strcmp(name, "attack_01_sword") == 0) return &bank->attack_sword;

    if (strcmp(name, "damage_01_damage_head") == 0) return &bank->damage_head;
    if (strcmp(name, "damage_02_damage_body") == 0) return &bank->damage_body;

    if (strcmp(name, "damage_11_blow_air") == 0) return &bank->blow_air;
    if (strcmp(name, "damage_11_blow_begin") == 0) return &bank->blow_begin;
    if (strcmp(name, "damage_11_blow_landing") == 0) return &bank->blow_landing_A; // choose A or B

    if (strcmp(name, "damage_13_standup") == 0) return &bank->standup;

    if (strcmp(name, "misc_01_enter") == 0) return &bank->misc_enter;

    return NULL;
}

//  FREE ALL ANIMATIONS
void shaia_free_animations(void) {
    // 1) Build a combined list of ALL animations from BOTH banks
    ShaiaAnimation* list[] = {

        // --- Shaia (atlas_common) ---
        &g_shaia_anims.idle_A, &g_shaia_anims.idle_B, &g_shaia_anims.idle_C,
        &g_shaia_anims.idle_crouch, &g_shaia_anims.idle_to_crouch, &g_shaia_anims.crouch_to_idle,
        &g_shaia_anims.turn_crouch, &g_shaia_anims.turn_stand_A, &g_shaia_anims.turn_stand_B,
        &g_shaia_anims.back,
        &g_shaia_anims.walk, &g_shaia_anims.run, &g_shaia_anims.break_anim,
        &g_shaia_anims.jump, &g_shaia_anims.jump_begin, &g_shaia_anims.jump_down,
        &g_shaia_anims.jump_up, &g_shaia_anims.landing,
        &g_shaia_anims.guard_stand_idle, &g_shaia_anims.guard_stand_hit,
        &g_shaia_anims.guard_crouch_idle, &g_shaia_anims.guard_crouch_hit, &g_shaia_anims.guard_dash,
        &g_shaia_anims.xx_jump, &g_shaia_anims.xx_jump_down,
        &g_shaia_anims.xx_jump_up, &g_shaia_anims.xx_landing,

        // --- Shaia (atlas_damage) ---
        &g_shaia_anims.damage_head, &g_shaia_anims.damage_body, &g_shaia_anims.damage_crouch,
        &g_shaia_anims.blow_air, &g_shaia_anims.blow_begin, &g_shaia_anims.blow_landing_A,
        &g_shaia_anims.blow_lying_A, &g_shaia_anims.blow_landing_B, &g_shaia_anims.blow_lying_B,
        &g_shaia_anims.standup, &g_shaia_anims.stun, &g_shaia_anims.bind,
        &g_shaia_anims.electric, &g_shaia_anims.blowburn_begin, &g_shaia_anims.blowburn_air,

        // --- Skeleton (atlas_common only) ---
        &g_skeleton_anims.idle_A, &g_skeleton_anims.idle_B, &g_skeleton_anims.idle_C,
        &g_skeleton_anims.idle_crouch, &g_skeleton_anims.idle_to_crouch, &g_skeleton_anims.crouch_to_idle,
        &g_skeleton_anims.turn_crouch, &g_skeleton_anims.turn_stand_A, &g_skeleton_anims.turn_stand_B,
        &g_skeleton_anims.back,
        &g_skeleton_anims.walk, &g_skeleton_anims.run, &g_skeleton_anims.break_anim,
        &g_skeleton_anims.jump, &g_skeleton_anims.jump_begin, &g_skeleton_anims.jump_down,
        &g_skeleton_anims.jump_up, &g_skeleton_anims.landing,
        &g_skeleton_anims.guard_stand_idle, &g_skeleton_anims.guard_stand_hit,
        &g_skeleton_anims.guard_crouch_idle, &g_skeleton_anims.guard_crouch_hit,
        &g_skeleton_anims.xx_jump, &g_skeleton_anims.xx_jump_down,
        &g_skeleton_anims.xx_jump_up, &g_skeleton_anims.xx_landing,

        // --- Skeleton (damage subset) ---
        &g_skeleton_anims.damage_head, &g_skeleton_anims.damage_body,
        &g_skeleton_anims.blow_air, &g_skeleton_anims.blow_begin,
        &g_skeleton_anims.blow_landing_A, &g_skeleton_anims.blow_lying_A,
        &g_skeleton_anims.standup
    };

    int count = sizeof(list) / sizeof(list[0]);

    //
    // 2) Free all animation names + frames
    //
    for (int i = 0; i < count; i++) {
        ShaiaAnimation* a = list[i];

        if (a->name) {
            free(a->name);
            a->name = NULL;
        }

        if (a->frames) {
            free(a->frames);
            a->frames = NULL;
        }
    }

    //
    // 3) Free all atlas textures
    //
    if (g_shaia_anims.atlas_common.id) {
        glDeleteTextures(1, &g_shaia_anims.atlas_common.id);
        g_shaia_anims.atlas_common.id = 0;
    }
    if (g_shaia_anims.atlas_damage.id) {
        glDeleteTextures(1, &g_shaia_anims.atlas_damage.id);
        g_shaia_anims.atlas_damage.id = 0;
    }

    if (g_skeleton_anims.atlas_common.id) {
        glDeleteTextures(1, &g_skeleton_anims.atlas_common.id);
        g_skeleton_anims.atlas_common.id = 0;
    }
}


static bool load_atlas(
    const char* png,
    const char* txt,
    ShaiaAnimations* bank,
    GLTexture* out_tex,
    ShaiaAnimation* (*find_fn)(ShaiaAnimations*, const char*))
{
    // Strip "Assets/" prefix if present
    if (strncmp(png, "Assets/", 7) == 0) png += 7;
    if (strncmp(txt, "Assets/", 7) == 0) txt += 7;

    //
    // 1) Load PNG from asset pack
    //
    *out_tex = asset_load_texture(png);
    if (!out_tex->id) {
        SDL_Log("❌ Failed to load atlas texture: %s", png);
        return false;
    }

    GLTexture atlas = *out_tex;

    //
    // 2) Load TXT metadata from asset pack
    //
    uint32_t txt_size = 0;
    uint8_t* txt_data = asset_load_raw(txt, &txt_size);
    if (!txt_data) {
        SDL_Log("❌ Failed to load atlas metadata: %s", txt);
        return false;
    }

    // Ensure null-terminated text buffer
    char* text = malloc(txt_size + 1);
    memcpy(text, txt_data, txt_size);
    text[txt_size] = '\0';
    free(txt_data);

    //
    // 3) Parse metadata
    //
    int sprite_size = 0, padding = 0, rows = 0, cols = 0;

    char* cursor = text;
    sscanf(cursor, "sprite_size %d", &sprite_size);
    cursor = strchr(cursor, '\n') + 1;

    sscanf(cursor, "padding %d", &padding);
    cursor = strchr(cursor, '\n') + 1;

    sscanf(cursor, "rows %d", &rows);
    cursor = strchr(cursor, '\n') + 1;

    sscanf(cursor, "cols %d", &cols);
    cursor = strchr(cursor, '\n') + 1;

    //
    // 4) Parse animation entries
    //
    char anim_name[256];
    int row = 0, frame_count = 0;

    while (sscanf(cursor, "%255s %d %d", anim_name, &row, &frame_count) == 3)
    {
        ShaiaAnimation* a = find_fn(bank, anim_name);
        if (!a) {
            SDL_Log("Unknown animation '%s' in %s", anim_name, txt);
        } else {
            // Free previous name if any (fixes memory leak)
            if (a->name) free(a->name);

            a->name = strdup(anim_name);
            a->frame_time = 0.08f;

            // ⭐ Idle guard animations must NOT loop
            if (a == &g_shaia_anims.guard_stand_idle ||
                a == &g_shaia_anims.guard_crouch_idle)
            {
                a->frame_count = 1;
            }
            else {
                a->frame_count = frame_count;
            }

            int used_frames = a->frame_count;
            a->frames = malloc(sizeof(ShaiaFrame) * used_frames);

            for (int i = 0; i < used_frames; i++) {
                ShaiaFrame* fr = &a->frames[i];
                fr->tex = atlas;
                fr->width = sprite_size;
                fr->height = sprite_size;

                int px = i * sprite_size;
                int py = row * sprite_size;

                float atlas_w = cols * sprite_size;
                float atlas_h = rows * sprite_size;

                fr->u0 = px / atlas_w;
                fr->v0 = py / atlas_h;
                fr->u1 = (px + sprite_size) / atlas_w;
                fr->v1 = (py + sprite_size) / atlas_h;
            }
        }

        // Move cursor to next line
        char* next = strchr(cursor, '\n');
        if (!next) break;
        cursor = next + 1;
    }

    free(text);
    return true;
}

bool shaia_load_animations(void) {

    memset(&g_shaia_anims, 0, sizeof(g_shaia_anims));
    memset(&g_skeleton_anims, 0, sizeof(g_skeleton_anims));

    // Shaia: Common
    if (!load_atlas("Assets/Atlas_Shaia_Common.png",
        "Assets/Atlas_Shaia_Common.txt",
        &g_shaia_anims,
        &g_shaia_anims.atlas_common,
        find_anim_shaia))
    {
        return false;
    }

    // Shaia: Damage
    if (!load_atlas("Assets/Atlas_Shaia_Damage.png",
        "Assets/Atlas_Shaia_Damage.txt",
        &g_shaia_anims,
        &g_shaia_anims.atlas_damage,
        find_anim_shaia))
    {
        return false;
    }

    // Skeleton: Common
    if (!load_atlas("Assets/Atlas_Shaia_Skeleton.png",
        "Assets/Atlas_Shaia_Skeleton.txt",
        &g_skeleton_anims,
        &g_skeleton_anims.atlas_common,
        find_anim_skeleton))
    {
        return false;
    }

    // 🔧 TUNE SKELETON SPEEDS
    g_skeleton_anims.walk.frame_time         *= 2.0f;   // slower walk
    g_skeleton_anims.attack_sword.frame_time *= 1.0f;   // normal attack
    g_skeleton_anims.standup.frame_time      *= 0.5f;   // faster death

    return true;
}

//  Batch helper
void batch_set_texture_gl(SpriteBatchGL* batch, GLuint tex_id) {
    batch->texture.id = tex_id;
}




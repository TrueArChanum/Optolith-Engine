
//  gold_system.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "gold_system.h"
#include "OpenGL_context.h"
#include "SDL_colors.h"
#include "camera.h"
#include "frame_time.h"
#include "types.h"
#include "game_state.h"
#include "OpenGL_sprite_batch.h"

static GoldDrop goldDrops[MAX_GOLD_DROPS];
static int numGoldDrops = 0;

static FloatingText floatingTexts[MAX_FLOATING_TEXTS];
static int numFloatingTexts = 0;

static AnimatedSprite goldSprites[3]; // 0: coin, 1: pile, 2: chest

static bool gold_initialized = false;
// TODO move this to initialisation.c!
void init_gold_resources(void) {
    if (gold_initialized)
        return;
    gold_initialized = true;

    goldSprites[0].sheet = create_atlas_sprite_gl(169);
    goldSprites[1].sheet = create_atlas_sprite_gl(170);
    goldSprites[2].sheet = create_atlas_sprite_gl(171);

    for (int i = 0; i < 3; ++i) {
        goldSprites[i].frameCount = GOLD_SPRITE_FRAMES;
        goldSprites[i].frameDelay = 90 + i * 30;
        goldSprites[i].frameIndex = 0;
        goldSprites[i].timer = g_frame_time.ticks;
    }
}

void spawn_gold_drop_at(int tile_x, int tile_y, int amount) {
    if (numGoldDrops >= MAX_GOLD_DROPS || amount <= 0) return;

    uint8_t spriteType = (amount <= 100) ? 0 :
    (amount <= 1000) ? 1 : 2;

    goldDrops[numGoldDrops++] = (GoldDrop){
        .tileX = tile_x,
        .tileY = tile_y,
        .amount = amount,
        .collected = false,
        .spriteType = spriteType
    };
}

bool check_gold_pickup_for_unit(GameState* state, Kaempfer* k) {
    if (!k || !k->active || k->istTot) return false;

    int unit_tx = k->position.x / TILE_SIZE;
    int unit_ty = k->position.y / TILE_SIZE;

    for (int i = 0; i < numGoldDrops; i++) {
        GoldDrop* drop = &goldDrops[i];
        if (drop->collected) continue;

        if (drop->tileX == unit_tx && drop->tileY == unit_ty) {
            drop->collected = true;

            printf("💰 Pickup: %s (id=%d, ptr=%p) had %d gold, picked up %d\n", k->name, k->id, (void*)k, k->gold, drop->amount);
            k->gold += drop->amount;

            char msg[32];
            snprintf(msg, sizeof(msg), "+%d Gold", drop->amount);
            spawn_floating_text(k->position.x, k->position.y - TILE_SIZE, msg);

            play_sound_near_player(state, k->position.x, k->position.y, "coin");
            return true;
        }
    }

    return false;
}

void update_gold_pickups(GameState* state) {
    // Player
    check_gold_pickup_for_unit(state, state->player);

    // Enemies
    for (int i = 0; i < state->enemy_count; i++) {
        Kaempfer* e = &state->enemies[i];
        check_gold_pickup_for_unit(state, e);
    }

    // Vendors
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (npc->active && npc->type == INTERACTABLE_VENDOR) {
            check_gold_pickup_for_unit(state, &npc->npc);
        }
    }

    // Bosses
    for (int i = 0; i < state->boss_count; i++) {
        BossUnit* b = &state->bosses[i];
        if (b->active && b->kaempfer_ptr) {
            check_gold_pickup_for_unit(state, b->kaempfer_ptr);
        }
    }
}

void spawn_floating_text(int x, int y, const char* msg) {   //TODO BUG? might need a fix similar to KindomGameState.c
    SDL_Color goldColor = COLOR_GOLD; // 🟡 Golden glow
    spawn_colored_floating_text(x, y, msg, goldColor);
}

void spawn_colored_floating_text(int x, int y, const char* msg, SDL_Color color) {
    if (numFloatingTexts >= MAX_FLOATING_TEXTS) return;

    FloatingText* ft = &floatingTexts[numFloatingTexts++];
    strncpy(ft->text, msg, sizeof(ft->text));
    ft->x = x;
    ft->y = y;
    ft->frameCount = 60;
    ft->color = color;
}

void draw_gold_drops_gl(void) {
    for (int i = 0; i < numGoldDrops; i++) {
        GoldDrop* drop = &goldDrops[i];
        if (drop->collected) continue;

        AnimatedSprite* sprite = &goldSprites[drop->spriteType];

        int bob_offset = (int)(sinf(g_frame_time.ticks * 0.005f) * 2.0f);

        float world_x = drop->tileX * TILE_SIZE;
        float world_y = drop->tileY * TILE_SIZE + bob_offset;

        int padding = 1;
        int unit_x = sprite->sheet->atlas_col * (TILE_SIZE * 6 + padding);
        int unit_y = sprite->sheet->atlas_row * (TILE_SIZE + padding);

        float u0 = (unit_x + sprite->frameIndex * TILE_SIZE) / (float)atlas_units_width;
        float v0 = unit_y / (float)atlas_units_height;
        float u1 = (unit_x + (sprite->frameIndex + 1) * TILE_SIZE) / (float)atlas_units_width;
        float v1 = (unit_y + TILE_SIZE) / (float)atlas_units_height;

        batch_add_quad_gl(&units_batch_gl,
                          world_x, world_y,
                          TILE_SIZE, TILE_SIZE,
                          u0, v0, u1, v1,
                          COLOR_WHITE);
    }
}

void draw_floating_texts_gl(void) {
    for (int i = 0; i < numFloatingTexts; i++) {
        FloatingText* ft = &floatingTexts[i];
        if (ft->frameCount <= 0) continue;

        float t = (float)(60 - ft->frameCount) / 60.0f;
        int offsetY = (int)(-20 * t * (1 - t));

        SDL_Color faded = (SDL_Color){
            ft->color.r,
            ft->color.g,
            ft->color.b,
            (Uint8)(ft->color.a * (1 - t))
        };

        float cam_x = camera_get_x();
        float cam_y = camera_get_y();

        int screen_x = ft->x + cam_x;
        int screen_y = ft->y + offsetY + cam_y;

        draw_text_gl(ft->text, screen_x, screen_y, faded);


        ft->frameCount--;
    }
}

void update_gold_animations(void) {
    Uint32 now = g_frame_time.ticks;
    for (int i = 0; i < 3; i++) {
        AnimatedSprite* s = &goldSprites[i];
        if (now - s->timer >= s->frameDelay) {
            s->frameIndex = (s->frameIndex + 1) % s->frameCount;
            s->timer = now;
        }
    }
}

void free_gold_resources(void) {
    for (int i = 0; i < 3; ++i) {
        if (goldSprites[i].sheet) {
            free_sprite_sheet_gl(&goldSprites[i].sheet);
            goldSprites[i].sheet = NULL;
        }
    }
    gold_initialized = false;
}

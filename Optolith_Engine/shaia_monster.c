
//  shaia_monster.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shaia_monster.h"
#include "shaia_ai.h"
#include "shaia_animations.h"   // for g_shaia_anims

// NOTE: used in: shaia_build_tilemap_for_stage()

Entity* spawn_shaia_clone(ShaiaGame* game, float x, float y) {

    if (game->entity_count >= MAX_ENTITIES) {
        printf("WARNING: MAX_ENTITIES reached (%d). Clone not spawned!\n",
               MAX_ENTITIES);
        return NULL;
    }

    Entity* e = &game->entities[game->entity_count++];

    *e = (Entity){0}; // zero-init

    e->type = ENTITY_CLONE;
    e->name = "Shadow Clone";

    // BASIC POSITION / SIZE
    e->position.x = x;
    e->position.y = y;
    e->position.width  = SHAIA_COLLISION_WIDTH;
    e->position.height = SHAIA_COLLISION_HEIGHT;
    // COLLITION BOX
    e->base_collision_width  = e->position.width;
    e->base_collision_height = e->position.height;

    // HURTBOXES
    float w = SHAIA_COLLISION_WIDTH  - 16;
    float h = SHAIA_COLLISION_HEIGHT - 16;

    float upper_h = h * 0.50f;
    float lower_h = h - upper_h;

    e->base_hurtbox_upper_rel = (Rect){ 8, 8,         w, upper_h };
    e->base_hurtbox_lower_rel = (Rect){ 8, 8+upper_h, w, lower_h };

    e->hurtbox_upper_rel = e->base_hurtbox_upper_rel;
    e->hurtbox_lower_rel = e->base_hurtbox_lower_rel;

    // HITBOX
    e->hitbox_rel = (Rect){0, 0, 0, 0};

    // STATE
    e->state      = STATE_IDLE_SHAIA;

    e->death_fall_started  = false;

    e->is_player  = false;

    e->facing_right = false;
    e->grounded     = false;
    e->was_grounded = false;

    e->vx = 0.0f;
    e->vy = 0.0f;

    e->coyote_timer = 0.0f;

    // ANIMATION
    e->anims = &g_shaia_anims;
    e->current_anim = &e->anims->idle_A;

    e->anim_timer   = 0.0f;
    e->anim_frame   = 0;

    // ATTACK
    e->current_attack = NULL;

    // AI
    e->ai_update = ai_shadow_clone;
    e->ai_attack_cooldown = 0.0f;

    // COMBAT STATS
    shaia_init_combat_stats(e,
                            /*strength*/     2,
                            /*speed*/        2,
                            /*weaponSkill*/  3,
                            /*constitution*/ 7,
                            DT_BLUNT,
                            7); // Sword

    shaia_equip_armor(e, 3); // Manica

    rng_seed(&e->rng, (uint32_t)(uintptr_t)e); // enemy-specific seed

    return e;
}

Entity* spawn_skeleton(ShaiaGame* game, float x, float y) {

    if (game->entity_count >= MAX_ENTITIES) {
        printf("WARNING: MAX_ENTITIES reached (%d). Skeleton not spawned!\n",
               MAX_ENTITIES);
        return NULL;
    }

    Entity* e = &game->entities[game->entity_count++];

    *e = (Entity){0};

    e->type = ENTITY_SKELETON;
    e->name = "Skeleton";

    // BASIC POSITION / SIZE
    e->position.x = x;
    e->position.y = y;
    e->position.width  = SHAIA_COLLISION_WIDTH;
    e->position.height = SHAIA_COLLISION_HEIGHT;

    e->base_collision_width  = e->position.width;
    e->base_collision_height = e->position.height;

    // HURTBOXES
    float w = SHAIA_COLLISION_WIDTH  - 16;
    float h = SHAIA_COLLISION_HEIGHT - 16;
    float upper_h = h * 0.50f;
    float lower_h = h - upper_h;

    e->base_hurtbox_upper_rel = (Rect){ 8, 8,         w, upper_h };
    e->base_hurtbox_lower_rel = (Rect){ 8, 8+upper_h, w, lower_h };

    e->hurtbox_upper_rel = e->base_hurtbox_upper_rel;
    e->hurtbox_lower_rel = e->base_hurtbox_lower_rel;

    // HITBOX
    e->hitbox_rel = (Rect){0, 0, 0, 0};

    // STATE
    e->state = STATE_IDLE_SHAIA;
    e->is_player = false;
    e->facing_right = false;

    // ANIMATION
    e->anims = &g_skeleton_anims;
    e->current_anim = &e->anims->idle_A;

    e->ai_update = ai_skeleton;

    e->ai_attack_cooldown = 0.0f;

    // COMBAT STATS (Skeleton)
    shaia_init_combat_stats(e,
                            /*strength*/     3,
                            /*speed*/        1,
                            /*weaponSkill*/  1,
                            /*constitution*/ 6,
                            DT_BLUNT,
                            3);        // using Spear, 'cause it does poke with the Sword

    // ARMOUR: Skeleton bones
    shaia_equip_armor(e, 8);

    rng_seed(&e->rng, (uint32_t)(uintptr_t)e);

    return e;
}



//  shaia_game.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

// Ruin Runners : Shaia
// A 2D platformer game inspired by "Golden Axe: The Revenge of Death Adder" (visually only, Fake 3D), "Super Metroid" (gameplay wise) and "Super Street Fighter II" (in Terms of HIT-&HURTBOXES).

// NOTE: we dont have animation frames for e.g. LEFT AND RIGHT with "right-handed Sword"; so we just mirror it, whateva.

// TODO BUG electron only; triggering the DEATH by VOID fall breaks main_game resolution (as ESC is not pressed in this case...)
// TODO BUG electron only?; the INITAL starting postion of Shaia (when i start the game the first time) seems wrong? (she is standing at the bottom of the screen?)
/*🎯 Why Electron/WASM makes Shaia “fall” on spawn

In your native build:
The physics loop starts with a stable delta time
The tilemap collision resolves immediately
Shaia snaps to the floor on the first frame

In your Electron/WASM build:
The first few frames often have huge dt spikes (20–40 ms)
The physics loop runs before the tilemap is fully cached
The collision system may not detect the floor on frame 1
Shaia “falls” a bit until the next frame corrects her position
*/

#include "shaia_game.h"
#include "SDL.h"
#include "asset_manager.h"
#include "frame_time.h"
#include "shaia_HUD.h"
#include "shaia_map.h"
#include "shaia_monster.h"
#include "shaia_slopes.h"
#include "shaia_tile_renderer.h"
#include "shaia_attacks.h"
#include "shaia_attack_data.h"
#include <assert.h>

#define SOUND_RADIUS_TILES 16
#define SOUND_RADIUS_PX (SOUND_RADIUS_TILES * TILE_SIZE)

// 8‑bit clamp
static inline int clamp_pan(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return v;
}

static int play_sound_near_player_with_base_volume(
    ShaiaGame* game,
    float x, float y,
    const char* name,
    float base_volume_scale   // 0.0 → silent, 1.0 → full volume
)
{
    if (!game || !name || game->player_count <= 0)
        return -1;

    Entity* player = game->players[0];
    if (!player)
        return -1;

    float px = player->position.x + player->position.width  * 0.5f;
    float py = player->position.y + player->position.height * 0.5f;

    float dx = fabsf(px - x);
    float dy = fabsf(py - y);
    float dist = dx + dy;

    if (dist > SOUND_RADIUS_PX)
        return -1;

    float dist_tiles = dist / TILE_SIZE;
    float percent = 30.0f + ((SOUND_RADIUS_TILES - dist_tiles) * 10.0f);
    if (percent > 100.0f) percent = 100.0f;
    if (percent < 0.0f)   percent = 0.0f;

    // ⭐ Combine distance falloff with your base volume
    float final_percent = percent * base_volume_scale;
    int volume = (int)((MIX_MAX_VOLUME * final_percent) / 100.0f);

    float pan_norm = (x - px) / (SOUND_RADIUS_PX);
    if (pan_norm < -1.0f) pan_norm = -1.0f;
    if (pan_norm >  1.0f) pan_norm =  1.0f;

    int right = (int)(128 + pan_norm * 128);
    int left  = 256 - right;

    left  = clamp_pan(left);
    right = clamp_pan(right);

    return play_sound_with_volume_and_pan(name, volume, (Uint8)left, (Uint8)right);
}

const char* get_entity_name(const Entity* e) {
    if (!e) return "Unknown";

    if (e->name)
        return e->name;

    switch (e->type) {
        case ENTITY_PLAYER:   return "Shaia";
        case ENTITY_CLONE:    return "Shadow Clone";
        case ENTITY_SKELETON: return "Skeleton";
        default:              return "Enemy";
    }
}

static void reset_afterimage_history(Entity* p) {
    for (int i = 0; i < AFTERIMAGE_HISTORY; i++) {
        p->history_x[i] = p->position.x;
        p->history_y[i] = p->position.y;
    }
    p->history_index = 0;
}

// TODO create proper Atlas;
static void load_portcullis_textures(ShaiaGame* game) {

    const char* files[PORTCULLIS_FRAME_COUNT] = {
        "Assets/background/sprites_dungeon/fence_front01.png",
        "Assets/background/sprites_dungeon/fence_front02.png",
        "Assets/background/sprites_dungeon/fence_front03.png",
        "Assets/background/sprites_dungeon/fence_front04.png",
        "Assets/background/sprites_dungeon/fence_front05.png",
        "Assets/background/sprites_dungeon/fence_front06.png",
        "Assets/background/sprites_dungeon/fence_front07.png",
        "Assets/background/sprites_dungeon/fence_front08.png",
        "Assets/background/sprites_dungeon/fence_front09.png",
        "Assets/background/sprites_dungeon/fence_front10.png",
    };

    for (int i = 0; i < PORTCULLIS_FRAME_COUNT; ++i) {

        // Delete old texture if present
        if (game->portcullis_frames[i].id) {
            glDeleteTextures(1, &game->portcullis_frames[i].id);
        }

        // Strip "Assets/" prefix automatically
        const char* path = files[i];
        if (strncmp(path, "Assets/", 7) == 0)
            path += 7;

        // Load from asset pack
        game->portcullis_frames[i] = asset_load_texture(path);
    }
}

static void load_stage_backgrounds(ShaiaGame* game, int stage) {
    char path_left[256];
    char path_center[256];
    char path_right[256];

    bool is_forest =
    (stage == FOREST_STAGE_000) ||
    (stage == FOREST_STAGE_001);

    if (is_forest) {
        int forest_index = stage - FOREST_STAGE_000;

        snprintf(path_left,   sizeof(path_left),
                 "Assets/background/sprites_dungeon/%03d_forest_left.png",   forest_index);
        snprintf(path_center, sizeof(path_center),
                 "Assets/background/sprites_dungeon/%03d_forest_center.png", forest_index);
        snprintf(path_right,  sizeof(path_right),
                 "Assets/background/sprites_dungeon/%03d_forest_right.png",  forest_index);
    } else {
        snprintf(path_left,   sizeof(path_left),
                 "Assets/background/sprites_dungeon/%03d_dungeon_left.png",   stage);
        snprintf(path_center, sizeof(path_center),
                 "Assets/background/sprites_dungeon/%03d_dungeon_center.png", stage);
        snprintf(path_right,  sizeof(path_right),
                 "Assets/background/sprites_dungeon/%03d_dungeon_right.png",  stage);
    }

    // Delete old textures
    if (game->bg_left.id)   glDeleteTextures(1, &game->bg_left.id);
    if (game->bg_center.id) glDeleteTextures(1, &game->bg_center.id);
    if (game->bg_right.id)  glDeleteTextures(1, &game->bg_right.id);

    // Strip prefix + load from asset pack
    const char* left   = (strncmp(path_left,   "Assets/", 7) == 0) ? path_left   + 7 : path_left;
    const char* center = (strncmp(path_center, "Assets/", 7) == 0) ? path_center + 7 : path_center;
    const char* right  = (strncmp(path_right,  "Assets/", 7) == 0) ? path_right  + 7 : path_right;

    game->bg_left   = asset_load_texture(left);
    game->bg_center = asset_load_texture(center);
    game->bg_right  = asset_load_texture(right);
}

static void shaia_build_tilemap_for_stage(ShaiaGame* game) {

    const ShaiaMapData* map = shaia_load_stage(game->current_stage);
    if (!map) {
        printf("ERROR: shaia_load_stage returned NULL for stage %d\n", game->current_stage);

        if (game->tilemap.tiles) {
            free(game->tilemap.tiles);
            game->tilemap.tiles = NULL;
        }

        game->tilemap.width  = 0;
        game->tilemap.height = 0;
        shaia_tiles_set_map(&game->tilemap);
        return;
    }

    game->tilemap.width  = map->width;
    game->tilemap.height = map->height;

    int count = map->width * map->height;

    if (game->tilemap.tiles) {
        free(game->tilemap.tiles);
        game->tilemap.tiles = NULL;
    }

    game->tilemap.tiles = malloc(sizeof(ShaiaTile) * count);
    if (!game->tilemap.tiles) {
        printf("ERROR: malloc failed for tilemap\n");
        game->tilemap.width  = 0;
        game->tilemap.height = 0;
        shaia_tiles_set_map(&game->tilemap);
        return;
    }

    // monster spawn
    for (int i = 0; i < count; ++i) {

        ShaiaTileType raw = map->tiles[i];

        int tx = i % map->width;
        int ty = i / map->width;

        if (raw == TILE_MONSTER_SKELETON) {

            float px = tx * TILE_SIZE;
            float py = ty * TILE_SIZE - (SHAIA_COLLISION_HEIGHT - TILE_SIZE);

            spawn_skeleton(game, px, py);

            game->tilemap.tiles[i].type  = TILE_EMPTY;
            game->tilemap.tiles[i].state = 0;
            game->tilemap.tiles[i].timer = 0.0f;
        }

        else if (raw == TILE_MONSTER_SHAIA_CLONE) {

            // place clone so her FEET rest on this tile
            float px = tx * TILE_SIZE;
            float py = ty * TILE_SIZE - (SHAIA_COLLISION_HEIGHT - TILE_SIZE);

            spawn_shaia_clone(game, px, py);

            game->tilemap.tiles[i].type  = TILE_EMPTY;
            game->tilemap.tiles[i].state = 0;
            game->tilemap.tiles[i].timer = 0.0f;
        }
        else {
            game->tilemap.tiles[i].type  = raw;
            game->tilemap.tiles[i].state = 0;
            game->tilemap.tiles[i].timer = 0.0f;
        }
    }

    shaia_tiles_set_map(&game->tilemap);
}

void shaia_init_combat_stats(Entity* e,
                             uint8_t strength,
                             uint8_t speed,
                             uint8_t weaponSkill,
                             uint8_t constitution,
                             ShaiaDamageType dmgType,
                             int weapon_index) {

    (void)dmgType;

    e->strength     = strength;
    e->speed        = speed;
    e->weaponSkill  = weaponSkill;
    e->constitution = constitution;
    e->baseDefense  = 0;

    for (int i = 0; i < Z_COUNT; ++i) {
        e->zoneCondition[i] = C_UNINJURED;
        e->zoneEffect[i]    = E_OK_SHAIA;
    }

    e->active          = true;
    e->regenerationTimer = 0;
    e->unconscious     = false;
    e->dead            = false;
    e->lastAttacker    = NULL;
    // MULTI-HIT SYSTEM
    e->attack_instance_id = 0;
    e->attack_hit_count   = 0;
    e->last_hit_attacker  = NULL;
    e->last_hit_attack_id = -1;   // use -1 so first attack instance (0) is valid
    // RESISTANCE
    e->plasmaResistance = 0;
    // HUD
    e->enemy_hud_timer = 0.0f;
    e->show_enemy_hud = false;

    e->death_freeze_timer = 0.0f;

    e->face_stun_triggered = false;
    e->hitstun_timer = 0.0f;

    // RNG; player: deterministic, enemies: pointer-based or world_rng
    rng_seed(&e->rng, 1234);

    // Weapon + damage type
    e->selectedWeapon = weapons[weapon_index];
    e->currentWeaponPtr = &e->selectedWeapon;
    e->owns_weapon = true;

    // Weapon decides the real damage type (not the fallback)
    e->damageType = e->selectedWeapon.type;

    // Armor
    e->armorCount = 0;
    for (int i = 0; i < MAX_ARMORS; ++i) {
        e->armor_ptr[i]  = NULL;
        e->owns_armor[i] = false;
    }
}

static void init_player_entity(Entity* player) {
// Shaia Sprites are 256x256; but her size is only ~128x128; centred, flush to bottom
    // BASIC COLLISION SIZE
    player->position.width  = SHAIA_COLLISION_WIDTH;   // 60
    player->position.height = SHAIA_COLLISION_HEIGHT;  // 95
    // COLLITION BOX
    player->base_collision_width  = player->position.width;
    player->base_collision_height = player->position.height;

    player->type = ENTITY_PLAYER;
    player->name = "Shaia";

        // HURTBOX
        float w = SHAIA_COLLISION_WIDTH  - 16;   //  44
        float h = SHAIA_COLLISION_HEIGHT - 0;    // 125

        float upper_h = h * 0.50f;               // 62.5
        float lower_h = h - upper_h;             // 62.5

        player->base_hurtbox_upper_rel = (Rect){
            8, -2,
            w, upper_h
        };

        player->base_hurtbox_lower_rel = (Rect){
            8, -2 + upper_h,
            w, lower_h
        };

        player->hurtbox_upper_rel = player->base_hurtbox_upper_rel;
        player->hurtbox_lower_rel = player->base_hurtbox_lower_rel;

        // HITBOX
        player->hitbox_rel  = (Rect){0, 0, 0, 0};

        // COLLISION
        player->ignore_entity_collision = false;
        player->invulnerable            = false;
        player->invuln_timer            = 0.0f;

        // STATE / FLAGS
        player->state        = STATE_IDLE_SHAIA;

        player->death_fall_started      = false;

        player->facing_right = true;
        player->is_player    = true;

        player->grounded      = false;
        player->was_grounded  = false;
        player->vx            = 0.0f;
        player->vy            = 0.0f;

        player->coyote_timer  = 0.0f;
        player->hitstop_timer = 0.0f;

        //   ANIMATION
        player->anim_timer = 0.0f;
        player->anim_frame = 0;
        player->idle_variant = 0;
        player->run_time     = 0.0f;
        player->guard_hit_timer = 0.0f;
        player->footstep_timer  = 0.0f;

        // JUMP SYSTEM
        player->jump_style      = JUMPSTYLE_NONE;
        player->can_double_jump = false;
        player->jumps_used      = 0;
        player->just_jumped     = false;
        player->launch_timer    = 0.0f;
        player->jump_buffer     = 0.0f;
        player->jump_buffer_timer = 0.0f;
        player->wall_touch_left   = false;
        player->wall_touch_right  = false;
        player->wall_jump_timer   = 0.0f;
        player->did_wall_jump     = false;

        player->jump_begin_timer = 0.0f;
        player->landing_timer    = 0.0f;

        // SPEEDBOOSTER / SHINESPARK
        player->afterimage_count       = 0;
        player->shine_afterimage_timer = 0.0f;
        player->shine_anim_phase       = 0.0f;
        player->shine_charged          = false;
        player->shine_active           = false;
        player->shine_timer            = 0;
        player->shine_speed            = 0.0f;
        player->shine_dir_x            = 0.0f;
        player->shine_dir_y            = 0;
        player->speed_booster_active   = false;
        player->shine_charge_timer     = 0.0f;
        player->shine_ready            = false;
        player->speed_booster_charging = false;
        player->speed_booster_timer    = 0.0f;
        player->shine_recently_crashed = 0.0f;

        player->speedbooster_sound_timer = 0.0f;
        player->shinespark_sound_timer   = 0.0f;

        player->facing_changed = false;
        player->shine_grace_timer   = 0.0f;
        player->shine_charged_triggered = false;

        reset_afterimage_history(player);

        //GUARD DASH
        player->dash_last_tap_time_left  = 0.0f;
        player->dash_last_tap_time_right = 0.0f;
        player->dash_timer               = 0.0f;

        // DAMAGE SEQUENCE
        player->debug_sequence_count  = 0;
        player->debug_sequence_index  = 0;
        player->debug_sequence_active = false;
        for (int k = 0; k < 8; k++)
            player->debug_sequence[k] = NULL;

    // Attack system
    player->current_attack     = NULL;
    player->damage_anim        = NULL;
    player->attack_frame       = 0;
    player->attack_frame_timer = 0.0f;

    player->anim_finished       = false;
    player->hitstun_light_timer = 0;

    player->anim_timer   = 0.0f;
    player->anim_frame   = 0;

    // FALL / DEATH TIMERS
    player->fall_timer  = 0.0f;
    player->death_timer = 0.0f;

    // COMBAT STATS
    shaia_init_combat_stats(player,
                            2, // strength
                            6, // speed
                            6, // weaponSkill
                            5, // constitution
                            DT_BLUNT, // default fist bash, if no weapon
                            7); // Sword index

    rng_seed(&player->rng, 12345);

    shaia_equip_armor(player, 3); // Manica; Shaia's 'starting armour'

}

void init_game(ShaiaGame* game) {

    game->running                   = true;
    game->current_stage             = 1;   // INITIAL STAGE
    game->door_cooldown             = 0.0f;
    game->door_lock_active          = false;
    game->portcullis_warp_cooldown  = 0.0f;

    // Reset entity lists
    game->entity_count = 0;
    game->player_count = 0;

    load_stage_backgrounds(game, game->current_stage);

    // CREATE PLAYER FIRST (always entity[0])
    Entity* player = &game->entities[0];
    game->entity_count = 1;
    game->player_count = 1;
    game->players[0]   = player;

    init_player_entity(player);

    // ANIMATION SET
    shaia_load_animations();
    //player->current_anim = &g_shaia_anims.idle_A;
    player->anims = &g_shaia_anims;
    player->current_anim = &player->anims->idle_A;

    //Portrait/HUD
    shaia_load_portraits();

    // BUILD TILEMAP (spawns monsters AFTER player)
    shaia_build_tilemap_for_stage(game);

    // NEW SLOPES
    init_slope_right_variants();

    // ⭐ set the correct spawn using the map
    const ShaiaMapData* map = shaia_load_stage(game->current_stage);

    if (map) {
        float spawn_x_px = map->spawn_left_tx * TILE_SIZE;
        float spawn_y_px = (map->spawn_left_ty + 1) * TILE_SIZE - player->position.height;

        player->position.x = spawn_x_px;
        player->position.y = spawn_y_px;
    } else {
        // fallback
        player->position.x = 128.0f;
        player->position.y = 128.0f;
    }

    // PORTCULLIS INIT
    game->portcullis_sound_timer = 0.0f;
    game->portcullis_progress    = 0.0f;
    game->portcullis_active      = false;

    for (int i = 0; i < PORTCULLIS_FRAME_COUNT; ++i)
        game->portcullis_frames[i].id = 0;

    load_portcullis_textures(game);

    // CAMERA INIT
    game->camera.x = player->position.x
    + player->position.width * 0.5f
    - WINDOW_WIDTH * 0.5f;

    if (game->camera.x < 0) game->camera.x = 0;

    float max_cam_x = game->tilemap.width * TILE_SIZE - WINDOW_WIDTH;
    if (game->camera.x > max_cam_x) game->camera.x = max_cam_x;

    game->camera.y        = 0.0f;
    game->camera.target_x = 0.0f;
    game->camera.target_y = 0.0f;

    game->jump_was_down = false;
}

Rect get_world_rect(Rect pos, Rect rel) {
    return (Rect){pos.x + rel.x, pos.y + rel.y, rel.width, rel.height};
}

ShaiaTile* get_tile_shaia(ShaiaTileMap* map, int tx, int ty) {
    if (!map || !map->tiles)
        return NULL;

    if (tx < 0 || ty < 0 || tx >= map->width || ty >= map->height)
        return NULL;

    return &map->tiles[ty * map->width + tx];
}

static bool rect_intersect(Rect a, Rect b) {
    return !(a.x + a.width  <= b.x ||
    a.x            >= b.x + b.width ||
    a.y + a.height <= b.y ||
    a.y            >= b.y + b.height);
}

static void update_animation(Entity* e, float dt) {
    if (!e->current_anim) return;
    if (!e->anims) return;

    ShaiaAnimation* anim = e->current_anim;
    if (anim->frame_count <= 0) return;

    e->anim_timer += dt;
    e->anim_finished = false;

    // 🛡️ Safety: ensure we never carry over an invalid frame index
    if (e->anim_frame >= anim->frame_count) {
        assert(!"update_animation: anim_frame out of range!");
        e->anim_frame = 0;
        e->anim_timer = 0.0f;
    }

    // 🪦 DEATH HANDLING (unchanged)
    if (e->state == STATE_DEATH) {

        if (e->type == ENTITY_SKELETON) {
            ShaiaAnimation* standup = &e->anims->standup;

            if (e->current_anim != standup) {
                e->current_anim = standup;
                e->anim_frame = standup->frame_count > 0 ? standup->frame_count - 1 : 0;
                e->anim_timer = 0.0f;
            }

            if (e->anim_timer >= standup->frame_time * SHAIA_DEATH_FALL_SPEED) {
                e->anim_timer -= standup->frame_time * SHAIA_DEATH_FALL_SPEED;

                if (e->anim_frame > 0) {
                    e->anim_frame--;
                } else {
                    e->anim_frame = 0;
                }
            }

            return;
        }

        // SHAIA DEATH (unchanged)
        ShaiaAnimation* standup      = &e->anims->standup;
        ShaiaAnimation* blow_lying_B = &e->anims->blow_lying_B;

        if (e->current_anim == standup) {
            if (e->anim_timer >= standup->frame_time * SHAIA_DEATH_FALL_SPEED) {
                e->anim_timer -= standup->frame_time * SHAIA_DEATH_FALL_SPEED;

                if (e->anim_frame > 0) {
                    e->anim_frame--;
                } else if (blow_lying_B->frame_count > 0) {
                    e->current_anim = blow_lying_B;
                    e->anim_frame   = 0;
                    e->anim_timer   = 0.0f;
                }
            }
        }
        else if (e->current_anim == blow_lying_B && blow_lying_B->frame_count > 0) {
            if (e->anim_timer >= blow_lying_B->frame_time) {
                e->anim_timer -= blow_lying_B->frame_time;
                if (e->anim_frame < blow_lying_B->frame_count - 1) {
                    e->anim_frame++;
                }
            }
        }

        return;
    }

    // ⭐ NORMAL ANIMATION ADVANCE
    if (e->anim_timer >= anim->frame_time) {
        e->anim_timer -= anim->frame_time;

        ShaiaAnimation* electric = &e->anims->electric;

        // ELECTRIC HITSTUN NOTE: Shaia + clone only; temporary.
        if ((e->type == ENTITY_PLAYER || e->type == ENTITY_CLONE) &&
            e->state == STATE_HITSTUN_LIGHT &&
            anim == electric &&
            electric->frame_count > 0)
        {
            e->anim_frame = (e->anim_frame + 1) % anim->frame_count;
            return;
        }

        // HITSTUN (non-looping)
        if (e->state == STATE_HITSTUN_LIGHT ||
            e->state == STATE_HITSTUN_HEAVY)
        {
            if (e->anim_frame < anim->frame_count - 1) {
                e->anim_frame++;
            } else {
                e->anim_finished = true;
            }
            return;
        }

        // CROUCH → IDLE (non-looping)
        if (e->state == STATE_CROUCH_TO_IDLE) {
            if (e->anim_frame < anim->frame_count - 1) {
                e->anim_frame++;
            } else {
                e->anim_finished = true;
            }
            return;
        }

        // ⭐ SKELETON ATTACK (non-looping)
        if (e->type == ENTITY_SKELETON && e->state == STATE_ATTACK) {

            if (e->anim_frame < anim->frame_count - 1) {
                e->anim_frame++;
            } else {
                // Animation finished
                e->anim_finished = true;

                // End attack cleanly
                e->current_attack     = NULL;
                e->attack_frame       = 0;
                e->attack_frame_timer = 0.0f;

                e->state = e->grounded ? STATE_IDLE_SHAIA : STATE_FALL;

                // Reset hitboxes
                e->hitbox_rel.width  = 0;
                e->hitbox_rel.height = 0;

                // Reset hurtboxes
                e->hurtbox_upper_rel = e->base_hurtbox_upper_rel;
                e->hurtbox_lower_rel = e->base_hurtbox_lower_rel;

                // 🛡️ Reset animation frame so next animation is safe
                e->anim_frame = 0;
                e->anim_timer = 0.0f;
            }

            return;
        }

        // ⭐ NORMAL LOOPING (idle, walk, run, etc.)
        e->anim_frame = (e->anim_frame + 1) % anim->frame_count;
    }
}

// 🎮 INPUT HELPERS
static void start_heavy_hitstun_shaia(Entity* e, int dir_x) {

    e->state = STATE_HITSTUN_HEAVY;

    float kb = fabsf(2.0f * SHAIA_LIGHT_KNOCK_BACK); // 320

    e->vx = dir_x * kb;
    e->vy = -kb;
    e->grounded = false;
    e->position.x += dir_x * 1.0f;
    e->facing_right = (dir_x < 0);

    e->debug_sequence_index  = 0;
    e->debug_sequence_active = true;

    bool use_variant_B = (rand() % 2) == 0;

    e->debug_sequence_count = 5;
    e->debug_sequence[0] = &e->anims->blow_begin;
    e->debug_sequence[1] = &e->anims->blow_air;

    if (use_variant_B) {
        e->debug_sequence[2] = &e->anims->blow_landing_B;
        e->debug_sequence[3] = &e->anims->blow_lying_B;
    } else {
        e->debug_sequence[2] = &e->anims->blow_landing_A;
        e->debug_sequence[3] = &e->anims->blow_lying_A;
    }

    e->debug_sequence[4] = &e->anims->standup;

    e->current_anim = e->debug_sequence[0];
    e->anim_frame = 0;
    e->anim_timer = 0;
}

static void start_heavy_hitstun_skeleton(Entity* e, int dir_x) {

    e->state = STATE_HITSTUN_HEAVY;

    float kb = fabsf(2.0f * SHAIA_LIGHT_KNOCK_BACK);

    e->vx = dir_x * kb;
    e->vy = -kb;
    e->grounded = false;
    e->position.x += dir_x * 1.0f;
    e->facing_right = (dir_x < 0);

    e->debug_sequence_index  = 0;
    e->debug_sequence_active = true;

    // Skeleton has only 3 heavy-hitstun animations
    e->debug_sequence_count = 3;
    e->debug_sequence[0] = &e->anims->blow_begin;
    e->debug_sequence[1] = &e->anims->blow_air;
    e->debug_sequence[2] = &e->anims->blow_landing_A;

    e->current_anim = e->debug_sequence[0];
    e->anim_frame = 0;
    e->anim_timer = 0;
}

void start_heavy_hitstun(Entity* e, int dir_x) {

    if (e->type == ENTITY_SKELETON)
        start_heavy_hitstun_skeleton(e, dir_x);
    else
        start_heavy_hitstun_shaia(e, dir_x);
}

static void perform_wall_jump(Entity* e, bool run_pressed) {

    float vx, vy;

    if (run_pressed) {
        // Mode A: long-distance wall jump
        vx = 300.0f;
        vy = -600.0f;
    } else {
        // Mode B: climbing wall jump
        vx =  150.0f;
        vy = -700.0f;
    }

    // Push away from the wall
    if (e->wall_touch_left) {
        e->vx = +vx;
        e->facing_right = true;
    }
    else if (e->wall_touch_right) {
        e->vx = -vx;
        e->facing_right = false;
    }

    // Upward boost
    e->vy = vy;

    e->just_jumped = true;
    e->jump_style  = JUMPSTYLE_GROUND;
    e->state       = STATE_JUMP;

    e->anim_timer = 0.0f;
    e->anim_frame = 0;

    e->did_wall_jump = true;
    e->jumps_used = 1;
    e->wall_jump_timer = 0.0f;
}

static bool input_is_blocked(Entity* p) {
    return (p->state == STATE_HITSTUN ||
    p->state == STATE_HITSTUN_LIGHT ||
    p->state == STATE_HITSTUN_HEAVY ||
    p->state == STATE_DEATH ||
    p->hitstop_timer > 0);
}

static PlayerInput read_player_input(ShaiaGame* game) {

    const Uint8* ks = game->keyboard_state;
    PlayerInput in = {0};

    // MOVEMENT
    in.left  = ks[SDL_SCANCODE_LEFT]  || ks[SDL_SCANCODE_A];
    in.right = ks[SDL_SCANCODE_RIGHT] || ks[SDL_SCANCODE_D];
    in.up    = ks[SDL_SCANCODE_UP]    || ks[SDL_SCANCODE_W];
    in.down  = ks[SDL_SCANCODE_DOWN]  || ks[SDL_SCANCODE_S];

    // ACTIONS
    in.jump   = ks[SDL_SCANCODE_SPACE];
    in.run    = ks[SDL_SCANCODE_K];
    in.attack = ks[SDL_SCANCODE_H];   // ⚔️
    in.guard  = ks[SDL_SCANCODE_J];
    in.cast   = ks[SDL_SCANCODE_L];   // cast (dummy)
    in.menu   = ks[SDL_SCANCODE_LCTRL] || ks[SDL_SCANCODE_RCTRL];

    // Derived
    in.moving = (in.left ^ in.right);

    return in;
}

// ⚔️ helper
static bool can_start_attack(Entity* p) {
    if (!p->grounded) return false;        // TODO only ground attacks for now
    if (p->state == STATE_GUARD_STAND ||
        p->state == STATE_GUARD_CROUCH)
        return false;
    if (p->state == STATE_HITSTUN_LIGHT ||
        p->state == STATE_HITSTUN_HEAVY)
        return false;

    return true;
}

static void handle_idle_walk_transition(Entity* p) {

    if (p->grounded &&
        p->state != STATE_CROUCH &&
        p->state != STATE_CROUCH_TO_IDLE &&
        p->state != STATE_TURN &&
        p->state != STATE_RUN &&
        p->state != STATE_BREAK &&
        p->state != STATE_BACK &&
        p->state != STATE_SHINESPARK &&
        p->state != STATE_HITSTUN_LIGHT &&
        p->state != STATE_HITSTUN_HEAVY &&
        p->state != STATE_GUARD_STAND &&
        p->state != STATE_GUARD_CROUCH &&
        p->state != STATE_ATTACK &&
        p->state != STATE_GUARD_DASH)
    {

        /*
        if (p->vx != 0) {
            p->state = STATE_WALK;
            p->idle_variant = 0;
        }*/

        if (!float_zero(p->vx)) {
            p->state = STATE_WALK;
            p->idle_variant = 0;
        } else {
            p->state = STATE_IDLE_SHAIA;
        }
    }
}


static void state_guard(ShaiaGame* game, Entity* p, PlayerInput* in) {

    (void)game;

    bool guard = in->guard;

    // If guard is released → exit guard state
    if (!guard)
    {
        // NEW: If we were guard‑crouching, return to crouch smoothly
        if (p->state == STATE_GUARD_CROUCH)
        {
            p->state = STATE_CROUCH;   // stay crouched, no crouch animation
            p->vx = 0;
            return;
        }

        // Normal guard release (standing)
        if (in->moving)
            p->state = STATE_WALK;
        else
            p->state = STATE_IDLE_SHAIA;

        p->vx = 0;
        return;
    }

    // Guard is held → stay in guard
    if (in->down)
        p->state = STATE_GUARD_CROUCH;
    else
        p->state = STATE_GUARD_STAND;

    // Lock horizontal movement while guarding
    p->vx = 0;
}

static void enter_crouch(Entity* p) {
    // Only activate Shinespark if grace timer is still active
    if (p->shine_charged && p->shine_grace_timer > 0.0f)
    {
        p->shine_ready        = true;
        p->shine_charged      = false;
        p->shine_grace_timer  = 0.0f;      // consume grace timer
        p->shine_charge_timer = 3.0f;

        p->speed_booster_active = false;
        p->speed_booster_timer  = 0.0f;

        play_sound("shine_ready");
    }

    // Enter crouch state
    p->state       = STATE_CROUCH;
    p->state_timer = 0.16f;
    p->vx          = 0.0f;
}

static void state_crouch(ShaiaGame* game, Entity* p, PlayerInput* in) {

    (void)game;
    // allow guarding while crouching
    if (in->guard) {
        p->state = STATE_GUARD_CROUCH;
        p->vx = 0;
        return;
    }

    if (!in->down)
    {
        p->state = STATE_CROUCH_TO_IDLE;
        p->state_timer = 0.20f;
        p->vx = 0;
        return;
    }

    p->vx = 0;
}

static bool can_run(Entity* p, PlayerInput* in) {
    // If pressing towards a wall, can't run
    if ((p->wall_touch_left && in->left) ||
        (p->wall_touch_right && in->right))
        return false;
    return true;
}

static void state_ground(ShaiaGame* game, Entity* p, PlayerInput* in, float dt) {

    (void)dt;
    (void)game;

    // Priority 1: Guard
    //if (is_guard_pressed(game) && p->grounded)
    if (in->guard && p->grounded)
    {
        if (in->down)
            p->state = STATE_GUARD_CROUCH;
        else
            p->state = STATE_GUARD_STAND;

        p->vx = 0.0f;
        return;
    }

    // Priority 1.5: ⚔️ ATTACK INPUT;
    if (in->attack && can_start_attack(p)) {            // NOTE: Air attacks can later be added in state_air()!
        if (shaia_start_attack(p, &SHAIA_ATTACK_SWORD_LIGHT)) {
            return;  // attack takes over this frame
        }
    }

    // Priority 2: Run (only if allowed)
    // Prevent running into walls
    int run_dir = 0;
    if (in->left && !in->right)  run_dir = -1;
    if (in->right && !in->left)  run_dir = 1;

    bool can_run_now = in->run && in->moving && p->grounded &&
    ((run_dir == -1 && !p->wall_touch_left) ||
    (run_dir ==  1 && !p->wall_touch_right) ||
    run_dir == 0);

    if (can_run_now)
    {
        p->state = STATE_RUN;
        p->run_time = 0.0f;
        return;
    }

    // Priority 3: Crouch
    if (in->down && p->grounded)
    {
        enter_crouch(p);
        return;
    }

    // Priority 4: Back
    if (in->up && p->grounded)
    {
        p->state = STATE_BACK;
        p->vx = 0.0f;
        return;
    }

    // Priority 5: Idle / Walk fallback
    int walk_dir = 0;
    if (in->left && !in->right)  walk_dir = -1;
    if (in->right && !in->left)  walk_dir = 1;

    // Prevent walking into walls
    if ((walk_dir == -1 && p->wall_touch_left) || (walk_dir == 1 && p->wall_touch_right))
        walk_dir = 0;

    if (walk_dir != 0)
        p->state = STATE_WALK;
    else
        p->state = STATE_IDLE_SHAIA;
}

static void handle_speed_booster(ShaiaGame* game, Entity* p, PlayerInput* in, float dt) {

    (void)game;
    (void)dt;

    if (in->run && in->moving)
    {
        // Charging pulse window (1.8–2s)
        p->speed_booster_charging = (p->run_time >= 1.8f && p->run_time < 2.0f);

        // Activate booster
        if (p->run_time >= 2.0f && !p->speed_booster_active)
        {
            p->speed_booster_active   = true;
            p->speed_booster_charging = false;
            p->speed_booster_timer    = 0.0f;

            p->speedbooster_sound_timer = 1.2f;
            play_sound("speed_booster_start");

            // Trigger Shinespark charge only once per booster
            if (!p->shine_charged_triggered)
            {
                p->shine_charged         = true;
                p->shine_charged_triggered = true;
                p->shine_grace_timer     = 0.0f;  // reset in case leftover
            }
        }
    }
    else
    {
        // Not running+moving
        p->speed_booster_charging = false;
    }
}

static void state_run(ShaiaGame* game, Entity* p, PlayerInput* in, float dt) {

    // Track run time while moving
    if (in->moving)
        p->run_time += dt;

    // Stop run if hitting wall
    if (!can_run(p, in))
    {
        p->state = STATE_IDLE_SHAIA;
        p->vx = 0;

        // Stop booster
        p->speed_booster_active   = false;
        p->speed_booster_charging = false;
        p->speed_booster_timer    = 0.0f;
        p->run_time               = 0.0f;
        p->shine_charged_triggered = false;

        return;
    }

    // Transition: run -> walk
    if (!in->run && in->moving) { p->state = STATE_WALK; return; }

    // Transition: run -> idle
    if (!in->run && !in->moving) { p->state = STATE_IDLE_SHAIA; return; }

    // Transition: run+run held but no movement -> break/idle
    if (in->run && !in->moving && p->grounded)
    {
        if (p->run_time >= SHAIA_MIN_RUN_FOR_BREAK)
        {
            p->state = STATE_BREAK;
            p->state_timer = 0.25f;
            float base_run_speed = MOVE_SPEED * RUN_MULTIPLIER;
            p->break_slide_vx = p->facing_right ? base_run_speed : -base_run_speed;
        }
        else
        {
            p->state = STATE_IDLE_SHAIA;
        }
        return;
    }

    // Normal booster logic
    handle_speed_booster(game, p, in, dt);
}

static void state_back(ShaiaGame* game, Entity* p, PlayerInput* in) {

    (void)game;

    // Always lock horizontal movement while in BACK state
    p->vx = 0;

    if (!in->up)
    {
        if (in->moving)
            p->state = STATE_WALK;
        else
            p->state = STATE_IDLE_SHAIA;

        return;
    }
}

static void handle_wall_jump_logic(
    ShaiaGame* game,
    Entity* p,
    PlayerInput* in,
    float dt) {

    (void)dt;

    //bool jump_now      = game->keyboard_state[SDL_SCANCODE_SPACE];
    bool jump_now      = in->jump;

    bool jump_pressed  = jump_now && !game->jump_was_down;

    if (jump_pressed &&
        !p->grounded &&
        p->wall_jump_timer > 0.0f)
    {
        bool left_input  = in->left;
        bool right_input = in->right;

        bool valid = false;

        if (p->wall_touch_left  && right_input) valid = true;
        if (p->wall_touch_right && left_input)  valid = true;

        bool run_pressed = in->run;

        if (valid) {
            perform_wall_jump(p, run_pressed);
            p->jump_buffer_timer = 0.0f;
        }
    }
}

static void state_air(ShaiaGame* game, Entity* p, PlayerInput* in, float dt) {

    handle_wall_jump_logic(game, p, in, dt);
}

static void handle_movement(ShaiaGame* game, Entity* p, PlayerInput* in, float dt) {

    (void)game;
    (void)dt;

    // ⭐ Only the player uses this movement system
    if (!p->is_player)
        return;

    if (p->state == STATE_GUARD_DASH) {
        // velocity already set on dash start
        return;
    }

    // States that lock horizontal movement
    if (p->state == STATE_BACK ||
        p->state == STATE_CROUCH ||
        p->state == STATE_GUARD_CROUCH ||
        p->state == STATE_GUARD_STAND)
    {
        p->vx = 0.0f;
        return;
    }


    // Only handle horizontal movement on the ground
    if (!p->grounded)
        return;

    float ground_speed = MOVE_SPEED;
    float run_speed    = MOVE_SPEED * RUN_MULTIPLIER;

    // Apply speed booster if active
    if (p->speed_booster_active)
    {
        p->speed_booster_timer += dt;
        float t = p->speed_booster_timer / 1.0f;
        if (t > 1.0f) t = 1.0f;
        float ramp = RUN_MULTIPLIER + (3.0f - RUN_MULTIPLIER) * t;
        run_speed = MOVE_SPEED * ramp;
    }

    // Determine intended direction (-1 = left, 1 = right, 0 = none)
    int dir = 0;
    if (in->left && !in->right)  dir = -1;
    if (in->right && !in->left)  dir = 1;

    // Prevent movement into walls
    if ((dir == -1 && p->wall_touch_left) || (dir == 1 && p->wall_touch_right))
    {
        dir = 0;

        // Optional: stop running if hitting a wall
        if (p->state == STATE_RUN)
        {
            p->state = STATE_IDLE_SHAIA;
            p->vx = 0.0f;

            // Stop booster
            p->speed_booster_active   = false;
            p->speed_booster_charging = false;
            p->speed_booster_timer    = 0.0f;
            p->run_time               = 0.0f;
            p->shine_charged_triggered = false;
        }
    }

    // Assign velocity based on state
    switch (p->state)
    {
        case STATE_RUN:
            p->vx = dir * run_speed;
            break;

        case STATE_WALK:
        case STATE_IDLE_SHAIA:
            p->vx = dir * ground_speed;
            break;

        default:
            // Any other state that allows movement (just in case)
            p->vx = dir * ground_speed;
            break;
    }
}

static void handle_jump_system(ShaiaGame* game, Entity* p, PlayerInput* in, float dt) {

    float ground_speed = MOVE_SPEED;

    // 🪽 JUMP / DOUBLE JUMP + JUMP BUFFER
    //bool jump_now      = game->keyboard_state[SDL_SCANCODE_SPACE];
    bool jump_now      = in->jump;

    bool jump_pressed  = jump_now && !game->jump_was_down;
    bool jump_released = !jump_now && game->jump_was_down;

    bool has_dir = (in->up || in->left || in->right);   // DOWN intentionally ignored

    // ✈️ LAUNCH SHINESPARK (from buff)
    if (p->shine_ready && jump_pressed && !in->down && has_dir) {

        p->state        = STATE_SHINESPARK;
        p->shine_active = true;
        p->shine_timer  = 8.0f;
        p->shine_speed  = SHINESPARK_SPEED;

        if (in->up) {
            p->shine_dir_x = 0;
            p->shine_dir_y = -1;
        }
        else if (in->left) {
            p->shine_dir_x = -1;
            p->shine_dir_y = 0;
        }
        else if (in->right) {
            p->shine_dir_x = 1;
            p->shine_dir_y = 0;
        }

        float len = sqrtf(p->shine_dir_x*p->shine_dir_x +
        p->shine_dir_y*p->shine_dir_y);

        if (!float_zero(len)) {
            p->shine_dir_x /= len;
            p->shine_dir_y /= len;
        }

        /*
        if (len != 0.0f) {
            p->shine_dir_x /= len;
            p->shine_dir_y /= len;
        }*/

        if (p->grounded) {
            p->grounded = false;
            p->position.y -= 2.0f;
        }

        p->shinespark_sound_timer = 1.0f;
        play_sound("shine_launch");

        p->shine_ready   = false;
        p->shine_charged = false;

        game->jump_was_down = jump_now;
        return; // replaces invalid continue
    }

    // 🧱 WALL JUMP
    if (jump_pressed &&
        !p->grounded &&
        p->wall_jump_timer > 0.0f)
    {
        bool valid = false;

        if (p->wall_touch_left  && in->right) valid = true;
        if (p->wall_touch_right && in->left)  valid = true;

        if (valid) {
            perform_wall_jump(p, in->run);
            p->jump_buffer_timer = 0.0f;
            game->jump_was_down = jump_now;
            return;
        }
    }

    // ⭐ Jump buffer timer
    if (p->jump_buffer_timer > 0.0f) {
        p->jump_buffer_timer -= dt;
        if (p->jump_buffer_timer < 0.0f)
            p->jump_buffer_timer = 0.0f;
    }

    if (jump_pressed) {
        p->jump_buffer_timer = JUMP_BUFFER_TIME;
    }

    // Jump cut
    if (jump_released && p->vy < 0 && !p->grounded) {
        p->vy *= 0.35f;
    }

    // Should we consume buffered jump?
    bool want_jump = jump_pressed;

    if (!want_jump &&
        p->jump_buffer_timer > 0.0f &&
        (p->grounded || p->coyote_timer > 0.0f))
    {
        want_jump = true;
    }

    if (want_jump) {

        // Ground jump
        if (p->jumps_used == 0 &&
            (p->grounded || p->coyote_timer > 0.0f) &&
            p->state != STATE_CROUCH)
        {
            p->jump_begin_timer = 0.04f;

            play_sound("wing_flap");

            if (p->state == STATE_RUN)
                p->vx *= SHAIA_RUN_JUMP_BOOST;

            p->vy = JUMP_IMPULSE;
            p->vx *= 0.92f;

            if (float_zero(p->vx)) {
                if (in->left && !in->right)
                    p->vx = -ground_speed * 0.15f;

                if (in->right && !in->left)
                    p->vx =  ground_speed * 0.15f;
            }


            /*
            if (p->vx == 0.0f) {
                if (in->left && !in->right)
                    p->vx = -ground_speed * 0.15f;

                if (in->right && !in->left)
                    p->vx =  ground_speed * 0.15f;
            }*/

            p->state = STATE_JUMP;
            p->grounded = false;
            p->coyote_timer = 0.0f;

            p->jump_style = JUMPSTYLE_GROUND;
            p->jumps_used = 1;

            p->just_jumped = true;
            p->jump_buffer_timer = 0.0f;

            p->anim_timer = 0.0f;
            p->anim_frame = 0;
        }

        // Double jump
        else if (p->jumps_used == 1 && !p->grounded)
        {
            play_sound("wing_flap");

            p->vy = JUMP_IMPULSE;
            p->vx *= 0.96f;

            p->state = STATE_JUMP;
            p->jump_style = JUMPSTYLE_DOUBLE;
            p->jumps_used = 2;

            if (in->left && !in->right) {
                if (p->vx > 0)
                    p->vx = -SHAIA_DOUBLEJUMP_REVERSE_BOOST;
                else
                    p->vx -= SHAIA_DOUBLEJUMP_SAME_DIR_ADD;
            }
            else if (in->right && !in->left) {
                if (p->vx < 0)
                    p->vx = SHAIA_DOUBLEJUMP_REVERSE_BOOST;
                else
                    p->vx += SHAIA_DOUBLEJUMP_SAME_DIR_ADD;
            }

            p->just_jumped = true;
            p->jump_buffer_timer = 0.0f;

            p->anim_timer = 0.0f;
            p->anim_frame = 0;
        }
    }

    game->jump_was_down = jump_now;
}

static void handle_turn_logic(Entity* p, PlayerInput* in) {

    bool want_facing_right = p->facing_right;

    // Determine desired facing
    if (in->left && !in->right)
        want_facing_right = false;
    else if (in->right && !in->left)
        want_facing_right = true;

    // Detect 180° turn
    p->facing_changed = (want_facing_right != p->facing_right);

    if (p->facing_changed &&
        p->state != STATE_TURN &&
        p->state != STATE_BREAK)
    {
        // Remember previous state for animation selection
        p->state_before_turn = p->state;

        // Treat guard‑crouch like crouch for turning animation
        if (p->state == STATE_CROUCH || p->state == STATE_GUARD_CROUCH)
            p->state_before_turn = STATE_CROUCH;

        p->facing_right = want_facing_right;
        p->state        = STATE_TURN;
        p->state_timer  = 0.12f;
    }
}

static void handle_booster_break(Entity* p, PlayerInput* in, float dt) {

    (void)dt;

    bool booster_broken = (!in->run || !in->moving) ||
    p->state == STATE_CROUCH ||
    p->facing_changed;

    if (booster_broken)
    {
        p->speed_booster_active   = false;
        p->speed_booster_charging = false;
        p->speed_booster_timer    = 0.0f;

        if (p->shine_charged && !p->shine_ready && p->shine_grace_timer <= 0.0f)
            p->shine_grace_timer = 0.155f;

        p->run_time = 0.0f;
        p->shine_charged_triggered = false;
    }
}

static void update_shine_grace(Entity* p, float dt) {

    if (p->shine_grace_timer > 0.0f)
    {
        p->shine_grace_timer -= dt;
        if (p->shine_grace_timer <= 0.0f)
        {
            p->shine_grace_timer = 0.0f;
            if (!p->shine_ready)
                p->shine_charged = false;
        }
    }
}

static void cancel_shinespark_if_needed(Entity* p) {
    if (p->state != STATE_SHINESPARK && p->shine_active)
    {
        p->shine_active = false;
        p->shinespark_sound_timer = 0.0f;
    }
}

static void state_guard_dash(ShaiaGame* game, Entity* p, PlayerInput* in, float dt)
{
    (void)game;
    (void)in;

    // Tick timer
    p->dash_timer += dt;

    // ⭐ END DASH HERE
    if (p->dash_timer >= DASH_DURATION) {

        // Always restore to main weapon
        p->currentWeaponPtr = &p->selectedWeapon;
        p->damageType       = p->selectedWeapon.type;

        p->state = STATE_IDLE_SHAIA;
        p->vx = 0.0f;
        p->dash_last_tap_time_left  = 0.0f;
        p->dash_last_tap_time_right = 0.0f;
        return;
    }

    // Cancel if hitting a wall
    if ((p->vx < 0 && p->wall_touch_left) ||
        (p->vx > 0 && p->wall_touch_right))
    {
        p->currentWeaponPtr = &p->selectedWeapon;
        p->damageType       = p->selectedWeapon.type;

        p->state = STATE_BREAK;
        p->vx = 0.0f;
        return;
    }

}

void update_input(ShaiaGame* game, float dt) {

    for (int i = 0; i < game->player_count; i++)
    {
        Entity* p = game->players[i];

        bool prev_left  = p->input_left;
        bool prev_right = p->input_right;

        // Reset facing change flag
        p->facing_changed = false;

        if (input_is_blocked(p))
            continue;

        // 1) READ INPUT FIRST
        PlayerInput in = read_player_input(game);

        // 2) STORE INPUT SNAPSHOT INTO ENTITY
        p->input_left   = in.left;
        p->input_right  = in.right;
        p->input_up     = in.up;
        p->input_down   = in.down;
        p->input_jump   = in.jump;
        p->input_run    = in.run;
        p->input_attack = in.attack;
        p->input_guard  = in.guard;
        p->input_cast   = in.cast;
        p->input_menu   = in.menu;

        // CAST / MENU actions
        if (in.cast) {
            // TODO: open spell menu or begin cast animation
        }

        if (in.menu) {
            // TODO: open inventory / SF1 menu
        }


        // 🛡️ Guard Dash aka Shield-Charge
        // Detect double-tap LEFT
        if (in.left && !prev_left) {  // just pressed
            if (p->dash_last_tap_time_left > 0 &&
                p->dash_last_tap_time_left < DASH_TAP_WINDOW)
            {
                p->state = STATE_GUARD_DASH;
                p->dash_timer = 0.0f;          // ⭐ reset
                p->vx = -DASH_SPEED;   // define DASH_SPEED somewhere

                // ⭐ Equip Shield Charge weapon (index 8)
                p->currentWeaponPtr = &weapons[8];
                p->damageType        = p->currentWeaponPtr->type;

                // 🛡️💥 Fire shield charge attack
                shaia_start_attack(p, &SHAIA_ATTACK_SHIELD_CHARGE);
            }
            p->dash_last_tap_time_left = 0.0001f; // mark first tap
        }

        // Detect double-tap RIGHT
        if (in.right && !prev_right) {
            if (p->dash_last_tap_time_right > 0 &&
                p->dash_last_tap_time_right < DASH_TAP_WINDOW)
            {
                p->state = STATE_GUARD_DASH;
                p->dash_timer = 0.0f;
                p->vx = DASH_SPEED;

                p->currentWeaponPtr = &weapons[8];
                p->damageType        = p->currentWeaponPtr->type;

                // 🛡️💥
                shaia_start_attack(p, &SHAIA_ATTACK_SHIELD_CHARGE);
            }
            p->dash_last_tap_time_right = 0.0001f;
        }

        // Update timers
        if (p->dash_last_tap_time_left > 0)
            p->dash_last_tap_time_left += dt;
        if (p->dash_last_tap_time_right > 0)
            p->dash_last_tap_time_right += dt;





        // Movement logic
        handle_turn_logic(p, &in);
        handle_booster_break(p, &in, dt);
        update_shine_grace(p, dt);
        cancel_shinespark_if_needed(p);

        // State dispatch
        switch (p->state)
        {
            case STATE_IDLE_SHAIA:
            case STATE_WALK:
                state_ground(game, p, &in, dt);
                break;

            case STATE_RUN:
                state_run(game, p, &in, dt);
                break;

            case STATE_GUARD_DASH:
                state_guard_dash(game, p, &in, dt);
                break;

            case STATE_GUARD_STAND:
            case STATE_GUARD_CROUCH:
                state_guard(game, p, &in);
                break;

            case STATE_CROUCH:
                state_crouch(game, p, &in);
                break;

            case STATE_BACK:
                state_back(game, p, &in);
                break;

            case STATE_ATTACK:
                break;

            default:
                state_air(game, p, &in, dt);
                break;
        }

        handle_movement(game, p, &in, dt);
        handle_jump_system(game, p, &in, dt);
        handle_idle_walk_transition(p);
    }
}

// 🪜 STATE MACHINE
static bool update_hitstop_and_timers(Entity* e, float dt) {

    // 🪦 If dead, NEVER freeze due to hitstop
    if (e->dead || e->state == STATE_DEATH) {
        // Still tick timers, but do NOT return true
        if (e->hitstop_timer > 0) {
            e->hitstop_timer -= dt;
            if (e->hitstop_timer < 0)
                e->hitstop_timer = 0;
        }
        // Let state machine continue
        return false;
    }

    // ⭐ Always tick hitstun, even during hitstop
    if (e->state == STATE_HITSTUN_LIGHT) {
        e->hitstun_light_timer -= dt;
        if (e->hitstun_light_timer < 0)
            e->hitstun_light_timer = 0;
    }

    // ⭐ Hitstop freezes physics + animation, but NOT hitstun
    if (e->hitstop_timer > 0) {
        e->hitstop_timer -= dt;
        if (e->hitstop_timer < 0)
            e->hitstop_timer = 0;
        return true; // freeze movement + animation
    }

    // ⭐ tick FACE stun timer
    if (e->state == STATE_HITSTUN) {
        e->hitstun_timer -= dt;
        if (e->hitstun_timer < 0)
            e->hitstun_timer = 0;
    }

    // Other timers
    if (e->guard_hit_timer > 0) {
        e->guard_hit_timer -= dt;
        if (e->guard_hit_timer < 0)
            e->guard_hit_timer = 0;
    }

    if (e->state_timer > 0)
        e->state_timer -= dt;

    e->shine_anim_phase += dt * 20.0f;

    return false;
}

static void update_ai_if_needed(Entity* e) {
    if (!e->ai_update) return;

    if (e->dead || e->state == STATE_DEATH)
        return; // 🪦 DED

    if (!e->is_player && e->ai_update)
        e->ai_update(e);
}

static void update_footsteps(ShaiaGame* game, Entity* e, float dt) {

    if (e->grounded &&
        (e->state == STATE_WALK || e->state == STATE_RUN))
    {
        e->footstep_timer -= dt;

        if (e->footstep_timer <= 0.0f) {

            float sx = e->position.x + e->position.width * 0.5f;
            float sy = e->position.y + e->position.height;

            float base_volume = 0.4f;

            if (e->speed_booster_active) {
                base_volume = 2.0f;
                e->footstep_timer = FOOTSTEP_INTERVAL_BOOST;
            }
            else if (e->state == STATE_RUN) {
                base_volume = 1.6f;
                e->footstep_timer = FOOTSTEP_INTERVAL_RUN;
            }
            else {
                base_volume = 0.8f;
                e->footstep_timer = FOOTSTEP_INTERVAL_WALK;
            }

            play_sound_near_player_with_base_volume(
                game, sx, sy, "footsteps", base_volume
            );
        }
    }
    else {
        e->footstep_timer = 0.0f;
    }
}

static void apply_animation_change(Entity* e, ShaiaAnimation* new_anim) {

    if (e->current_anim != new_anim) {

        e->current_anim = new_anim;
        e->anim_frame = 0;
        e->anim_timer = 0;
    }
}


static void update_coyote_time(Entity* e, float dt, bool was_grounded)
{
    if (e->grounded) {
        e->coyote_timer    = 0.0f;
        e->jump_style      = JUMPSTYLE_NONE;
        e->can_double_jump = false;
        e->jumps_used      = 0;
    }
    else {
        if (was_grounded && e->coyote_timer <= 0.0f)
            e->coyote_timer = COYOTE_TIME;

        if (e->coyote_timer > 0.0f) {
            e->coyote_timer -= dt;
            if (e->coyote_timer < 0.0f)
                e->coyote_timer = 0.0f;
        }
    }

    e->was_grounded = e->grounded;
}

static void update_shinespark_charge_timeout(Entity* e, float dt)
{
    if (e->shine_ready && !e->shine_active) {
        e->shine_charge_timer -= dt;
        if (e->shine_charge_timer <= 0.0f)
            e->shine_ready = false;
    }
}

static bool shaia_apply_death_freeze(Entity* e, float dt) {
    if (e->death_freeze_timer > 0.0f) {
        e->death_freeze_timer -= dt;
        // Freeze movement + animation + AI (like hitstop)
        e->vx = 0;
        e->vy = 0;
        // Skip AI + physics + animation updates for THIS entity only
        return true;
    }
    return false;
}

static bool shaia_apply_hitstop_and_ai(Entity* e, float dt) {
    // If dead, skip AI but do NOT skip state machine
    bool is_dead = (e->dead || e->state == STATE_DEATH);

    if (!is_dead) {
        // Hitstop freezes physics + animation
        if (update_hitstop_and_timers(e, dt))
            return true;

        // AI only when alive
        update_ai_if_needed(e);
    }
    return false;
}

static ShaiaAnimation* get_idle_anim(Entity* e) {
    // prefer idle_B if it exists, otherwise idle_A
    if (e->anims->idle_B.frame_count > 0)
        return &e->anims->idle_B;
    return &e->anims->idle_A;
}

// 🪜 STATE MACHINE
void update_states(ShaiaGame* game, float dt) {
    for (int i = 0; i < game->entity_count; i++) {

        Entity* e = &game->entities[i];

        if (!e->anims) {
            // Entity has no animation bank → skip animation/state logic
            continue;
        }

        // 🗿 Store previous grounded state for coyote logic
        bool was_grounded = e->was_grounded;

        // 1) 🧊 Death freeze (1 second) 🪦
        if (shaia_apply_death_freeze(e, dt))
            continue;

        // 2) ❄️ Hitstop + AI 🤖
        if (shaia_apply_hitstop_and_ai(e, dt))
            continue;

        ShaiaAnimation* new_anim = e->current_anim;

        switch (e->state) {

            case STATE_IDLE_SHAIA:
                if (!e->grounded) {
                    e->state = STATE_FALL;
                }

                if (e->landing_timer > 0.0f) {
                    new_anim = &e->anims->landing;
                    e->landing_timer -= dt;
                    break;
                }

                new_anim = (e->idle_variant == 1)
                ? &e->anims->idle_B
                : &e->anims->idle_A;
                break;

            case STATE_WALK:
                if (!e->grounded) {
                    e->state = STATE_FALL;
                }

                if (e->landing_timer > 0.0f) {
                    new_anim = &e->anims->landing;
                    e->landing_timer -= dt;
                    break;
                }

                new_anim = &e->anims->walk;
                break;

            case STATE_RUN:
                new_anim = &e->anims->run;
                break;

            case STATE_BREAK:
                new_anim = &e->anims->break_anim;

                e->vx = e->break_slide_vx;

                if (e->state_timer <= 0) {
                    e->state = STATE_IDLE_SHAIA;
                    e->idle_variant = 1;
                    e->vx = 0;
                }
                break;

            case STATE_CROUCH:
                new_anim = (e->state_timer > 0)
                ? &e->anims->idle_to_crouch
                : &e->anims->idle_crouch;
                break;

            case STATE_CROUCH_TO_IDLE:
                new_anim = &e->anims->crouch_to_idle;

                if (e->state_timer <= 0.0f) {
                    e->state = STATE_IDLE_SHAIA;
                    e->state_timer = 0.0f;
                }
                break;

            case STATE_JUMP: {

                if (e->did_wall_jump) {
                    new_anim = &e->anims->xx_jump_up;
                    e->did_wall_jump = false;
                    break;
                }

                if (e->jump_begin_timer > 0.0f) {
                    new_anim = &e->anims->jump_begin;
                    e->jump_begin_timer -= dt;
                    break;
                }

                const float APEX_THRESHOLD = 50.0f;

                if (e->jump_style == JUMPSTYLE_GROUND) {
                    if (e->vy < -APEX_THRESHOLD)
                        new_anim = &e->anims->xx_jump_up;
                    else if (fabsf(e->vy) <= APEX_THRESHOLD)
                        new_anim = &e->anims->xx_jump;
                    else {
                        e->state = STATE_FALL;
                        new_anim = &e->anims->xx_jump_down;
                    }
                }
                else if (e->jump_style == JUMPSTYLE_DOUBLE) {
                    if (e->vy < -APEX_THRESHOLD)
                        new_anim = &e->anims->jump_up;
                    else if (fabsf(e->vy) <= APEX_THRESHOLD)
                        new_anim = &e->anims->jump;
                    else {
                        e->state = STATE_FALL;
                        new_anim = &e->anims->jump_down;
                    }
                }
                else {
                    if (e->vy >= 0)
                        e->state = STATE_FALL;
                    new_anim = &e->anims->jump;
                }
            } break;

            case STATE_FALL:
            {
                if (e->grounded) {
                    if (fabsf(e->vx) > 1.0f)
                        e->state = STATE_WALK;
                    else
                        e->state = STATE_IDLE_SHAIA;

                    if (e->landing_timer > 0.0f) {
                        new_anim = &e->anims->landing;
                        e->landing_timer -= dt;
                    } else {
                        new_anim = &e->anims->idle_A;
                    }
                    break;
                }

                if (e->jump_style == JUMPSTYLE_GROUND)
                    new_anim = &e->anims->xx_jump_down;
                else
                    new_anim = &e->anims->jump_down;
                break;
            }

            case STATE_ATTACK:
            {
                // Choose attack animation per entity
                if (e->type == ENTITY_SKELETON) {
                    new_anim = &e->anims->attack_sword;
                } else {
                    // NOTE: Shaia + clone still use electric placeholder
                    new_anim = &e->anims->electric;
                }
                break;
            }

            case STATE_HITSTUN: { // TODO add "STUN effect"
                e->damage_anim = NULL;

                if (e->hitstun_timer > 0) {
                    // some banks (skeleton) have no stun → fall back to damage_body
                    if (e->anims->stun.frame_count > 0)
                        new_anim = &e->anims->stun;
                    else
                        new_anim = &e->anims->damage_body;
                    break;
                }

                e->unconscious = false;
                e->state = e->grounded ? STATE_IDLE_SHAIA : STATE_FALL;
                new_anim = e->grounded ? get_idle_anim(e) : &e->anims->jump_down;
                break;
            }

            case STATE_TURN:
                if (e->state_before_turn == STATE_CROUCH)
                    new_anim = &e->anims->turn_crouch;
                else
                new_anim = (e->idle_variant == 1)
                ? &e->anims->turn_stand_B
                : &e->anims->turn_stand_A;

            if (e->state_timer <= 0) {
                if (e->state_before_turn == STATE_CROUCH)
                    e->state = STATE_CROUCH;
                else if (fabsf(e->vx) > 0.1f)
                    e->state = STATE_WALK;
                else
                    e->state = STATE_IDLE_SHAIA;
            }
            break;

            case STATE_BACK:
                new_anim = &e->anims->back;
                if (!e->grounded)
                    e->state = STATE_FALL;
            break;

            case STATE_GUARD_DASH:
                new_anim = &e->anims->guard_dash;
                break;

            case STATE_GUARD_STAND:
                new_anim = (e->guard_hit_timer > 0)
                ? &e->anims->guard_stand_hit
                : &e->anims->guard_stand_idle;
                break;

            case STATE_GUARD_CROUCH:
                new_anim = (e->guard_hit_timer > 0)
                ? &e->anims->guard_crouch_hit
                : &e->anims->guard_crouch_idle;
                break;

            case STATE_SHINESPARK:
                new_anim = &e->anims->xx_jump_up;
                break;

            case STATE_HITSTUN_LIGHT: {

                e->unconscious = false; // HACK

                if (e->hitstun_light_timer <= 0.0f) {

                    e->vx = 0.0f;
                    e->vy = 0.0f;

                    e->damage_anim = NULL;

                    // --- SAFE IDLE FALLBACK ---
                    // Skeleton has no crouch or idle_B
                    if (e->state == STATE_CROUCH &&
                        e->anims->idle_crouch.frame_count > 0)
                    {
                        e->state = STATE_CROUCH;
                        new_anim = &e->anims->idle_crouch;
                    }
                    else
                    {
                        e->state = STATE_IDLE_SHAIA;

                        // Prefer idle_B if it exists, else idle_A
                        if (e->anims->idle_B.frame_count > 0)
                            new_anim = &e->anims->idle_B;
                        else
                            new_anim = &e->anims->idle_A;
                    }

                } else {
                    // --- DAMAGE ANIMATION ---
                    if (e->damage_anim && e->damage_anim->frame_count > 0)
                        new_anim = e->damage_anim;
                    else
                        new_anim = &e->anims->damage_body; // skeleton has this
                }

                break;
            }


            case STATE_HITSTUN_HEAVY: {

                e->unconscious = false; // HACK

                if (!e->current_anim) {
                    e->current_anim = e->damage_anim ? e->damage_anim : &e->anims->damage_body;
                    e->anim_frame = 0;
                    e->anim_timer = 0;
                    new_anim = e->current_anim;
                    break;
                }

                ShaiaAnimation* anim = e->current_anim;

                if (anim && e->anim_finished) {
                    e->debug_sequence_index++;

                    if (e->debug_sequence_index >= e->debug_sequence_count) {
                        e->debug_sequence_active = false;
                        e->state = STATE_IDLE_SHAIA;
                        new_anim = get_idle_anim(e);
                    } else {
                        e->current_anim = e->debug_sequence[e->debug_sequence_index];
                        e->anim_frame = 0;
                        e->anim_timer = 0;
                        new_anim = e->current_anim;
                    }
                } else {
                    new_anim = anim;
                }
                break;
            }

            case STATE_DEATH:
            {
                //      SHAIA DEATH LOGIC
                if (e->type != ENTITY_SKELETON)
                {
                    ShaiaAnimation* standup = &e->anims->standup;
                    ShaiaAnimation* lying   = &e->anims->blow_lying_B;

                    if (!e->death_fall_started)
                    {
                        new_anim = standup;
                        e->anim_frame = standup->frame_count > 0 ? standup->frame_count - 1 : 0;
                        e->anim_timer = 0.0f;
                        e->death_fall_started = true;
                    }
                    else
                    {
                        if (e->current_anim == lying)
                            new_anim = lying;
                        else
                            new_anim = standup;
                    }

                    break;
                }

                //     SKELETON DEATH LOGIC
                ShaiaAnimation* standup = &e->anims->standup;

                if (!e->death_fall_started)
                {
                    new_anim = standup;
                    e->anim_frame = standup->frame_count > 0 ? standup->frame_count - 1 : 0;
                    e->anim_timer = 0.0f;
                    e->death_fall_started = true;
                }
                else
                {
                    // IMPORTANT: DO NOT TOUCH anim_frame HERE
                    // update_animation() will animate it backwards
                    new_anim = standup;
                }

                break;
            }

        }

        // Shinespark buff timeout
        update_shinespark_charge_timeout(e, dt);

        // Footsteps
        update_footsteps(game, e, dt);

        // Animation change
        if (e->state == STATE_DEATH)
        //if (e->state == STATE_DEATH || e->state == STATE_ATTACK) // NOTE: this WILL trigger the assert; otherwise a Heapbuffer overflow!
        {
            // Only update current_anim, do NOT reset frame/timer
            if (e->current_anim != new_anim) {
                e->current_anim = new_anim;
                // DO NOT reset anim_frame or anim_timer
            }
        } else {
            apply_animation_change(e, new_anim);
        }

        // For all entities that can attack
        if (e->state == STATE_ATTACK || shaia_has_attack(e)) {
            shaia_update_attack(game, e, dt);
        }

        update_animation(e, dt);

        // 🦶 Coyote time
        update_coyote_time(e, dt, was_grounded);

    }
}

// 🏋️ PHYSICS
#define MAX_STEP_UP      4.0f
#define MAX_SNAP_DOWN    6.0f

static inline bool is_ground(ShaiaTileType t) {
    return is_flat_ground(t) || is_slope(t);
}

// 🏋️ PHYSICS
static void resolve_floor(ShaiaGame* game, Entity* e) {
    ShaiaTileMap* map = &game->tilemap;

    float bottom = e->position.y + e->position.height;

    float probe_x[3] = {
        e->position.x + 4.0f,
        e->position.x + e->position.width * 0.5f,
        e->position.x + e->position.width - 4.0f
    };

    float best_penetration = -9999.0f;
    ShaiaTile* best_tile = NULL;

    float impact_vy = 0.0f;
    bool did_land = false;

    // --- Find the best floor under the player ---
    for (int i = 0; i < 3; i++) {
        float px = probe_x[i];
        int tx = (int)(px / TILE_SIZE);

        for (int dy = -1; dy <= 0; dy++) {
            int ty = (int)(bottom / TILE_SIZE) + dy;
            ShaiaTile* tile = get_tile_shaia(map, tx, ty);
            if (!tile || !is_ground(tile->type)) continue;

            float tile_top = ty * TILE_SIZE;
            float surface_y;

            if (is_slope(tile->type)) {
                float local_x = fmodf(px, TILE_SIZE);
                if (local_x < 0) local_x += TILE_SIZE;
                int ix = (int)local_x;
                if (ix < 0) ix = 0;
                if (ix > 31) ix = 31;

                float h = slope_height(tile->type, ix);   // distance from top
                surface_y = tile_top + h;
            } else {
                surface_y = tile_top;
            }

            float penetration = bottom - surface_y;

            if (penetration > best_penetration) {
                best_penetration = penetration;
                best_tile = tile;
            }
        }
    }

    // Guard: if no tile found, player is in air
    if (!best_tile) {
        e->grounded = false;
        return;
    }

    const float max_snap_down   = 8.0f;
    const float FLAT_TOLERANCE  = 3.0f;
    const float SLOPE_TOLERANCE = 16.0f;

    if (e->vy > -0.1f) {
        float tolerance = is_slope(best_tile->type) ? SLOPE_TOLERANCE : FLAT_TOLERANCE;

        if (best_penetration >= -tolerance) {
            impact_vy = e->vy;
            did_land = true;

            e->position.y -= best_penetration;
            e->vy = 0.0f;
            e->grounded = true;
        }
        else if (best_penetration > -max_snap_down - tolerance) {
            impact_vy = e->vy;
            did_land = true;

            e->position.y += (-best_penetration);
            e->vy = 0.0f;
            e->grounded = true;
        }
        else {
            e->grounded = false;
        }
    } else {
        // Rising fast → do not ground
        e->grounded = false;
    }

    // --- Handle crumble / respawn tiles ---
    if (e->grounded && did_land && best_tile && is_flat_ground(best_tile->type)) {

        float speed = fabsf(e->vx);
        bool should_crack = false;

        if (best_tile->type == TILE_CRUMBLE && best_tile->state == 0) {
            if (speed > CRUMBLE_RUN_THRESHOLD ||
                impact_vy > CRUMBLE_LANDING_THRESHOLD) {
                should_crack = true;
                }
        }

        if (best_tile->type == TILE_RESPAWN && best_tile->state == 0) {
            if (speed > RESPAWN_RUN_THRESHOLD ||
                impact_vy > RESPAWN_LANDING_THRESHOLD) {
                should_crack = true;
                }
        }

        if (should_crack) {
            best_tile->state = 1;
            best_tile->timer = (best_tile->type == TILE_CRUMBLE)
            ? TILE_CRUMBLE_TIMER
            : TILE_RESPAWN_TIMER;
        }
    }
}

static void resolve_horizontal_collisions(ShaiaGame* game, Entity* e) {

    ShaiaTileMap* map = &game->tilemap;

    int tx_left   = (int)(e->position.x / TILE_SIZE);
    int tx_right  = (int)((e->position.x + e->position.width  - 1) / TILE_SIZE);
    int ty_top    = (int)(e->position.y / TILE_SIZE);
    int ty_bottom = (int)((e->position.y + e->position.height - 1) / TILE_SIZE);

    for (int tx = tx_left; tx <= tx_right; tx++) {
        for (int ty = ty_top; ty <= ty_bottom; ty++) {

            ShaiaTile* tile = get_tile_shaia(map, tx, ty);
            if (!tile) continue;

            // Slopes NEVER block horizontally
            if (is_slope(tile->type))
                continue;

            // Only flat ground blocks
            if (!is_flat_ground(tile->type))
                continue;

            Rect tile_rect = {
                tx * TILE_SIZE,
                ty * TILE_SIZE,
                TILE_SIZE,
                TILE_SIZE
            };

            if (!rect_intersect(e->position, tile_rect))
                continue;

            // Normal horizontal resolution
            if (e->vx > 0.0f)
                e->position.x = tile_rect.x - e->position.width;
            else if (e->vx < 0.0f)
                e->position.x = tile_rect.x + tile_rect.width;

            e->vx = 0.0f;
            return;
        }
    }
}

static void resolve_vertical_collisions(ShaiaGame* game, Entity* e, float dt) {

    // Ceiling only
    if (e->vy < 0.0f) {
        float next_top = e->position.y + e->vy * dt;

        float head_left  = e->position.x + 4.0f;
        float head_right = e->position.x + e->position.width - 4.0f;

        int tx_left  = (int)(head_left  / TILE_SIZE);
        int tx_right = (int)(head_right / TILE_SIZE);
        int ty       = (int)(next_top / TILE_SIZE);

        for (int tx = tx_left; tx <= tx_right; ++tx) {
            ShaiaTile* tile = get_tile_shaia(&game->tilemap, tx, ty);
            if (!tile || !is_flat_ground(tile->type)) continue;

            float tile_bottom = ty * TILE_SIZE + TILE_SIZE;

            if (next_top < tile_bottom) {
                e->position.y = tile_bottom;
                e->vy = 0.0f;
            }
        }
    }
    // ❌ DO NOT set grounded here.
    // Floor resolver will determine grounded state.
}

static void spawn_afterimage(Entity* e) {
    if (e->afterimage_count >= 32)
        return;

    Afterimage* a = &e->afterimages[e->afterimage_count++];

    int offset = 4; // how far back in time (tune)
    int index = (e->history_index - offset + AFTERIMAGE_HISTORY) % AFTERIMAGE_HISTORY;

    a->x = e->history_x[index];
    a->y = e->history_y[index];

    a->timer = 0.20f;
    a->facing_right = e->facing_right;
    a->anim = e->current_anim;
    a->frame = e->anim_frame;
}

static bool update_shinespark_physics(ShaiaGame* game, Entity* e, float dt) {

    if (e->state != STATE_SHINESPARK)
        return false;

    e->shine_timer -= dt;
    if (e->shine_timer <= 0.0f) {
        e->state         = STATE_IDLE_SHAIA;
        e->shine_charged = false;
        e->shine_active  = false;
        e->vx = 0;
        e->vy = 0;

        // record final position
        e->history_x[e->history_index] = e->position.x;
        e->history_y[e->history_index] = e->position.y;
        e->history_index = (e->history_index + 1) % AFTERIMAGE_HISTORY;

        return true;
    }

    e->vx = e->shine_dir_x * e->shine_speed;
    e->vy = e->shine_dir_y * e->shine_speed;

    float old_x = e->position.x;
    float old_y = e->position.y;

    float target_x = old_x + e->vx * dt;
    float target_y = old_y + e->vy * dt;

    e->position.x = target_x;
    e->position.y = target_y;

    resolve_horizontal_collisions(game, e);
    resolve_vertical_collisions(game, e, dt);

    bool hit_wall = false;

    if (fabsf(e->shine_dir_x) > 0.5f &&
        fabsf(e->position.x - target_x) > 0.1f)
    {
        hit_wall = true;
    }

    if (e->shine_dir_y < -0.5f &&
        fabsf(e->position.y - target_y) > 0.1f)
    {
        hit_wall = true;
    }

    if (hit_wall) {
        e->shine_charged = false;
        e->shine_active  = false;
        e->shine_recently_crashed = 0.1f;
        play_sound("shine_crash");
        play_sound("fist_punch");

        int dir_x = 0;

        if (fabsf(e->shine_dir_x) > 0.5f) {
            dir_x = (e->shine_dir_x > 0) ? -1 : 1;
        } else {
            dir_x = (rand() % 2) ? -1 : 1;
        }

        start_heavy_hitstun(e, dir_x);

        return true;
    }

    // record history
    e->history_x[e->history_index] = e->position.x;
    e->history_y[e->history_index] = e->position.y;
    e->history_index = (e->history_index + 1) % AFTERIMAGE_HISTORY;

    return true;
}

static void apply_air_physics(ShaiaGame* game, Entity* e, float dt) {

    (void)game;

    // HITSTUN: gravity only
    if (e->state == STATE_HITSTUN_LIGHT ||
        e->state == STATE_HITSTUN_HEAVY)
    {
        e->vy += GRAVITY * dt;

        if (e->vy > MAX_FALL_SPEED)
            e->vy = MAX_FALL_SPEED;

        float max_kb =
        (e->state == STATE_HITSTUN_LIGHT) ? 160.0f : 320.0f;

        if (fabsf(e->vx) > max_kb)
            e->vx = (e->vx > 0 ? max_kb : -max_kb);

        return;
    }

    // 🪽 Normal air physics
    if (e->just_jumped) {
        e->just_jumped = false;
    }
    else if (e->vy < 0) {
        // unified input
        bool jump_held = e->input_jump;

        if (jump_held)
            e->vy += GRAVITY_JUMP_HELD * dt;
        else
            e->vy += GRAVITY_JUMP_RELEASE * dt;

        if (e->vy > -20.0f && e->vy < 0.0f)
            e->vy = 0.0f;
    }
    else {
        e->vy += GRAVITY * dt;
    }

    if (e->vy > MAX_FALL_SPEED)
        e->vy = MAX_FALL_SPEED;

    float air_accel = MOVE_SPEED * 0.6f * SHAIA_AIR_ACCEL_MULTIPLIER;

    // unified input
    bool air_left  = e->input_left;
    bool air_right = e->input_right;

    float accel_mult;
    if (e->vy < 0.0f) {
        accel_mult = AIR_RISING_ACCEL;
    } else {
        float t = e->vy / MAX_FALL_SPEED;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        accel_mult = AIR_FALLING_ACCEL_MIN +
        (AIR_FALLING_ACCEL_MAX - AIR_FALLING_ACCEL_MIN) * t;
    }

    if (air_left && e->vx > 0)
        e->vx *= AIR_REVERSE_PENALTY;

    if (air_right && e->vx < 0)
        e->vx *= AIR_REVERSE_PENALTY;

    if (air_left)
        e->vx -= air_accel * accel_mult * dt;

    if (air_right)
        e->vx += air_accel * accel_mult * dt;

    if (!air_left && !air_right)
        e->vx *= SHAIA_AIR_FRICTION;

    if (fabsf(e->vx) > SHAIA_MAX_AIR_SPEED)
        e->vx = (e->vx > 0 ? SHAIA_MAX_AIR_SPEED : -SHAIA_MAX_AIR_SPEED);
}

static float get_ground_y_at_feet(ShaiaGame* game, Entity* e) {
    ShaiaTileMap* map = &game->tilemap;

    float feet_y = e->position.y + e->position.height;

    float feet_x[3] = {
        e->position.x + 4.0f,
        e->position.x + e->position.width * 0.5f,
        e->position.x + e->position.width - 4.0f
    };

    float best = INFINITY;

    for (int i = 0; i < 3; i++) {
        float fx = feet_x[i];

        int tx = (int)floorf(fx / TILE_SIZE);
        float local_x = fx - tx * TILE_SIZE;
        int ix = (int)local_x;
        if (ix < 0)   ix = 0;
        if (ix > 31)  ix = 31;

        int base_ty = (int)floorf(feet_y / TILE_SIZE);

        for (int dy = 0; dy <= 2; dy++) {
            int ty = base_ty + dy;

            ShaiaTile* t = get_tile_shaia(map, tx, ty);
            if (!t || !is_ground(t->type))
                continue;

            float local_h = is_slope(t->type)
            ? slope_height(t->type, ix)
            : 0.0f;

            float world_y = ty * TILE_SIZE + local_h;

            if (world_y >= feet_y - MAX_STEP_UP &&
                world_y <= feet_y + MAX_SNAP_DOWN)
            {
                if (world_y < best)
                    best = world_y;
            }
        }
    }

    return (best < INFINITY - 1.0f) ? best : INFINITY;
}

static void apply_horizontal_movement(ShaiaGame* game, Entity* e, float dt) {

    // 1. Move horizontally
    e->position.x += e->vx * dt;

    // 2. Resolve walls
    resolve_horizontal_collisions(game, e);

    // 3. Gentle slope follow (NO microsteps)
    if (e->grounded && e->vy >= 0.0f) {

        float feet_y   = e->position.y + e->position.height;
        float ground_y = get_ground_y_at_feet(game, e);

        //if (ground_y != INFINITY) {
        if (!isinf(ground_y)) {

            float delta = ground_y - feet_y;

            if (delta >= -MAX_STEP_UP && delta <= MAX_SNAP_DOWN) {
                e->position.y += delta;
                e->vy = 0.0f;
            }
        }
    }
}

static void probe_walls(ShaiaGame* game, Entity* e) {
    ShaiaTileMap* map = &game->tilemap;

    const float GRACE = 3.0f;

    int tx_left_probe  = (int)((e->position.x - GRACE) / TILE_SIZE);
    int tx_right_probe = (int)((e->position.x + e->position.width + GRACE) / TILE_SIZE);

    e->wall_touch_left  = false;
    e->wall_touch_right = false;

    int ty_top    = (int)(e->position.y / TILE_SIZE);
    int ty_bottom = (int)((e->position.y + e->position.height - 1) / TILE_SIZE);

    // LEFT
    for (int ty = ty_top; ty <= ty_bottom; ty++) {
        ShaiaTile* t = get_tile_shaia(map, tx_left_probe, ty);
        if (!t) continue;
        if (!is_flat_ground(t->type)) continue;

        // Check if a slope is immediately to the right of this wall tile
        ShaiaTile* slope_right = get_tile_shaia(map, tx_left_probe + 1, ty);
        if (is_adjacent_slope_allowed(e, slope_right, tx_left_probe + 1))
            continue; // ignore wall because slope allows walking up

        e->wall_touch_left  = true;
        e->wall_jump_timer  = WALL_JUMP_INPUT_WINDOW;
        break;
    }

    // RIGHT
    for (int ty = ty_top; ty <= ty_bottom; ty++) {
        ShaiaTile* t = get_tile_shaia(map, tx_right_probe, ty);
        if (!t) continue;
        if (!is_flat_ground(t->type)) continue;

        // Check if a slope is immediately to the left of this wall tile
        ShaiaTile* slope_left = get_tile_shaia(map, tx_right_probe - 1, ty);
        if (is_adjacent_slope_allowed(e, slope_left, tx_right_probe - 1))
            continue; // ignore wall because slope allows walking up

        e->wall_touch_right = true;
        e->wall_jump_timer  = WALL_JUMP_INPUT_WINDOW;
        break;
    }
}

static void apply_vertical_movement(ShaiaGame* game, Entity* e, float dt) {

    e->position.y += e->vy * dt;
    resolve_vertical_collisions(game, e, dt);
    resolve_floor(game, e);
}

static void handle_landing_logic(Entity* e, float prev_vy, bool was_grounded) {

    if (!e->grounded && was_grounded)
        e->vx *= GROUND_AIR_VX_SMOOTH;

    if (e->grounded && !was_grounded) {

        e->landing_timer = 0.18f;

        if (prev_vy > SOFT_LAND_VY_THRESHOLD)
            e->vx *= SOFT_LAND_DAMPING;

        if (e->state == STATE_HITSTUN_HEAVY) {
            e->vy = 0.0f;
            e->vx *= 0.4f;
        }
    }
}

static void handle_fall_death(ShaiaGame* game, Entity* e, float dt, float level_height_px) {

    (void)game;

    if (e->position.y > level_height_px - e->position.height) {
        e->position.y = level_height_px - e->position.height;
        e->vy = 0.0f;
    }

    if (!e->grounded && e->position.y > level_height_px) {
        e->fall_timer += dt;

        if (e->fall_timer > 0.111f) {
            if (e->state != STATE_DEATH) {
                e->state = STATE_DEATH;
                e->death_timer = 0.0f;
                play_sound("crit");
            }
        }
    } else {
        e->fall_timer = 0.0f;
    }
}

static void apply_ground_friction(Entity* e) {
    if (e->state != STATE_WALK &&
        e->state != STATE_RUN &&
        e->state != STATE_ATTACK &&
        e->state != STATE_HITSTUN &&
        e->state != STATE_SHINESPARK &&
        e->state != STATE_GUARD_DASH)
    {
        e->vx *= SHAIA_GROUND_FRICTION;
        if (fabsf(e->vx) < 1.0f)
            e->vx = 0.0f;
    }
}

static void update_afterimages(Entity* e, float dt) {

    if (e->speed_booster_active) {
        e->shine_afterimage_timer -= dt;
        if (e->shine_afterimage_timer <= 0.0f) {
            spawn_afterimage(e);
            e->shine_afterimage_timer = 0.06f;
        }
    }

    e->history_x[e->history_index] = e->position.x;
    e->history_y[e->history_index] = e->position.y;
    e->history_index = (e->history_index + 1) % AFTERIMAGE_HISTORY;
}

// 👯 COLLISION ENTITY
static void update_invulnerability(Entity* e, float dt) {
    if (e->invulnerable) {
        e->invuln_timer -= dt;
        if (e->invuln_timer <= 0.0f) {
            e->invulnerable = false;
        }
    }
}

// 👯 COLLISION ENTITY
static void update_entity_collision_mode(Entity* e) {

    const float RUN_THRESHOLD = MOVE_SPEED * 1.4f; // tune

    // 1) Invulnerability always wins
    if (e->invulnerable) {
        e->ignore_entity_collision = true;
        return;
    }

    // 2) 🛡️💥 Guard dash: ALWAYS collide with enemies
    if (e->state == STATE_GUARD_DASH) {
        e->ignore_entity_collision = false;
        return;
    }

    // 3) Speed-based ignore (run / speed booster / shinespark)
    if (fabsf(e->vx) >= RUN_THRESHOLD || e->speed_booster_active || e->shine_active) {
        e->ignore_entity_collision = true;
    } else {
        e->ignore_entity_collision = false;
    }
}

static void shaia_update_collision_box_for_state(Entity* e) {
    float base_w = e->base_collision_width;
    float base_h = e->base_collision_height;

    // Current bottom (world Y of feet)
    float bottom = e->position.y + e->position.height;

    float new_w = base_w;
    float new_h = base_h;

    // CROUCH / GUARD-CROUCH / TRANSITION
    if (e->state == STATE_CROUCH ||
        e->state == STATE_CROUCH_TO_IDLE ||
        e->state == STATE_GUARD_CROUCH)
    {
        new_h = base_h * SHAIA_CROUCH_HEIGHT_SCALE;   // 55% height

        e->position.height = new_h;
        e->position.width  = new_w;

        // Keep feet on the ground
        e->position.y = bottom - new_h;
        return;
    }

    // DEATH (lying)
    if (e->state == STATE_DEATH)
    {
        new_h = base_h * SHAIA_CROUCH_HEIGHT_SCALE;

        e->position.height = new_h;
        e->position.width  = new_w;

        // Keep bottom consistent
        e->position.y = bottom - new_h;
        return;
    }

    // DEFAULT (standing etc.) → restore base
    e->position.width  = base_w;
    e->position.height = base_h;

    // Keep bottom consistent when restoring
    e->position.y = bottom - base_h;
}

// 🧱 TILE PHYSICS
void update_physics(ShaiaGame* game, float dt) {

    float level_height_px = game->tilemap.height * TILE_SIZE;

    for (int i = 0; i < game->entity_count; i++) {

        Entity* e = &game->entities[i];

        // 🤼 tune collision box based on state (crouch, death, etc.)
        shaia_update_collision_box_for_state(e);

        if (e->shine_recently_crashed > 0.0f)
            e->shine_recently_crashed -= dt;

        if (e->hitstop_timer > 0)
            continue;

        update_invulnerability(e, dt);
        update_entity_collision_mode(e);

        // 🎇 SHINESPARK
        if (update_shinespark_physics(game, e, dt))
            continue;

        float prev_vy      = e->vy;
        bool  was_grounded = e->grounded;

        // Reset wall flags
        e->wall_touch_left  = false;
        e->wall_touch_right = false;

        if (e->wall_jump_timer > 0.0f)
            e->wall_jump_timer -= dt;

        // 🏋️ AIR PHYSICS
        if (!e->grounded)
            apply_air_physics(game, e, dt);

        // 🏋️ X movement
        apply_horizontal_movement(game, e, dt);

        // 🧱 Wall probes
        probe_walls(game, e);

        // 🏋️ Y movement
        apply_vertical_movement(game, e, dt);

        // 🏋️ Landing logic
        handle_landing_logic(e, prev_vy, was_grounded);

        // 🕳️ Fall death
        handle_fall_death(game, e, dt, level_height_px);

        // 🏋️ Ground friction
        if (e->grounded)
            apply_ground_friction(e);

        // 🎇 Afterimages
        update_afterimages(e, dt);
    }
}

// 👯 COLLISION ENTITY
void ensure_not_inside_entities(ShaiaGame* game, Entity* p) {

    if (!p->is_player)
        return;

    if (p->ignore_entity_collision)
        return;

    Rect p_box = p->position;

    float total_push = 0.0f;
    const float MAX_TOTAL_PUSH = 8.0f; // same as soft collision

    for (int i = 0; i < game->entity_count; i++) {

        Entity* e = &game->entities[i];
        if (e == p) continue;
        if (e->is_player) continue;

        Rect e_box = e->position;

        if (!rect_intersect(p_box, e_box))
            continue;

        float left_pen  = (p_box.x + p_box.width) - e_box.x;
        float right_pen = (e_box.x + e_box.width) - p_box.x;

        if (left_pen <= 0 || right_pen <= 0)
            continue;

        float push = (left_pen < right_pen) ? left_pen : right_pen;

        const float SKIN = 0.5f;
        if (push <= SKIN)
            continue;

        float raw_move = push - SKIN;

        float remaining = MAX_TOTAL_PUSH - total_push;
        if (remaining <= 0.0f)
            break;

        if (raw_move > remaining)
            raw_move = remaining;

        // Strong resistance: player only moves a fraction of the correction
        const float RESISTANCE = 0.1f;   // 10% of normal push
        float move = raw_move * RESISTANCE;

        if (move <= 0.0f)
            continue;

        total_push += move;

        if (left_pen < right_pen)
            p->position.x -= move;
        else
            p->position.x += move;

        p_box = p->position;
    }
}

// 👯 COLLISION ENTITY
static float resolve_player_vs_enemy(Entity* p, Rect p_box, Rect e_box, float remaining_push) {

    float left_pen  = (p_box.x + p_box.width) - e_box.x;
    float right_pen = (e_box.x + e_box.width) - p_box.x;

    // No overlap or invalid values
    if (left_pen <= 0.0f || right_pen <= 0.0f)
        return 0.0f;

    float push = (left_pen < right_pen) ? left_pen : right_pen;

    // Tiny skin to avoid jitter
    const float SKIN = 0.5f;
    if (push <= SKIN)
        return 0.0f;

    float raw_move = push - SKIN;

    // Clamp by remaining per-frame budget (in world units)
    if (raw_move > remaining_push)
        raw_move = remaining_push;

    if (raw_move <= 0.0f)
        return 0.0f;

    // Strong resistance: player only moves a fraction of the correction
    const float RESISTANCE = 0.1f;   // 10% of normal push
    float move = raw_move * RESISTANCE;

    if (move <= 0.0f)
        return 0.0f;

    // Apply movement
    if (left_pen < right_pen) {
        // Enemy is to the right → push player left
        p->position.x -= move;
        if (p->vx > 0.0f) p->vx *= 0.1f;   // heavy damping instead of hard zero
    } else {
        // Enemy is to the left → push player right
        p->position.x += move;
        if (p->vx < 0.0f) p->vx *= 0.1f;
    }

    return move; // actual displacement applied this frame
}

// 👯 COLLISION ENTITY
void handle_entity_physical_collisions(ShaiaGame* game) {
    // We only apply soft-collision to the player
    for (int i = 0; i < game->entity_count; i++) {

        Entity* a = &game->entities[i];
        if (!a->is_player)
            continue;

        if (a->ignore_entity_collision)
            continue;

        Rect a_box = a->position;

        // Per-frame push budget (world units)
        float total_push = 0.0f;
        const float MAX_TOTAL_PUSH = 8.0f;   // tune

        for (int j = 0; j < game->entity_count; j++) {
            if (i == j) continue;

            Entity* b = &game->entities[j];
            if (b->is_player) continue; // only collide with enemies

            Rect b_box = b->position;

            if (!rect_intersect(a_box, b_box))
                continue;

            float remaining = MAX_TOTAL_PUSH - total_push;
            if (remaining <= 0.0f)
                break; // no more correction allowed this frame

            float moved = resolve_player_vs_enemy(a, a_box, b_box, remaining);

            if (moved > 0.0f) {
                total_push += moved;
                a_box = a->position; // update box
            }
        }
    }
}

// 💥 COLLISION; hurtbox‑based combat system
static void shaia_update_hurtboxes_for_state(Entity* e) {
    // Always start from base (no accumulation)
    Rect up = e->base_hurtbox_upper_rel;
    Rect lo = e->base_hurtbox_lower_rel;

    float total_h = up.height + lo.height;

    // CROUCH / GUARD-CROUCH / TRANSITION
    if (e->state == STATE_CROUCH ||
        e->state == STATE_CROUCH_TO_IDLE ||
        e->state == STATE_GUARD_CROUCH)
    {
        float scale = SHAIA_CROUCH_HEIGHT_SCALE; // shrink to 55%

        float new_total = total_h * scale;

        float ratio_up = up.height / total_h;
        float ratio_lo = lo.height / total_h;

        // Scale heights
        up.height = new_total * ratio_up;
        lo.height = new_total * ratio_lo;

        // ⭐ Re-stack lower hurtbox directly under upper hurtbox
        lo.y = up.y + up.height;

        e->hurtbox_upper_rel = up;
        e->hurtbox_lower_rel = lo;
        return;
    }

    // DEATH
    if (e->state == STATE_DEATH)
    {
        float scale = SHAIA_CROUCH_HEIGHT_SCALE;

        float new_total = total_h * scale;

        float ratio_up = up.height / total_h;
        float ratio_lo = lo.height / total_h;

        up.height = new_total * ratio_up;
        lo.height = new_total * ratio_lo;

        // ⭐ Same stacking logic
        lo.y = up.y + up.height;

        e->hurtbox_upper_rel = up;
        e->hurtbox_lower_rel = lo;
        return;
    }

    // DEFAULT (standing)
    e->hurtbox_upper_rel = up;
    e->hurtbox_lower_rel = lo;
}

void shaia_update_hurtboxes_for_state_all_entities(ShaiaGame* game) {

    for (int i = 0; i < game->entity_count; i++)
    {
        Entity* e = &game->entities[i];

        // If an attack is active, its per-frame hurtboxes override state ones
        if (shaia_has_attack(e))
            continue;

        shaia_update_hurtboxes_for_state(e);
    }
}

void handle_collisions(ShaiaGame* game) {
    for (int i = 0; i < game->entity_count; i++) {
        Entity* e = &game->entities[i];

        if (!shaia_has_attack(e) ||
            e->hitbox_rel.width  <= 0 ||
            e->hitbox_rel.height <= 0)
        {
            continue;
        }

        Rect e_hit = get_world_rect(e->position, e->hitbox_rel);

        for (int j = 0; j < game->entity_count; j++) {
            if (i == j) continue;

            Entity* other = &game->entities[j];
            if (other->state == STATE_DEATH) continue;

            // HURTBOXES
            Rect upper = get_world_rect(other->position, other->hurtbox_upper_rel);
            Rect lower = get_world_rect(other->position, other->hurtbox_lower_rel);

            bool hit_upper = rect_intersect(e_hit, upper);
            bool hit_lower = rect_intersect(e_hit, lower);

            if (hit_upper || hit_lower) {
                shaia_apply_attack_hit(game, e, other, hit_upper ? HURT_UPPER : HURT_LOWER);
            }
        }
    }
}

// 🚪 DOOR WARP LOGIC
// 🚪 Clear monsters, keep player at entities[0]
static void prepare_warp_preserve_player(ShaiaGame* game) {
    // 🧹 We assume players[0] already points to entities[0]
    game->entity_count = 1;   // keep only player
    game->player_count = 1;
}

// 🚪 CENTER WARP (portcullis)
static void warp_to_stage_center(ShaiaGame* game, int new_stage) {

    Entity* p = game->players[0];

    game->current_stage = new_stage;
    load_stage_backgrounds(game, new_stage);

    prepare_warp_preserve_player(game);

    shaia_build_tilemap_for_stage(game);

    const ShaiaMapData* map = shaia_load_stage(new_stage);

    if (!map) {
        p->position.x = WINDOW_WIDTH  * 0.5f - p->position.width  * 0.5f;
        p->position.y = WINDOW_HEIGHT * 0.5f - p->position.height * 0.5f;
    } else {
        float center_px   = map->spawn_center_tx * TILE_SIZE;
        float spawn_x_px  = center_px + PORTCULLIS_X
        + (PORTCULLIS_WIDTH * 0.5f)
        - (p->position.width * 0.5f);
        float spawn_y_px  = (map->spawn_center_ty + 1) * TILE_SIZE
        - p->position.height;

        p->position.x = spawn_x_px;
        p->position.y = spawn_y_px;
    }

    float level_width_px = game->tilemap.width * TILE_SIZE;

    game->camera.x = p->position.x + p->position.width * 0.5f - WINDOW_WIDTH * 0.5f;
    if (game->camera.x < 0) game->camera.x = 0;

    float max_cam_x = level_width_px - WINDOW_WIDTH;
    if (game->camera.x > max_cam_x) game->camera.x = max_cam_x;

    game->camera.y        = 0.0f;

    game->camera.target_x = 0.0f;
    game->camera.target_y = 0.0f;

    game->door_cooldown    = 0.3f;
    game->door_lock_active = true;

    reset_afterimage_history(p);
}

// 🚪 LEFT DOOR → previous stage (spawn at RIGHT door of new stage)
static void warp_to_stage_left(ShaiaGame* game, int new_stage) {

    Entity* p = game->players[0];

    game->current_stage = new_stage;
    load_stage_backgrounds(game, new_stage);

    prepare_warp_preserve_player(game);

    shaia_build_tilemap_for_stage(game);

    const ShaiaMapData* map = shaia_load_stage(new_stage);

    if (!map) {
        p->position.x = WINDOW_WIDTH  * 0.5f - p->position.width  * 0.5f;
        p->position.y = WINDOW_HEIGHT * 0.5f - p->position.height * 0.5f;
    } else {
        float spawn_x_px = map->spawn_right_tx * TILE_SIZE;
        float spawn_y_px = (map->spawn_right_ty + 1) * TILE_SIZE - p->position.height;

        p->position.x = spawn_x_px;
        p->position.y = spawn_y_px;
    }

    float level_width_px = game->tilemap.width * TILE_SIZE;

    game->camera.x = p->position.x + p->position.width * 0.5f - WINDOW_WIDTH * 0.5f;
    if (game->camera.x < 0) game->camera.x = 0;

    float max_cam_x = level_width_px - WINDOW_WIDTH;
    if (game->camera.x > max_cam_x) game->camera.x = max_cam_x;

    game->camera.y        = 0.0f;
    game->camera.target_x = 0.0f;
    game->camera.target_y = 0.0f;

    game->door_cooldown    = 0.111f;
    game->door_lock_active = true;

    reset_afterimage_history(p);
}

// 🚪 RIGHT DOOR → next stage (spawn at LEFT door of new stage)
static void warp_to_stage_right(ShaiaGame* game, int new_stage) {

    Entity* p = game->players[0];

    game->current_stage = new_stage;
    load_stage_backgrounds(game, new_stage);

    prepare_warp_preserve_player(game);

    shaia_build_tilemap_for_stage(game);

    const ShaiaMapData* map = shaia_load_stage(new_stage);

    if (!map) {
        p->position.x = WINDOW_WIDTH  * 0.5f - p->position.width  * 0.5f;
        p->position.y = WINDOW_HEIGHT * 0.5f - p->position.height * 0.5f;
    } else {
        float spawn_x_px = map->spawn_left_tx * TILE_SIZE;
        float spawn_y_px = (map->spawn_left_ty + 1) * TILE_SIZE - p->position.height;

        p->position.x = spawn_x_px;
        p->position.y = spawn_y_px;
    }

    float level_width_px = game->tilemap.width * TILE_SIZE;

    game->camera.x = p->position.x + p->position.width * 0.5f - WINDOW_WIDTH * 0.5f;
    if (game->camera.x < 0) game->camera.x = 0;

    float max_cam_x = level_width_px - WINDOW_WIDTH;
    if (game->camera.x > max_cam_x) game->camera.x = max_cam_x;

    game->camera.y        = 0.0f;
    game->camera.target_x = 0.0f;
    game->camera.target_y = 0.0f;

    game->door_cooldown    = 0.111f;
    game->door_lock_active = true;

    reset_afterimage_history(p);
}

static void relaunch_shinespark(Entity* p, float dir_x, float dir_y, float speed) {
    p->position.y -= 8.0f;
    p->grounded = false;

    p->state        = STATE_SHINESPARK;
    p->shine_active = true;

    p->shine_dir_x  = dir_x;
    p->shine_dir_y  = dir_y;
    p->shine_speed  = speed;

    p->vx = dir_x * speed;
    p->vy = dir_y * speed;

    p->shine_afterimage_timer = 0.05f;
    p->shine_recently_crashed = 0.0f;
}

static bool is_in_portcullis_trigger(ShaiaGame* game, Entity* p) {
    if (game->current_stage != DUNGEON_STAGE_001 &&
        game->current_stage != FOREST_STAGE_000)
        return false;

    const ShaiaMapData* map = shaia_load_stage(game->current_stage);

    float center_px    = map->spawn_center_tx * TILE_SIZE;
    float port_x_world = center_px + PORTCULLIS_X;
    float port_y_world = PORTCULLIS_Y;

    Rect trig = {
        port_x_world,
        port_y_world + PORTCULLIS_HEIGHT,
        PORTCULLIS_WIDTH,
        PORTCULLIS_TRIGGER_HEIGHT
    };

    return rect_intersect(p->position, trig);
}

static bool update_portcullis(
    ShaiaGame* game, Entity* p, float dt,
    bool up, bool was_shinesparking,
    float spark_dir_x, float spark_dir_y, float spark_speed) {

    bool in_trigger = is_in_portcullis_trigger(game, p);

    if (!in_trigger) {
        // Close if inactive
        if (!game->portcullis_active) {
            game->portcullis_progress -= dt / PORTCULLIS_OPEN_TIME;
            if (game->portcullis_progress < 0.0f)
                game->portcullis_progress = 0.0f;
        }
        game->portcullis_active = false;
        return false;
    }

    // Trigger active
    if (game->door_cooldown > 0.0f)
        return true;

    game->portcullis_active = true;

    float old_progress = game->portcullis_progress;

    // 🚪 Opening / closing
    if (up && p->grounded) {
        game->portcullis_progress += dt / PORTCULLIS_OPEN_TIME;
        if (game->portcullis_progress > 1.0f)
            game->portcullis_progress = 1.0f;
    } else {
        game->portcullis_progress -= dt / PORTCULLIS_OPEN_TIME;
        if (game->portcullis_progress < 0.0f)
            game->portcullis_progress = 0.0f;
    }

    // Sound
    //if (game->portcullis_progress != old_progress) {
    if (!float_equal(game->portcullis_progress, old_progress)) {

        game->portcullis_sound_timer += dt;
        if (game->portcullis_sound_timer >= 0.10f) {
            if (up && p->grounded && game->portcullis_progress < 1.0f)
                play_sound("slash_sound");
            else if (!up && game->portcullis_progress > 0.0f)
                play_sound("slash_sound");

            game->portcullis_sound_timer = 0.0f;
        }
    } else {
        game->portcullis_sound_timer = 0.0f;
    }

    if (game->portcullis_warp_cooldown > 0.0f)
        return true; // still inside trigger, but warp blocked

    // Fully open → warp
    if (game->portcullis_progress >= 1.0f) {

        int from = game->current_stage;
        int to   = from;

        if (from == DUNGEON_STAGE_001)      to = FOREST_STAGE_000;
        else if (from == FOREST_STAGE_000)  to = DUNGEON_STAGE_001;

        if (to != from) {
            printf("[PORTCULLIS] Warp Stage %d → %d\n", from, to);

            warp_to_stage_center(game, to);

            game->portcullis_warp_cooldown = 2.0f;

            if (was_shinesparking) {
                Entity* p2 = game->players[0];
                relaunch_shinespark(p2, spark_dir_x, spark_dir_y, spark_speed);
            }
        }
    }

    return true; // handled
}

static bool is_near_any_door(float center_x, float level_width_px) {

    const float LEFT_X  = LEFT_DOOR_X;
    const float RIGHT_X = level_width_px - LEFT_DOOR_X;

    // 🚪 Same distance used in original code
    const float EXIT_DIST = DOOR_EXIT_DISTANCE;

    bool near_left  = fabsf(center_x - LEFT_X)  < EXIT_DIST;
    bool near_right = fabsf(center_x - RIGHT_X) < EXIT_DIST;

    return near_left || near_right;
}

static bool try_warp_left(
    ShaiaGame* game, Entity* p,
    float center_x,
    float spark_dir_x, float spark_dir_y, float spark_speed,
    bool was_shinesparking) {

    const float TRIGGER_DIST = 80.0f;

    if (fabsf(center_x - LEFT_DOOR_X) >= TRIGGER_DIST)
        return false;

    // 🚪 Stage 0 → death
    if (game->current_stage == 0) {
        p->state = STATE_DEATH;
        return true;
    }

    int to = game->current_stage - 1;

    printf("[DOOR] Warp LEFT: Stage %d → %d\n",
           game->current_stage, to);

    warp_to_stage_left(game, to);

    if (was_shinesparking) {
        Entity* p2 = game->players[0];
        relaunch_shinespark(p2, spark_dir_x, spark_dir_y, spark_speed);
    }

    return true;
}

static bool try_warp_right(
    ShaiaGame* game, Entity* p,
    float center_x,
    float spark_dir_x, float spark_dir_y, float spark_speed,
    bool was_shinesparking) {

    (void)p; // 🚪 explicitly mark unused

    const float TRIGGER_DIST = 80.0f;

    float level_width_px = game->tilemap.width * TILE_SIZE;
    float RIGHT_DOOR_X = level_width_px - LEFT_DOOR_X;

    if (fabsf(center_x - RIGHT_DOOR_X) >= TRIGGER_DIST)
        return false;

    if (game->current_stage == 255)
        return true; // can't go further

    int to = game->current_stage + 1;

    printf("[DOOR] Warp RIGHT: Stage %d → %d\n",
           game->current_stage, to);

    warp_to_stage_right(game, to);

    if (was_shinesparking) {
        Entity* p2 = game->players[0];
        relaunch_shinespark(p2, spark_dir_x, spark_dir_y, spark_speed);
    }

    return true;
}

void update_doors(ShaiaGame* game) {

    Entity* p = game->players[0];
    float dt = g_frame_time.delta_s;

    float level_width_px = game->tilemap.width * TILE_SIZE;
    float center_x = p->position.x + p->position.width * 0.5f;

    bool up = game->keyboard_state[SDL_SCANCODE_UP] ||
    game->keyboard_state[SDL_SCANCODE_W];

    if (game->door_cooldown > 0.0f)
        game->door_cooldown -= dt;

    if (game->portcullis_warp_cooldown > 0.0f)
        game->portcullis_warp_cooldown -= dt;

    // Shinespark preservation
    bool was_shinesparking =
    (p->state == STATE_SHINESPARK) ||
    (p->shine_recently_crashed > 0.0f);

    float spark_dir_x = p->shine_dir_x;
    float spark_dir_y = p->shine_dir_y;
    float spark_speed = p->shine_speed;

    // 🚪 Portcullis
    if (update_portcullis(game, p, dt, up,
        was_shinesparking,
        spark_dir_x, spark_dir_y, spark_speed))
        return;

    // 🚪 Door lock
    if (game->door_lock_active) {
        if (!is_near_any_door(center_x, level_width_px))
            game->door_lock_active = false;
        return;
    }

    if (game->door_cooldown > 0.0f)
        return;

    // 🚪 Left door
    if (try_warp_left(game, p, center_x,
        spark_dir_x, spark_dir_y, spark_speed,
        was_shinesparking))
        return;

    // 🚪 Right door
    if (try_warp_right(game, p, center_x,
        spark_dir_x, spark_dir_y, spark_speed,
        was_shinesparking))
        return;
}

void update_camera(ShaiaGame* game, float dt) {

    (void)dt;

    Entity* p = game->players[0];

    // 📷 HORIZONTAL CAMERA
    float target_x =
    p->position.x + p->position.width * 0.5f - WINDOW_WIDTH * 0.5f;

    float lerp_x = 0.15f;
    game->camera.x += (target_x - game->camera.x) * lerp_x;

    // Clamp X
    float max_cam_x = game->tilemap.width * TILE_SIZE - WINDOW_WIDTH;
    if (max_cam_x < 0) max_cam_x = 0;

    if (game->camera.x < 0) game->camera.x = 0;
    if (game->camera.x > max_cam_x) game->camera.x = max_cam_x;

    //  VERTICAL CAMERA (only if map is tall enough)
    float max_cam_y = game->tilemap.height * TILE_SIZE - WINDOW_HEIGHT;

    if (max_cam_y <= TILE_SIZE) {
        game->camera.y = 0.0f;
        return;
    }

    // Player center Y
    float player_center_y =
    p->position.y + p->position.height * 0.5f;

    // Vertical bias: keep player slightly below screen center
    float vertical_bias = 0.40f;

    float target_y =
    player_center_y - WINDOW_HEIGHT * vertical_bias;

    // Base camera smoothing
    float lerp_y = 0.10f;

    // Override for Shinespark
    if (p->state == STATE_SHINESPARK)
        lerp_x = lerp_y = 0.45f;   // fast camera

    // 📷 BOOST CAMERA SPEED WHEN FALLING FAST
    if (p->vy > 300.0f) lerp_y = 0.25f;   // moderate fall
    if (p->vy > 600.0f) lerp_y = 0.40f;   // very fast fall

    game->camera.y += (target_y - game->camera.y) * lerp_y;

    // Clamp Y
    if (max_cam_y < 0) max_cam_y = 0;

    if (game->camera.y < 0) game->camera.y = 0;
    if (game->camera.y > max_cam_y) game->camera.y = max_cam_y;
}

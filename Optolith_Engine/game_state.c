
//  game_state.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "game_state.h"
#include "WurmMenuState.h"
#include "chess_intro_state.h"
#include "combat_menu.h"
#include "frame_time.h"
#include "movement.h"
#include "music.h"
#include "shop_data.h"
#include "log.h"
#include "SDL.h"
#include "rules.h"
#include "shop_data.h"
#include "armour_menu.h"
#include "equip_menu.h"
#include "combat_menu.h"
#include "item.h"
#include "magic.h"
#include "affiliation.h"
#include "memguard.h"
#include "projectile.h"
#include "monster.h"

#include "wurm_game.h"
#include "wurm_intro_state.h"
#include "MetzlerGameState.h"

enum {  SOUND_RADIUS_TILES     =  8  };

static GameState* current_game_state = NULL;

extern Item* potion_items[];

void spawn_test_chest(GameState* state, int tx, int ty) {
    LootContainer* chest = NULL;

    for (int i = 0; i < MAX_LOOT_CONTAINERS; i++) {
        if (!state->loot_containers[i].active) {
            chest = &state->loot_containers[i];
            break;
        }
    }

    if (!chest) {
        printf("⚠️ No free chest slots available!\n");
        return;
    }

    memset(chest, 0, sizeof(LootContainer));
    chest->active = true;
    chest->type = LOOT_TYPE_CHEST;
    chest->pos.x = tx;
    chest->pos.y = ty;
    chest->is_open = false;
    chest->is_static = true;
    chest->has_collision = true;
    chest->terrain_context = TERRAIN_HILL;

    if (potion_items[0]) {
        chest->item = *potion_items[0];
    }

    printf("🧪 LootContainer chest spawned at (%d, %d)\n", tx, ty);

    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (npc->active) continue;

        memset(npc, 0, sizeof(InteractableNPC));
        npc->active = true;
        npc->type = INTERACTABLE_CONTAINER;

        npc->npc.position.x = tx * TILE_SIZE;
        npc->npc.position.y = ty * TILE_SIZE;

        npc->unit.movement = calloc(1, sizeof(Movement));
        movement_init(npc->unit.movement, tx, ty, NULL, NULL);
        npc->unit.movement->owner = &npc->unit;
        npc->unit.movement->mode = MOVE_MODE_DEFAULT;
        npc->unit.movement->render_x = tx * TILE_SIZE;
        npc->unit.movement->render_y = ty * TILE_SIZE;
        npc->unit.movement->target_x = tx * TILE_SIZE;
        npc->unit.movement->target_y = ty * TILE_SIZE;
        npc->unit.owns_movement = true;

        Kaempfer* chest_k = malloc(sizeof(Kaempfer));
        memset(chest_k, 0, sizeof(Kaempfer));

        chest_k->id = 192 + (chest - state->loot_containers);
        chest_k->active = true;
        chest_k->faction = FACTION_NEUTRAL;
        chest_k->alignment = ALIGNMENT_TRUE_NEUTRAL;
        init_affiliation_matrix(chest_k->affiliations, SPECIES_ROBOT);
        apply_alignment_bias(chest_k->affiliations, chest_k->alignment);

        chest_k->name = strdup("TEST CHEST");
        chest_k->owns_name = true;
        chest_k->owns_self = true;

        npc->unit.kaempfer_ptr = chest_k;
        npc->unit.owns_kaempfer = true;

        npc->npc.position.x = npc->unit.movement->logical_x * TILE_SIZE;
        npc->npc.position.y = npc->unit.movement->logical_y * TILE_SIZE;

        npc->interacted = false;

        if (potion_items[0]) {
            npc->inventory[0] = *potion_items[0];
            npc->inventory_count = 1;
        }

        break;
    }

    int active_count = 0;
    for (int i = 0; i < MAX_LOOT_CONTAINERS; i++) {
        if (state->loot_containers[i].active) active_count++;
    }
    state->loot_container_count = active_count;
}

void spawn_game_console(GameState* state, int tx, int ty) {
    LootContainer* chest = NULL;

    for (int i = 0; i < MAX_LOOT_CONTAINERS; i++) {
        if (!state->loot_containers[i].active) {
            chest = &state->loot_containers[i];
            break;
        }
    }

    if (!chest) {
        printf("💾 No free cartridge slots available!\n");
        return;
    }

    memset(chest, 0, sizeof(LootContainer));
    chest->active = true;
    chest->type = LOOT_TYPE_GAME_CONSOLE;
    chest->pos.x = tx;
    chest->pos.y = ty;
    chest->is_open = false;
    chest->is_static = true;
    chest->has_collision = true;
    chest->terrain_context = TERRAIN_HILL;

    // Find Hyperwurm Cartridge in potion_items
    int count = get_potion_inventory_count();

    for (int i = 0; i < count; i++) {
        if (potion_items[i] && potion_items[i]->type == ITEM_TYPE_CARTRIDGE) {
            chest->item = *potion_items[i];
            break;
        }
    }

    printf("🎮 Game Console spawned at (%d, %d)\n", tx, ty);

    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (npc->active) continue;

        memset(npc, 0, sizeof(InteractableNPC));
        npc->active = true;
        npc->type = INTERACTABLE_CONTAINER;

        npc->npc.position.x = tx * TILE_SIZE;
        npc->npc.position.y = ty * TILE_SIZE;

        npc->unit.movement = calloc(1, sizeof(Movement));
        movement_init(npc->unit.movement, tx, ty, NULL, NULL);
        npc->unit.movement->owner = &npc->unit;
        npc->unit.movement->mode = MOVE_MODE_DEFAULT;
        npc->unit.movement->render_x = tx * TILE_SIZE;
        npc->unit.movement->render_y = ty * TILE_SIZE;
        npc->unit.movement->target_x = tx * TILE_SIZE;
        npc->unit.movement->target_y = tx * TILE_SIZE;
        npc->unit.owns_movement = true;

        Kaempfer* chest_k = malloc(sizeof(Kaempfer));
        memset(chest_k, 0, sizeof(Kaempfer));

        chest_k->id = 192 + (chest - state->loot_containers);
        chest_k->active = true;
        chest_k->faction = FACTION_NEUTRAL;
        chest_k->alignment = ALIGNMENT_TRUE_NEUTRAL;
        init_affiliation_matrix(chest_k->affiliations, SPECIES_ROBOT);
        apply_alignment_bias(chest_k->affiliations, chest_k->alignment);

        chest_k->name = strdup("GAME CONSOLE");
        chest_k->owns_name = true;
        chest_k->owns_self = true;

        npc->unit.kaempfer_ptr = chest_k;
        npc->unit.owns_kaempfer = true;

        npc->npc.position.x = npc->unit.movement->logical_x * TILE_SIZE;
        npc->npc.position.y = npc->unit.movement->logical_y * TILE_SIZE;

        npc->interacted = false;

        int inv_count = get_potion_inventory_count();

        for (int k = 0; k < inv_count; k++) {
            if (potion_items[k] && potion_items[k]->type == ITEM_TYPE_CARTRIDGE) {
                npc->inventory[0] = *potion_items[k];
                npc->inventory_count = 1;
                break;
            }
        }

        break;
    }

    int active_count = 0;
    for (int i = 0; i < MAX_LOOT_CONTAINERS; i++) {
        if (state->loot_containers[i].active) active_count++;
    }
    state->loot_container_count = active_count;
}

void spawn_chess_table(GameState* state, int tx, int ty) {
    // 1. Allocate LootContainer slot
    LootContainer* table = NULL;

    for (int i = 0; i < MAX_LOOT_CONTAINERS; i++) {
        if (!state->loot_containers[i].active) {
            table = &state->loot_containers[i];
            break;
        }
    }

    if (!table) {
        printf("⚠️ No free loot container slots for chess table!\n");
        return;
    }

    memset(table, 0, sizeof(LootContainer));
    table->active = true;
    table->type = LOOT_TYPE_CHESS_TABLE;
    table->pos.x = tx;
    table->pos.y = ty;
    table->is_open = false;
    table->is_static = true;
    table->has_collision = true;

    printf("♟️ ChessTable spawned at (%d, %d)\n", tx, ty);

    // 2. Allocate Interactable slot
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (npc->active) continue;

        memset(npc, 0, sizeof(InteractableNPC));
        npc->active = true;
        npc->type = INTERACTABLE_CONTAINER;

        // Position in world space
        npc->npc.position.x = tx * TILE_SIZE;
        npc->npc.position.y = ty * TILE_SIZE;

        // Minimal movement struct so proximity detection works
        npc->unit.movement = calloc(1, sizeof(Movement));
        movement_init(npc->unit.movement, tx, ty, NULL, NULL);
        npc->unit.movement->owner = &npc->unit;
        npc->unit.movement->mode = MOVE_MODE_DEFAULT;
        npc->unit.movement->render_x = tx * TILE_SIZE;
        npc->unit.movement->render_y = ty * TILE_SIZE;
        npc->unit.movement->target_x = tx * TILE_SIZE;
        npc->unit.movement->target_y = ty * TILE_SIZE;
        npc->unit.owns_movement = true;

        // 3. Minimal Kaempfer identity
        Kaempfer* k = calloc(1, sizeof(Kaempfer));

        if (!k) {
            printf("❌ Failed to allocate Kaempfer for chess table!\n");
            return; // or continue?
        }

        k->id = 192 + (table - state->loot_containers);  // mapping index
        k->active = true;
        k->faction = FACTION_NEUTRAL;
        k->alignment = ALIGNMENT_TRUE_NEUTRAL;

        init_affiliation_matrix(k->affiliations, SPECIES_ROBOT);
        apply_alignment_bias(k->affiliations, k->alignment);

        k->name = strdup("CHESS TABLE");
        k->owns_name = true;
        k->owns_self = true;

        npc->unit.kaempfer_ptr = k;
        npc->unit.owns_kaempfer = true;

        npc->interacted = false;

        break;
    }

    // 4. Recount active containers
    int active_count = 0;
    for (int i = 0; i < MAX_LOOT_CONTAINERS; i++) {
        if (state->loot_containers[i].active)
            active_count++;
    }
    state->loot_container_count = active_count;
}

// 8bit clamp
static inline int clamp_pan(int value) {
    if (value < 0) return 0;
    if (value > 255) return 255;
    return value;
}

int play_sound_near_player(GameState* state, int x, int y, const char* name) {
    if (!state || !name || !state->player_unit.movement) {
        SDL_Log("⚠️ play_sound_near_player: Invalid state, movement, or sound name.");
        return -1;
    }
    if (!name[0] || TILE_SIZE <= 0) return -1;

    int px = state->player_unit.movement->logical_x;
    int py = state->player_unit.movement->logical_y;
    int tx = x / TILE_SIZE;
    int ty = y / TILE_SIZE;

    int dist = abs(px - tx) + abs(py - ty);

    // Center panning for same tile
    if (dist == 0) {
        return play_sound_with_volume_and_pan(name, MIX_MAX_VOLUME / 2, 255, 255);
    }

    if (dist <= SOUND_RADIUS_TILES) {
        // Volume: near loud, far quiet (1→100%, 8→30%)
        int percent = 30 + ((SOUND_RADIUS_TILES - dist) * 10);
        if (percent > 100) percent = 100;
        int volume = (MIX_MAX_VOLUME * percent) / 100;

        // Panning based on horizontal offset
        int dx = tx - px;
        int pan = dx;
        if (pan < -SOUND_RADIUS_TILES) pan = -SOUND_RADIUS_TILES;
        if (pan >  SOUND_RADIUS_TILES) pan =  SOUND_RADIUS_TILES;

        int right = 128 + (pan * 128 / SOUND_RADIUS_TILES);
        int left  = 256 - right;

        left  = clamp_pan(left);
        right = clamp_pan(right);

        return play_sound_with_volume_and_pan(name, volume, (Uint8)left, (Uint8)right);
    }

    return -1; // too far, nothing played
}

void update_ambient_sounds(GameState* game) {

    Uint32 now = g_frame_time.ticks;

    // 🔊 Monsters
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Unit* u = &game->enemy_units[i];
        if (!u) continue;

        Kaempfer* k = u->kaempfer_ptr;
        if (!k || is_poisoned_ptr((const void*)k)) continue;

        // Dead → stop ambient
        if (!k->active || k->istTot) {
            if (k->ambientChannel >= 0) {
                Mix_FadeOutChannel(k->ambientChannel, 300);
                k->ambientChannel = -1;
            }
            continue;
        }

        if (!u->movement || is_poisoned_ptr((const void*)u->movement)) continue;

        int px = game->player_unit.movement->logical_x;
        int py = game->player_unit.movement->logical_y;
        int tx = u->movement->logical_x;
        int ty = u->movement->logical_y;
        int dist = abs(px - tx) + abs(py - ty);

        if (dist > SOUND_RADIUS_TILES) {
            if (k->ambientChannel >= 0) {
                Mix_FadeOutChannel(k->ambientChannel, 300);
                k->ambientChannel = -1;
            }
            continue;
        }

        if (k->monster_type < 0 || k->monster_type >= MONSTER_TYPE_COUNT) continue;
        const MonsterDefinition* def = get_monster_definition(k->monster_type);
        if (!def || def->ambient_sound_count <= 0) continue;

        if (k->ambientCooldownMs == 0) {
            k->ambientCooldownMs = 33000 + rng_range(&k->rng, 33000);
        }

        if (now - k->lastAmbientSoundTime >= k->ambientCooldownMs) {
            if (rng_range(&k->rng, 100) < 40) {
                int idx = rng_range(&k->rng, def->ambient_sound_count);
                const char* name = def->ambient_sounds[idx];
                if (name && !is_poisoned_ptr((const void*)name) && name[0]) {
                    int channel = play_sound_near_player(game, u->movement->render_x, u->movement->render_y, name);
                    if (channel >= 0) k->ambientChannel = channel;
                }
            }
            k->lastAmbientSoundTime = now;
            k->ambientCooldownMs = 33000 + rng_range(&k->rng, 33000);
        }
    }

    // 🔊 Bosses
    for (int i = 0; i < game->boss_count; i++) {
        BossUnit* boss = &game->bosses[i];
        if (!boss) continue;

        Unit* u = &boss->unit;
        Kaempfer* k = boss->kaempfer_ptr;
        if (!u || !k || is_poisoned_ptr((const void*)k)) continue;

        if (k->istTot) {
            if (k->ambientChannel >= 0) {
                Mix_FadeOutChannel(k->ambientChannel, 300);
                k->ambientChannel = -1;
            }
            continue;
        }

        if (!u->movement || is_poisoned_ptr((const void*)u->movement)) continue;

        int px = game->player_unit.movement->logical_x;
        int py = game->player_unit.movement->logical_y;
        int tx = u->movement->logical_x;
        int ty = u->movement->logical_y;
        int dist = abs(px - tx) + abs(py - ty);

        if (dist > SOUND_RADIUS_TILES) {
            if (k->ambientChannel >= 0) {
                Mix_FadeOutChannel(k->ambientChannel, 300);
                k->ambientChannel = -1;
            }
            continue;
        }

        const char* bossSounds[2] = { NULL, NULL };
        int bossSoundCount = 0;

        const char* kname = k->name;
        if (!kname || is_poisoned_ptr((const void*)kname)) kname = "";

        if (strcmp(kname, "Succubus") == 0) {
            bossSounds[0] = "succubus_laugh";
            bossSoundCount = 1;
        }
        else if (strcmp(kname, "Kraken") == 0) {
            bossSounds[0] = "kraken_roar";
            bossSoundCount = 1;
        }
        else if (strcmp(kname, "Shaia") == 0) {
            bossSounds[0] = "shimatta";   // 🔊
            bossSoundCount = 1;
        }

        if (bossSoundCount <= 0) continue;

        if (k->ambientCooldownMs == 0) {
            k->ambientCooldownMs = 45000 + rng_range(&k->rng, 45000);
        }

        if (now - k->lastAmbientSoundTime >= k->ambientCooldownMs) {
            if (rng_range(&k->rng, 100) < 80) {
                int idx = rng_range(&k->rng, bossSoundCount);
                const char* soundName = bossSounds[idx];
                if (soundName && soundName[0]) {
                    int channel = play_sound_near_player(game, u->movement->render_x, u->movement->render_y, soundName);
                    if (channel >= 0) k->ambientChannel = channel;
                }
            }
            k->lastAmbientSoundTime = now;
            k->ambientCooldownMs = 45000 + rng_range(&k->rng, 45000);
        }
    }

    // 🔊 Vendors / NPCs
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &game->interactables[i];
        if (!npc || !npc->active) continue;

        Unit* u = &npc->unit;
        Kaempfer* k = &npc->npc; // 🆕 use embedded Kaempfer
        if (!u->movement || is_poisoned_ptr((const void*)u->movement)) continue;

        int px = game->player_unit.movement->logical_x;
        int py = game->player_unit.movement->logical_y;
        int tx = u->movement->logical_x;
        int ty = u->movement->logical_y;
        int dist = abs(px - tx) + abs(py - ty);

        if (dist > SOUND_RADIUS_TILES) {
            if (k->ambientChannel >= 0) {
                Mix_FadeOutChannel(k->ambientChannel, 300);
                k->ambientChannel = -1;
            }
            continue;
        }

        int count = npc->ambient_sound_count;
        if (count <= 0) continue;

        if (npc->ambientCooldownMs == 0) {
            npc->ambientCooldownMs = 88000 + rng_range(&npc->rng, 88000);
        }

        if (now - npc->lastAmbientSoundTime >= npc->ambientCooldownMs) {
            if (rng_range(&npc->rng, 100) < 60) {
                int idx = rng_range(&npc->rng, count);
                const char* name = npc->ambient_sounds[idx];
                if (name && !is_poisoned_ptr((const void*)name) && name[0]) {
                    int channel = play_sound_near_player(game, u->movement->render_x, u->movement->render_y, name);
                    if (channel >= 0) k->ambientChannel = channel;
                }
            }
            npc->lastAmbientSoundTime = now;
            npc->ambientCooldownMs = 88000 + rng_range(&npc->rng, 88000);
        }
    }
}

void update_spell_slots_from_codex(GameState* state) {
    // 🧹 Step 1: Clear all spell slots
    for (int i = 0; i < MAX_SPELL_SLOTS; i++) {
        state->player->spells[i].type = SPELL_NONE;
        state->player->spells[i].name = NULL;
        state->player->spells[i].level = 0;
        state->player->spells[i].rangeMin = 0;
        state->player->spells[i].rangeMax = 0;
        state->player->spells[i].aoe_size = 0;
        state->player->spells[i].dice_type = 0;
        state->player->spells[i].has_dot = false;
        state->player->spells[i].dot_duration = 0;
        state->player->spells[i].damage_type = ST_TRAUMA;
        state->player->spells[i].friendly_fire = false;
        state->player->spells[i].targets_empty_tiles = false;
    }

    // 🔄 Step 2: Rebuild spell slots based on backpack contents
    int slot_index = 0;

    for (int i = 0; i < state->backpack_count && slot_index < MAX_SPELL_SLOTS; i++) {
        Item* item = &state->backpack[i];

        if (item->type == ITEM_TYPE_CODEX && item->unlocks_spell != SPELL_NONE) {
            Spell spell;

            switch (item->unlocks_spell) {
                case SPELL_BLAZE:
                    spell = get_blaze_definition(1);  // 🔥 Default to level 1
                    break;

                case SPELL_FREEZE:
                    spell = get_freeze_definition(1);
                    break;

                    // 🧙 Add more cases here for other Codices
                default:
                    continue;
            }

            state->player->spells[slot_index++] = spell;
        }
    }
}

GameState* game_state_create(void) {
    GameState* state = malloc(sizeof(GameState));
    if (!state) return NULL;

    memset(state, 0, sizeof(GameState));

    // 👹 Enemies array
    state->enemies = malloc(sizeof(Kaempfer) * MAX_ENEMIES);
    if (!state->enemies) {
        free(state);
        return NULL;
    }

    // 🧍 Player setup
    state->player = NULL;  // will be assigned later in main()
    state->player_unit.kaempfer_ptr = NULL;
    state->player_unit.owns_kaempfer = false;

    // 🎮 Game flags
    state->suspended = false;
    state->game_victory = false;
    state->victory_audio_triggered = false;
    state->kraken_defeated = false;

    state->facing = DOWN;
    state->last_input_direction = DOWN;
    state->menu_state = MENU_CLOSED;
    state->running = true;
    state->look_mode_page = 0;
    state->message_scroll = 0;
    state->message_scroll_locked = false;

    state->last_scroll_time = g_frame_time.ticks;
    state->last_manual_scroll_time = 0;
    state->last_move_time = 0;
    state->frame = 0;

    state->notifTimer = 0;
    strncpy(state->statusNotification, "Ready for battle!", sizeof(state->statusNotification));

    // 🎵 Music system (lean MusicState)
    memset(state->music.current_track, 0, sizeof(state->music.current_track));
    state->music.music_active = false;
    state->music.loops_remaining = 0;

    state->backpack_count = 0;

    // 🌙 Time system
    state->time_phase = get_current_phase();
    state->game_over_state_pushed = false;

    // 👹 Enemy units
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Unit* unit = &state->enemy_units[i];
        unit->movement = NULL;
        unit->sprite_sheet = NULL;
        unit->kaempfer_ptr = NULL;
    }

    // 🧑‍🤝‍🧑 Interactables
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        npc->active = false;
        npc->interacted = false;
        npc->inventory_count = 0;

        Unit* unit = &npc->unit;
        unit->movement = NULL;
        unit->sprite_sheet = NULL;
        unit->kaempfer_ptr = NULL;

        unit->anim_state = STATE_IDLE;
        unit->direction = DOWN;
        unit->current_frame = 0;
        unit->last_frame_time = g_frame_time.ticks;
        unit->frameToDraw = unit->baseSpriteIndices[DOWN];
    }

    // 🔮 Magic system
    for (int i = 0; i < SPELL_COUNT; i++) {
        state->spells[i].type = SPELL_NONE;
        state->spells[i].name = NULL;
        state->spells[i].level = 0;
        state->spells[i].rangeMin = 0;
        state->spells[i].rangeMax = 0;
        state->spells[i].aoe_size = 0;
        state->spells[i].dice_type = 0;
        state->spells[i].has_dot = false;
        state->spells[i].dot_duration = 0;
        state->spells[i].damage_type = ST_TRAUMA;
        state->spells[i].friendly_fire = false;
        state->spells[i].targets_empty_tiles = false;
    }

    state->selected_spell_effect = NULL;

    // 🛒 Vendor shop bootstrap
    reset_vendor_shop_inventory();
    init_vendor_shop_inventory();

    // 🪜 Stairs
    state->last_stair_x = -9999;
    state->last_stair_y = -9999;
    state->stair_cooldown = false;

    // 🎮 Input system
    InputManager_Init(&state->input);

    return state;
}

void set_game_state(GameState* state) {
    current_game_state = state;
}

GameState* get_game_state(void) {
    if (!current_game_state || is_poisoned_ptr(current_game_state)) {
        //fprintf(stderr, "⚠️ get_game_state: current_game_state is NULL or poisoned\n");
        return NULL;
    }
    return current_game_state;
}

void game_state_destroy(GameState* state) {
    if (!state || is_poisoned_ptr(state)) return;

    clear_all_projectiles();  // ✅ Prevent dangling weapon pointers

    // 🧍 Player
    if (!is_poisoned_ptr(&state->player_unit)) {
        free_unit(&state->player_unit);
    }
    state->player = NULL;

    // 👹 Enemies
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Unit* unit = &state->enemy_units[i];
        if (unit && !is_poisoned_ptr(unit)) {
            free_unit(unit);
        }
    }

    if (state->enemies && !is_poisoned_ptr(state->enemies)) {
        safe_free((void**)&state->enemies);
    }

    // 🧑‍🤝‍🧑 Interactables
    for (int i = 0; i < MAX_INTERACTABLES; ++i) {
        Unit* unit = &state->interactables[i].unit;
        if (unit && !is_poisoned_ptr(unit)) {
            free_unit(unit);
        }
    }

    // 🐙 Bosses — hardened cleanup
    for (int i = 0; i < MAX_BOSSES; ++i) {
        BossUnit* boss = &state->bosses[i];
        if (!boss->active) continue;

        Unit* u = &boss->unit;
        Kaempfer* k = u ? u->kaempfer_ptr : NULL;

        // 🛡️ Deep validation
        bool valid_unit = u && !is_poisoned_ptr((const void*)u);
        bool valid_kaempfer = k && !is_poisoned_ptr((const void*)k);

        if (!valid_unit || !valid_kaempfer) {
            SDL_Log("⚠️ Skipping boss cleanup at index %d — valid_unit=%d valid_kaempfer=%d owns_self=%d",
                    i, valid_unit, valid_kaempfer, valid_kaempfer ? k->owns_self : -1);
            continue;
        }

        /*
        bool owns_self_sane = valid_kaempfer && (k->owns_self == 1 || k->owns_self == 0); // BUG
        if (!valid_unit || !valid_kaempfer || !owns_self_sane) {
            SDL_Log("⚠️ Skipping boss cleanup at index %d — valid_unit=%d valid_kaempfer=%d owns_self=%d",
                    i, valid_unit, valid_kaempfer, valid_kaempfer ? k->owns_self : -1);
            continue;
        }*/

        // 🧹 Safe cleanup
        if (u->owns_kaempfer && k->owns_self == 1) {
            free_unit(u);
        } else {
            SDL_Log("⚠️ Boss unit at index %d has non-owned Kaempfer — skipping free", i);
            u->kaempfer_ptr = POISON_PTR;
            u->owns_kaempfer = false;
        }

        boss->active = false;
        boss->kaempfer_ptr = POISON_PTR;
    }

    // 🪨 Boulders
    for (int i = 0; i < MAX_BOULDERS; ++i) {
        Unit* r = &state->boulders[i].render_unit;
        if (!r || is_poisoned_ptr(r)) continue;

        if (r->owns_movement && r->movement && !is_poisoned_ptr(r->movement)) {
            safe_free((void**)&r->movement);
        } else {
            r->movement = NULL;
        }

        r->kaempfer_ptr = NULL;
    }

    // 🏠 Houses
    if (state->village_house) {
        house_destroy(state->village_house);
        state->village_house = NULL;
    }
    if (state->basement_house) {
        house_destroy(state->basement_house);
        state->basement_house = NULL;
    }
    // 🕳️ Handcrafted Cave
    if (state->cave) {
        house_destroy(state->cave);
        state->cave = NULL;
    }
    // 🕳️ Procedural Cave Levels
    for (int i = 1; i < MAX_CAVE_LEVELS; i++) {
        if (state->cave_levels[i]) {
            house_destroy(state->cave_levels[i]);
            state->cave_levels[i] = NULL;
        }
    }

    // Prevent callback from touching freed memory
    deactivate_music_system();

    log_message("GameState destroyed.");
    safe_free((void**)&state);
}

void init_combat_state(GameState* state) {
    state->combat_selected_action = ATTACK;
    state->selected_target_index = 0;
    state->target_confirm_requested = false;
    state->action_confirmed = false;
}

void trigger_error_feedback(GameState* state, const char* msg) {

    Uint32 now = g_frame_time.ticks;
    const Uint32 ERROR_FEEDBACK_COOLDOWN = 500;
    const Uint32 ERROR_REPEAT_SUPPRESSION = 1000;
    const Uint32 NOTIF_DURATION_MS = 1000;

    if (strcmp(state->lastErrorText, msg) == 0 &&
        now < state->notif_end_time &&
        now - state->last_error_feedback_time < ERROR_REPEAT_SUPPRESSION) {
        return;
        }

        if (now - state->last_error_feedback_time >= ERROR_FEEDBACK_COOLDOWN) {
            snprintf(state->statusNotification, sizeof(state->statusNotification), "%s", msg);
            snprintf(state->lastErrorText, sizeof(state->lastErrorText), "%s", msg);
            state->notif_end_time = now + NOTIF_DURATION_MS;
            play_sound("error");
            state->last_error_feedback_time = now;
        }
}

static const char* get_vendor_greeting(VendorType type) {
    switch (type) {
        case VENDOR_TYPE_WEAPON:
            return "Bourbon: Steel yourself… literally.";
        case VENDOR_TYPE_ARMOUR:
            return "Franz: Safety first, beer second!";
        case VENDOR_TYPE_ALCHEMIST:
            return "Priscilla: Trust me, it mostly heals.";
        default:
            return "???";
    }
}

static const char* get_hostile_vendor_greeting(VendorType type) {
    switch (type) {
        case VENDOR_TYPE_WEAPON:
            return "Bourbon: Time to die!";
        case VENDOR_TYPE_ARMOUR:
            return "Franz: Meet your doom!";
        case VENDOR_TYPE_ALCHEMIST:
            return "Priscilla: I’ve got poisons too, u know.";
        default:
            return "!!!";
    }
}

static const char* get_succubus_greeting(bool hostile) {
    if (hostile) {
        return "Succubus: You’ll scream beautifully.";
    } else {
        return "Succubus: I see your desires… all of them.";
    }
}

static const char* get_shaia_greeting(bool hostile) {
    if (hostile) {
        return "Shaia: Sorry, but u'r expelled. Why don't u try starting over from hell?";
    } else {
        return "Shaia: Oh? U again. Try not to embarrass urself this time...";
    }
}

void update_interactable_proximity(GameState* state) {
    int player_tx = state->player->position.x / TILE_SIZE;
    int player_ty = state->player->position.y / TILE_SIZE;

    state->active_interactable_index = -1;

    // 1. PRIORITY PASS: Vendors first
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (!npc->active || !npc->unit.movement) continue;
        if (npc->type != INTERACTABLE_VENDOR) continue;

        int npc_tx = npc->npc.position.x / TILE_SIZE;
        int npc_ty = npc->npc.position.y / TILE_SIZE;

        bool adjacent =
        (player_tx == npc_tx && abs(player_ty - npc_ty) == 1) ||
        (player_ty == npc_ty && abs(player_tx - npc_tx) == 1);

        if (!adjacent) continue;

        bool facing_npc = false;
        switch (state->facing) {
            case UP:    facing_npc = (player_tx == npc_tx && player_ty - 1 == npc_ty); break;
            case DOWN:  facing_npc = (player_tx == npc_tx && player_ty + 1 == npc_ty); break;
            case LEFT:  facing_npc = (player_ty == npc_ty && player_tx - 1 == npc_tx); break;
            case RIGHT: facing_npc = (player_ty == npc_ty && player_tx + 1 == npc_ty); break;
            default:    break;
        }

        if (!facing_npc) continue;

        // Hostile vendor special case
        bool hostile = is_hostile_to(&npc->npc, state->player);
        if (hostile) {
            if (!npc->interacted) {
                show_dialog(state, get_hostile_vendor_greeting(npc->vendor_type));
                npc->interacted = true;
            }
            state->active_interactable_index = i;
            return;
        }

        // Normal vendor
        state->active_interactable_index = i;

        if (!npc->interacted) {
            show_dialog(state, get_vendor_greeting(npc->vendor_type));
            npc->interacted = true;
        }

        return;
    }

    // 2. SECOND PASS: Containers (chests, console, chess table)
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (!npc->active || !npc->unit.movement) continue;
        if (npc->type != INTERACTABLE_CONTAINER) continue;

        int npc_tx = npc->npc.position.x / TILE_SIZE;
        int npc_ty = npc->npc.position.y / TILE_SIZE;

        bool adjacent =
        (player_tx == npc_tx && abs(player_ty - npc_ty) == 1) ||
        (player_ty == npc_ty && abs(player_tx - npc_tx) == 1);

        if (!adjacent) continue;

        bool facing_npc = false;
        switch (state->facing) {
            case UP:    facing_npc = (player_tx == npc_tx && player_ty - 1 == npc_ty); break;
            case DOWN:  facing_npc = (player_tx == npc_tx && player_ty + 1 == npc_ty); break;
            case LEFT:  facing_npc = (player_ty == npc_ty && player_tx - 1 == npc_tx); break;
            case RIGHT: facing_npc = (player_ty == npc_ty && player_tx + 1 == npc_ty); break;
            default:    break;
        }

        if (!facing_npc) continue;

        state->active_interactable_index = i;

        if (!npc->interacted) {

            bool is_console = false;
            bool is_chess_table = false;

            if (npc->unit.kaempfer_ptr) {
                int chest_index = npc->unit.kaempfer_ptr->id - 192;
                if (chest_index >= 0 && chest_index < MAX_LOOT_CONTAINERS) {
                    LootContainer* lc = &state->loot_containers[chest_index];

                    if (lc->type == LOOT_TYPE_GAME_CONSOLE)
                        is_console = true;
                    else if (lc->type == LOOT_TYPE_CHESS_TABLE)
                        is_chess_table = true;
                }
            }

            if (is_console) {
                show_dialog(state, "The console hums quietly.");
            }
            else if (is_chess_table) {
                show_dialog(state, "A chess table stands here.");
            }
            else {
                show_dialog(state, "You found a mysterious chest...");
            }

            npc->interacted = true;
        }

        return;
    }

    // 3. THIRD PASS: Boss units
    for (int i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];
        if (!boss->active || !boss->unit.movement || !boss->kaempfer_ptr) continue;

        int bx = boss->kaempfer_ptr->position.x / TILE_SIZE;
        int by = boss->kaempfer_ptr->position.y / TILE_SIZE;

        bool adjacent =
        (player_tx == bx && abs(player_ty - by) == 1) ||
        (player_ty == by && abs(player_tx - bx) == 1);

        if (!adjacent) continue;

        bool facing_boss = false;
        switch (state->facing) {
            case UP:    facing_boss = (player_tx == bx && player_ty - 1 == by); break;
            case DOWN:  facing_boss = (player_tx == bx && player_ty + 1 == by); break;
            case LEFT:  facing_boss = (player_ty == by && player_tx - 1 == bx); break;
            case RIGHT: facing_boss = (player_ty == by && player_tx + 1 == bx); break;
            default:    break;
        }

        if (facing_boss) {
            bool hostile = is_hostile_to(boss->kaempfer_ptr, state->player);

            if (!boss->initialized &&
                boss->kaempfer_ptr->name)
            {
                if (strcmp(boss->kaempfer_ptr->name, "Succubus") == 0) {
                    show_dialog(state, get_succubus_greeting(hostile));
                    boss->initialized = true;
                }
                else if (strcmp(boss->kaempfer_ptr->name, "Shaia") == 0) {
                    show_dialog(state, get_shaia_greeting(hostile));
                    boss->initialized = true;
                }
            }

            break; // only ONE break at the end
        }
    }
}

// TODO put these launcher into "input.c" ?
void launch_wurm_game(GameStateManager* gsm) {
    wurm_gsm = gsm;

    // Menu (under intro)
    push_state(gsm, create_wurm_menu_state());

    // Intro (runs first)
    push_state(gsm, create_wurm_intro_state());
}

void launch_chess_intro(GameStateManager* manager) {
    GameStateInterface* intro = create_chess_intro_state(manager);
    push_state(manager, intro);
}

void launch_metzler(GameStateManager* manager)
{
    GameStateInterface* metzler = create_metzler_game_state(manager);
    push_state(manager, metzler);
}

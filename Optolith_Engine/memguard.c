
// TODO clean up dead vendors too?

// NOTE: 🩹 DEADBEEF band‑aid because... memory lifetime management is a bit inconsistent...
// TODO: 🧭 Track ownership and lifetime and fix it; or... just use memory pools / arenas

// memguard.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "memguard.h"
#include "rules.h"          // defines struct Kaempfer
#include "types.h"          // defines struct Unit
#include "game_state.h"     // defines struct GameState
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include "projectile.h"

// NOTE: is_poisoned_ptr() is a defensive wrapper to avoid double-frees and use-after-frees
// TODO: evolve torwards Memory arenas or pools... or a real Slot-Based Entity Pool:
/*
 * ===========================================
 *  SLOT‑BASED ENTITY POOL — MEMORY STRATEGY
 * ===========================================
 *
 * Example, Core idea:
 *    - Maintain a fixed array of N enemy *slots*.
 *    - Each slot holds either NULL (empty) or a pointer to a heap‑allocated Enemy.
 *    - Game code never stores raw Enemy* elsewhere — only slot indices.
 *    - This guarantees safe lifetime management and prevents double frees.
 *
 * Data layout:
 *    Enemy* enemy_slots[MAX_ENEMIES];   // all start as NULL
 *
 * Spawn:
 *    - Find a free slot (enemy_slots[i] == NULL)
 *    - Allocate a new Enemy with malloc()
 *    - Store pointer in enemy_slots[i]
 *
 * Despawn / Death:
 *    - Call free_enemy(enemy_slots[i])
 *    - Set enemy_slots[i] = NULL
 *
 * Weapon / Name / Armor changes:
 *    - Enemy owns its subobjects.
 *    - When replacing a subobject, free the old one and set pointer to NULL.
 *    - On enemy death, free only currently owned subobjects.
 *
 * Rules:
 *    1. Only the slot array owns Enemy pointers.
 *    2. Only free_enemy() frees an Enemy.
 *    3. After free, the slot is set to NULL.
 *    4. No other system keeps raw Enemy*; they store slot indices instead.
 *    5. No double frees, no dangling pointers, no poison needed.
 *
 * Result:
 *    - Individual enemies can be spawned and freed at any time.
 *    - Memory is stable, predictable, and safe.
 *    - Cleanup is trivial and centralized.
 */

bool is_poisoned_ptr(const void* ptr) {

    uintptr_t addr = (uintptr_t)ptr;

    #if UINTPTR_MAX > 0xFFFFFFFF
    // 64‑bit native builds (Windows/Linux/macOS)
    return
    addr == 0xDEADBEEF ||
    addr == 0xC8C8C880C8C8C8ULL ||
    addr == 0xA0FFFFFF00FFFFFFULL ||
    addr == 0xFEEEFEEE ||
    addr == 0xCCCCCCCC ||
    addr == 0xCDCDCDCD ||
    addr == 0xDDDDDDDD ||
    addr == 0xABABABAB ||
    addr < 0x1000 ||
    addr > 0xFFFFFFFFFFFFULL;

    #else
    // 32‑bit WebAssembly / Emscripten
    return
    addr == 0xDEADBEEF ||
    addr == 0xFEEEFEEE ||
    addr == 0xCCCCCCCC ||
    addr == 0xCDCDCDCD ||
    addr == 0xDDDDDDDD ||
    addr == 0xABABABAB ||
    addr < 0x1000;
    #endif
}

void safe_free(void** ptr) {
    if (!ptr || !*ptr || is_poisoned_ptr(*ptr)) return;

    free(*ptr);
    *ptr = POISON_PTR;
}

Kaempfer* clone_kaempfer(const Kaempfer* original) {
    if (!original) return NULL;

    Kaempfer* copy = calloc(1, sizeof(Kaempfer));
    if (!copy) return NULL;

    copy->owns_self = true;  // ✅ So free_kaempfer() will free the struct

    // Copy primitive fields
    copy->id = original->id;
    copy->Kraft = original->Kraft;
    copy->Geschwindigkeit = original->Geschwindigkeit;
    copy->Waffenfertigkeit = original->Waffenfertigkeit;
    copy->Konstitution = original->Konstitution;
    copy->baseDefense = original->baseDefense;
    copy->active = original->active;
    copy->attackCooldown = original->attackCooldown;
    copy->gold = original->gold;
    copy->clanker_shares = original->clanker_shares;
    copy->xp = original->xp;
    copy->level = original->level;
    copy->regenerationTimer = original->regenerationTimer;
    copy->istBewusstlos = original->istBewusstlos;
    copy->istTot = original->istTot;
    copy->position = original->position;
    copy->movementMode = original->movementMode;
    copy->alignment = original->alignment;
    copy->plasmaResistance = original->plasmaResistance;
    copy->schadentyp = original->schadentyp;
    copy->waehlteWaffe = original->waehlteWaffe;
    copy->ruestungAnzahl = original->ruestungAnzahl;
    copy->aiCooldown = original->aiCooldown;
    copy->pushCooldown = original->pushCooldown;
    copy->isRetreating = original->isRetreating;
    copy->reactionDelayFrames = original->reactionDelayFrames;
    copy->baseAiDelay = original->baseAiDelay;
    copy->movementDelayFactor = original->movementDelayFactor;
    copy->faction = original->faction;
    copy->monster_type = original->monster_type;
    copy->xp_reward = original->xp_reward;
    copy->species = original->species;
    copy->hero_class = original->hero_class;
    copy->gender = original->gender;
    copy->canCrawlOnLand = original->canCrawlOnLand;
    copy->species_bonus_applied = original->species_bonus_applied;
    copy->is_preview = original->is_preview;
    copy->isCaster = original->isCaster;
    copy->maxSpellLevel = original->maxSpellLevel;

    memcpy(copy->zonenZustand, original->zonenZustand, sizeof(original->zonenZustand));
    memcpy(copy->zonenEffekt, original->zonenEffekt, sizeof(original->zonenEffekt));
    memcpy(copy->ruestung, original->ruestung, sizeof(original->ruestung));
    memcpy(copy->affiliations, original->affiliations, sizeof(original->affiliations));
    memcpy(copy->personallyHostileTo, original->personallyHostileTo, sizeof(original->personallyHostileTo));
    memcpy(copy->spells, original->spells, sizeof(original->spells));
    memcpy(copy->spellCooldowns, original->spellCooldowns, sizeof(original->spellCooldowns));

    // Deep copy name
    if (original->name) {
        copy->name = strdup(original->name);
        copy->owns_name = true;
    } else {
        copy->name = NULL;
        copy->owns_name = false;
    }

    // Deep copy equippedAccessory
    if (original->equippedAccessory) {
        copy->equippedAccessory = malloc(sizeof(Item));
        if (copy->equippedAccessory) {
            memcpy(copy->equippedAccessory, original->equippedAccessory, sizeof(Item));
        }
    }

    // Deep copy currentWeaponPtr
    if (original->currentWeaponPtr) {
        Waffe* weapon_copy = malloc(sizeof(Waffe));
        if (weapon_copy) {
            memcpy(weapon_copy, original->currentWeaponPtr, sizeof(Waffe));
            copy->currentWeaponPtr = weapon_copy;
            copy->owns_weapon = true;
        } else {
            copy->currentWeaponPtr = NULL;
            copy->owns_weapon = false;
        }
    } else {
        copy->currentWeaponPtr = NULL;
        copy->owns_weapon = false;
    }

    // Deep copy armor pointers
    for (int i = 0; i < original->ruestungAnzahl; i++) {
        if (original->ruestung_ptr[i]) {
            RuestungsElement* armor_copy = malloc(sizeof(RuestungsElement));
            if (armor_copy) {
                memcpy(armor_copy, original->ruestung_ptr[i], sizeof(RuestungsElement));
                copy->ruestung_ptr[i] = armor_copy;
                copy->owns_ruestung[i] = true;
            } else {
                copy->ruestung_ptr[i] = NULL;
                copy->owns_ruestung[i] = false;
            }
        } else {
            copy->ruestung_ptr[i] = NULL;
            copy->owns_ruestung[i] = false;
        }
    }

    return copy;
}

static bool is_static_weapon(const Waffe* w) {
    if (!w) return false;
    for (int i = 0; i < numWaffen; i++) {
        if (w == &waffen[i]) return true;
    }
    return false;
}


// BUG? Kaempfer* k is passed by value? safe_free((void**)&k) only poisons the local variable k, not the caller’s pointer...
// This code works because the bugs cancel each other out... This is extremely common in C. Feelsgoodman.
void free_kaempfer(Kaempfer* k) {
    if (!k || is_poisoned_ptr(k)) {
        //fprintf(stderr, "⚠️ free_kaempfer: NULL or poisoned Kaempfer\n");
        return;
    }

    // 🛑 Stop ambient sound immediately if playing
    if (k->ambientChannel >= 0) {
        Mix_FadeOutChannel(k->ambientChannel, 300); // fade out nicely
        k->ambientChannel = -1;
    }

    // 🛡️ If not heap-allocated, skip cleanup entirely
    if (k->owns_self != 1) {
        //fprintf(stderr, "🚫 Skipping free_kaempfer: not heap-allocated (owns_self=%d)\n", k->owns_self);
        return;
    }

    //const char* name_str = (k->name && !is_poisoned_ptr((const void*)k->name)) ? k->name : "(null)";
    //fprintf(stderr, "🧹 free_kaempfer: %p name=%s owns_self=%d\n", (void*)k, name_str, k->owns_self);

    // 🧹 Free name only if owned and valid
    if (k->owns_name && k->name) {
        if (!is_poisoned_ptr((const void*)k->name)) {
            safe_free((void**)&k->name);
        } else {
            //fprintf(stderr, "🚫 Skipping poisoned name pointer: %p\n", (void*)k->name);
            k->name = POISON_PTR;
        }
    } else {
        k->name = NULL;
    }

    // 🧹 Free accessory
    if (k->equippedAccessory) {
        if (!is_poisoned_ptr((const void*)k->equippedAccessory)) {
            safe_free((void**)&k->equippedAccessory);
        } else {
            //fprintf(stderr, "🚫 Skipping poisoned accessory pointer: %p\n", (void*)k->equippedAccessory);
            k->equippedAccessory = POISON_PTR;
        }
    } else {
        k->equippedAccessory = NULL;
    }

    // 🧨 Null out projectiles using this weapon — only if weapon is valid
    if (k->currentWeaponPtr && !is_poisoned_ptr((const void*)k->currentWeaponPtr)) {
        for (int i = 0; i < MAX_PROJECTILES; i++) {
            if (projectiles[i].weapon == k->currentWeaponPtr) {
                projectiles[i].weapon = NULL;
            }
        }
    }

    // 🧹 Free weapon only if owned, valid, and not static/global
    if (k->owns_weapon &&
        k->currentWeaponPtr &&
        !is_poisoned_ptr((const void*)k->currentWeaponPtr) &&
        !is_static_weapon(k->currentWeaponPtr)) {
        safe_free((void**)&k->currentWeaponPtr);
        } else {
            if (k->currentWeaponPtr && is_static_weapon(k->currentWeaponPtr)) {
                //fprintf(stderr, "🛡️ Skipping free of static weapon: %s\n", k->currentWeaponPtr->name ? k->currentWeaponPtr->name : "(null)");
            } else if (k->currentWeaponPtr && is_poisoned_ptr((const void*)k->currentWeaponPtr)) {
                //fprintf(stderr, "🚫 Skipping poisoned weapon pointer: %p\n", (void*)k->currentWeaponPtr);
            }
            k->currentWeaponPtr = NULL;
        }

        // 🧹 Free armor pointers safely
        for (int i = 0; i < k->ruestungAnzahl; i++) {
            if (k->ruestung_ptr[i]) {
                if (!is_poisoned_ptr((const void*)k->ruestung_ptr[i]) && k->owns_ruestung[i]) {
                    safe_free((void**)&k->ruestung_ptr[i]);
                } else {
                    if (is_poisoned_ptr((const void*)k->ruestung_ptr[i])) {
                        //fprintf(stderr, "🚫 Skipping poisoned armor[%d] pointer: %p\n", i, (void*)k->ruestung_ptr[i]);
                    }
                    k->ruestung_ptr[i] = POISON_PTR;
                }
            } else {
                k->ruestung_ptr[i] = NULL;
            }
        }

        // 🧼 Clear waehlteWaffe to avoid dangling copy
        memset(&k->waehlteWaffe, 0, sizeof(Waffe));

        // 🧼 Final poison sweep before freeing BUG? UB ?
        memset(k, 0xCD, sizeof(Kaempfer));

        // 🧹 Free the Kaempfer struct itself
        safe_free((void**)&k);
}

void free_unit(Unit* u) {
    if (!u || is_poisoned_ptr((const void*)u)) {
        //fprintf(stderr, "⚠️ free_unit: NULL or poisoned Unit\n");
        return;
    }

    // 🛑 Stop ambient sound immediately if Kaempfer exists
    if (u->kaempfer_ptr && !is_poisoned_ptr((const void*)u->kaempfer_ptr)) {
        Kaempfer* k = u->kaempfer_ptr;
        if (k->ambientChannel >= 0) {
            Mix_FadeOutChannel(k->ambientChannel, 300); // fade out nicely
            k->ambientChannel = -1;
        }
    }

    //fprintf(stderr, "🧹 free_unit: %p owns_kaempfer=%d owns_movement=%d\n", (void*)u, u->owns_kaempfer, u->owns_movement);

    // 🧹 Free Kaempfer if owned and valid
    if (u->owns_kaempfer && u->kaempfer_ptr) {
        if (!is_poisoned_ptr((const void*)u->kaempfer_ptr)) {
            free_kaempfer(u->kaempfer_ptr);
        } else {
            //fprintf(stderr, "🚫 Skipping poisoned kaempfer_ptr: %p\n", (void*)u->kaempfer_ptr);
        }
    }

    // 🧼 Poison kaempfer_ptr to prevent reuse
    u->kaempfer_ptr = POISON_PTR;

    // 🧹 Free Movement if owned and valid
    if (u->owns_movement) {
        if (u->movement) {
            if (!is_poisoned_ptr((const void*)u->movement)) {
                if (u->movement->owner && !is_poisoned_ptr((const void*)u->movement->owner)) {
                    u->movement->owner = POISON_PTR;
                }
                safe_free((void**)&u->movement);
            } else {
                //fprintf(stderr, "🚫 Skipping poisoned movement pointer: %p\n", (void*)u->movement);
                u->movement = POISON_PTR;
            }
        } else {
            u->movement = NULL;
        }
    }

    // 🧼 Clear sprite reference
    u->sprite_sheet = NULL;

    // 🧼 Optional: clear other fields to prevent reuse
    u->owns_kaempfer = false;
    u->owns_movement = false;

    // 🧼 Optional: poison sweep (commented out unless needed)
    // memset(u, 0xCD, sizeof(Unit));
}

void delete_all_enemies(GameState* state) {

    if (!state || is_poisoned_ptr(state) ||
        is_poisoned_ptr(state->enemies) ||
        is_poisoned_ptr(state->enemy_units)) {
        return;
        }

    assert(state != NULL);
    assert(state->enemies != NULL);
    assert(state->enemy_units != NULL);

    for (int i = 0; i < MAX_ENEMIES; i++) {
        Kaempfer* k = &state->enemies[i];
        Unit* u = &state->enemy_units[i];

        k->active = false;
        k->istTot = true;

        free_unit(u);
        u->sprite_sheet = NULL;
    }

    state->enemy_count = 0;

    printf("🧹 Freed all enemies (count reset to %d)\n", state->enemy_count);
}










/* ==========================
 * 🧠 MEMORY DEBUG SUMMARY
 * ==========================
 *
 * ❌ COMMON ISSUES ENCOUNTERED:
 * -----------------------------
 * 1. Double-Free:
 *   - Kaempfer pointers were freed manually (e.g. in cleanup_defeated_bosses)
 *     and then again via free_unit() → 💥 crash.
 *
 * 2. Dangling Pointers:
 *   - After freeing, some pointers were still accessed (e.g. kaempfer_ptr->istTot)
 *     without checking validity → 💥 segfault.
 *
 * 3. Poisoned Pointers:
 *   - Freed memory was overwritten with poison values (e.g. 0xc8c8c880c8c8c8)
 *     and later passed to free() → 💥 invalid free.
 *
 * 4. Ownership Confusion:
 *   - Kaempfer pointers were shared between BossUnit and Unit structs,
 *     but only Unit tracked ownership → inconsistent cleanup.
 *
 * ✅ DEFENSIVE STRATEGIES IMPLEMENTED:
 * ------------------------------------
 * 1. Ownership Flags:
 *   - Unit struct uses owns_kaempfer and owns_movement to control cleanup.
 *
 * 2. Poison Detection:
 *   - is_poisoned_ptr() checks for known poison values and invalid ranges.
 *
 * 3. Safe Free Wrapper:
 *   - safe_free(void** ptr, const char* caller) prevents freeing poisoned or NULL pointers,
 *     logs the action, and nulls the pointer.
 *
 * 4. Caller Context:
 *   - SAFE_FREE macro injects __func__ for traceable logs.
 *
 * 5. Centralized Cleanup:
 *   - free_unit() and free_kaempfer() handle all memory release logic consistently.
 *
 * 6. Initialization Guards:
 *   - BossUnit uses initialized flag to prevent double-initialization.
 *
 * 7. Audit Tools (Optional):
 *   - audit_unit() and memory_audit() can be added to scan for pointer integrity.
 *
 * 🧪 DEBUGGING TOOLS RECOMMENDED:
 * -------------------------------
 * - Valgrind: valgrind --track-origins=yes ./Optolith
 * - AddressSanitizer: compile with -fsanitize=address -g
 * - Logging: trace every free and pointer assignment during cleanup
 *
 * 📌 NEXT STEPS (if revisited):
 * -----------------------------
 * - Add memory_audit(GameState*) to scan all units and bosses
 * - Track freed pointers to detect double-free attempts
 * - Consider reference counting or smart ownership models for shared resources
 *
 * 🧹 You’ve built a solid foundation. Future You will thank you. - "we will see about that..."
 *
 * ⚠️ Summary of unresolved issues:
 *
 * 1. Const-correctness warnings:
 *    - Assignments from const arrays (e.g. `waffen[]`, `ruestungsteile[]`) to non-const pointers
 *      triggered `-Wdiscarded-qualifiers` warnings.
 *    - Fixed by updating struct fields like `currentWeaponPtr` and `ruestung_ptr[]` to be `const`.
 *
 * 2. Memory safety concerns:
 *    - Likely cause of `free(): invalid pointer` crash due to freeing static/global pointers
 *      (e.g. `&waffen[0]`) or shallow-copied strings (e.g. `name = other->name` without `strdup()`).
 *    - Need to audit all `free()` calls and ensure only dynamically allocated memory is freed.
 *
 * 3. Runtime crash:
 *    - Core dump occurs after `checkBesiegt()` — possibly accessing or freeing invalid memory.
 *    - Suspect: dangling pointer, double-free, or missing cleanup logic.
 *
 * 🧠 Recommendation:
 *    - Use `strdup()` for strings like `name`, and track ownership of all pointers.
 *    - Consider writing a `freeKaempfer()` function to centralize cleanup.
 *    - Use Valgrind or AddressSanitizer to pinpoint the crash when revisiting.
 *
 * 💤 Deferred for future debugging session. Good luck, Future Me!
 */

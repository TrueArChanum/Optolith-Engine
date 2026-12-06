
//  types.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdbool.h>
#include "math_utils.h"
#include "InputManager.h"

enum {  MAX_LOOT_ENTRIES = 255  }; // TODO: Not used, dummy

struct Kaempfer;
typedef struct Kaempfer Kaempfer;

// Visual animation modes (used by renderer)
typedef enum {
    STATE_IDLE = 0,
    STATE_MOVING,
    STATE_SLOWED,
    STATE_FROZEN,   // 🧊 Boulders don't animate while idle
    STATE_COUNT
} AnimationState;

// Logical unit states (used by game logic and AI)
typedef enum {
    UNIT_STATE_IDLE = 0,
    UNIT_STATE_WALKING,
    UNIT_STATE_RUNNING, // TODO we cant run xD -> slowed movement instead?
    UNIT_STATE_COUNT
} UnitState;

// 👤 Forward declarations for cross-referencing
struct Movement;
struct SpriteSheet;

// 🧟 Monster types
typedef enum {
    MONSTER_NONE = -1, // 🛡️ Safe default
    MONSTER_SKELETON,
    MONSTER_MEGA_BAT,
    // TODO Add more as needed
    MONSTER_TYPE_COUNT
} MonsterType;

typedef enum {
    UNIT_TYPE_PLAYER,
    UNIT_TYPE_ENEMY,
    UNIT_TYPE_VENDOR,
    UNIT_TYPE_BOULDER,
    UNIT_TYPE_BOSS,
    UNIT_TYPE_UNKNOWN
} UnitType;

/*
TODO ISSUES:
Unit has a pointer to Kaempfer;
Kaempfer has a Position;
Unit also has hitbox offsets and movement;
BossUnit wraps both again...
= duplication and confusion

BIG ISSUE:
Kaempfer has its own Position;
but Unit also has movement and hitbox logic...

SOLUTION:
ECS‑style split
PositionComponent
MovementComponent
RenderComponent
KaempferComponent
AIComponent
InventoryComponent
*/

// 🧍 A visual + movement + rendering + animation container.
// TODO convert to full ECS engine
typedef struct Unit {
    UnitState state;
    int current_frame;
    uint32_t last_frame_time;

    struct SpriteSheet* sprite_sheet;
    AnimationState anim_state;
    Direction direction;

    int baseSpriteIndices[RIGHT + 1];
    int frameToDraw;
    uint32_t frameDuration;

    struct Movement* movement;
    struct Kaempfer* kaempfer_ptr;

    UnitType type;

    bool isOversized;       // For Boss rendering logic
    int hitbox_offset_x;
    int hitbox_offset_y;
    int hitbox_width;
    int hitbox_height;

    bool owns_movement;     // avoid double-freeing shared resources
    bool owns_kaempfer;

    uint8_t flash_timer;  // number of frames to flash white when getting hit

    uint32_t anim_offset; // 🕒 Optional per-unit animation offset

} Unit;

typedef struct  {
    bool active;
    Unit unit;
    Kaempfer* kaempfer_ptr;   // 🔥 this!
    bool initialized;         // ✅
    int phase;                // TODO e.g. Phase 1, Phase 2 (tentacle frenzy?)
    int specialCooldown;      // TODO cooldown for boss abilities: I'M A' FIRIN' MAH LAZER!!
    RNG boss_rng;             // 🎲 Optional: local RNG stream

} BossUnit;

typedef struct {
    int x;
    int y;
} Position;

/* TODO
typedef union {
    struct { int x, y; };
    int k[2]; // kaempfer position array for SIMD (SSE[128‑bit] & AVX2[256‑bit]) Fastpaths
} Position;
*/

typedef struct {
    int x;
    int y;
} LookCursor;

typedef struct {    //TODO not used yet, dummy
    int item_id;
    float drop_chance;
} LootEntry;

typedef struct {    //TODO not used yet, dummy
    LootEntry entries[MAX_LOOT_ENTRIES];
    int count;
} LootTable;

// 🧑‍🤝‍🧑 Vendor roles
typedef enum {
    VENDOR_TYPE_GENERIC = 0,
    VENDOR_TYPE_WEAPON,
    VENDOR_TYPE_ARMOUR,
    VENDOR_TYPE_ALCHEMIST
} VendorType;

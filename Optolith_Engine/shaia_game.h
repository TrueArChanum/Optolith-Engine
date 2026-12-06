
//  shaia_game.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "shaia_animations.h"
#include "OpenGL_texture.h"
#include "shaia_rules.h"
#include "shaia_tile_types.h"
#include <SDL2/SDL.h>
#include <stdbool.h>
#include <math.h>
#include <stdlib.h>

#define GRAVITY         1200.0f     // Units per second squared (tuned for dt).
#define JUMP_IMPULSE    -404.0f     // Initial jump velocity (negative up). NOTE: Jump 2x TILEs high; 4x with double Jump
#define MOVE_SPEED       150.0f     // normal walking speed; Pixels per second.
#define RUN_MULTIPLIER     1.8f     // while running
#define MAX_ENTITIES        128
#define MAX_PLAYERS           1
#define CAMERA_MARGIN       200
#define COYOTE_TIME        0.05f     // 🦊 Seconds for coyote jump.
#define HITSTOP_TIME       0.1f     // Seconds freeze on hit.
#define KNOCKBACK_FORCE  100.0f     // Pixels per second.

// Shaia Sprites are 256x256; her size is ~128x128; centred, bottom
#define SHAIA_SPRITE_Y_OFFSET       24.0f

#define LEFT_DOOR_X         64.0f
// Movement tuning
#define SHAIA_RUN_JUMP_BOOST              1.20f     // multiplier applied when jumping from RUN
#define SHAIA_AIR_ACCEL_MULTIPLIER         6.0f     // how strong air control is
#define SHAIA_MAX_AIR_SPEED              600.0f     // cap for bunny-hop insanity
// Optional: friction tuning
#define SHAIA_GROUND_FRICTION             0.50f
#define SHAIA_AIR_FRICTION                1.00f     // 1.00 = no friction, <1 = slight drag
// Double jump tuning
#define SHAIA_DOUBLEJUMP_REVERSE_BOOST   150.0f     // strong impulse when reversing direction
#define SHAIA_DOUBLEJUMP_SAME_DIR_ADD     72.0f     // additive boost when double jumping forward
#define SHAIA_MIN_RUN_FOR_BREAK           0.33f     // 333 ms
// Shaia Sound
#define FOOTSTEP_INTERVAL_WALK  0.40f  // 400 ms
#define FOOTSTEP_INTERVAL_RUN   0.22f  // 220 ms
#define FOOTSTEP_INTERVAL_BOOST 0.16f  // 160 ms
// DOOR logic
#define DOOR_EXIT_DISTANCE     96.0f      // must move this far away before re‑arming
// PORTCULLIS DOOR logic
#define PORTCULLIS_FRAME_COUNT 10
#define PORTCULLIS_OPEN_TIME 1.0f       // seconds for full open
// Portcullis placement (in bg_center)
#define PORTCULLIS_X               192.0f
#define PORTCULLIS_Y      (124.0f - 64.0f)
#define PORTCULLIS_WIDTH           128.0f
#define PORTCULLIS_HEIGHT          160.0f
// Portcullis Trigger area: space below the gate
#define PORTCULLIS_TRIGGER_HEIGHT   48.0f

#define GRAVITY_JUMP_HELD       900.0f   // weaker gravity while holding jump
#define GRAVITY_JUMP_RELEASE   2400.0f   // strong gravity when jump released early
#define AIR_CONTROL_RISING        0.5f   // weaker control while rising
#define AIR_CONTROL_FALLING       1.2f   // stronger control while falling
// ⭐ Max fall speed, etc.
#define AIR_FALLING_ACCEL        1.30f   // stronger control while falling
#define MAX_FALL_SPEED          900.0f
// 🪽 Jump Buffer (input forgiveness)
#define JUMP_BUFFER_TIME         0.12f   // 120 ms buffer for early jump input
// ✈️ Falling‑Phase Air Control Curve
//    Rising  = AIR_RISING_ACCEL
//    Falling = lerp(AIR_FALLING_ACCEL_MIN → AIR_FALLING_ACCEL_MAX)
#define WALL_JUMP_INPUT_WINDOW   0.16f   // ~10 frames
#define AIR_RISING_ACCEL         0.40f   // weaker control while rising
#define AIR_FALLING_ACCEL_MIN    0.80f   // early fall control
#define AIR_FALLING_ACCEL_MAX    1.30f   // late fall control (more steering)
// 🛬 Ground‑to‑Air Transition Smoothing
#define GROUND_AIR_VX_SMOOTH     0.95f   // keep 95% of ground speed on takeoff
// 🛬 Soft Landing Dampening
#define SOFT_LAND_VY_THRESHOLD  350.0f   // if falling faster than this → dampen
#define SOFT_LAND_DAMPING        0.75f   // reduce horizontal speed on hard landing
// ◀️ Direction Reversal Penalty
#define AIR_REVERSE_PENALTY      0.60f   // lose 40% speed when reversing mid‑air
// 🧱 used for breaking crumbling & respawn blocks on landing
// How hard you must land to break each tile type
#define CRUMBLE_LANDING_THRESHOLD   60.0f    // very sensitive
#define RESPAWN_LANDING_THRESHOLD  360.0f    // more robust
// How fast you must run to break each tile type
#define CRUMBLE_RUN_THRESHOLD      (MOVE_SPEED + 0.5f * TILE_SIZE)
#define RESPAWN_RUN_THRESHOLD      (MOVE_SPEED + 2.0f * TILE_SIZE)
#define SHAIA_LIGHT_HITSTUN_DURATION    0.20f
#define SHAIA_LIGHT_KNOCK_BACK        -160.0f

#define SHINESPARK_SPEED    1200.0f
#define AFTERIMAGE_HISTORY       32

//TILE stuff
#define TILE_CRUMBLE_TIMER 0.05f
#define TILE_RESPAWN_TIMER 1.0f
#define TILE_RESPAWN_DELAY 3.0f
// DEATH ANIMATION TIME
#define SHAIA_DEATH_FALL_SPEED 2.5f

// Shaia physics
#define SHAIA_COLLISION_WIDTH             60        // < 2x TILES = 64
#define SHAIA_COLLISION_HEIGHT           125        // < 4x TILEs = 128
// Collition & Hurtbox, when crouching = 55%
#define SHAIA_CROUCH_HEIGHT_SCALE      0.55f

#define DASH_TAP_WINDOW 0.20f   // 200ms double-tap
#define DASH_SPEED      (MOVE_SPEED * 3.0f)
#define DASH_DURATION   0.40f

// Enums
typedef enum {
    STATE_IDLE_SHAIA,
    STATE_WALK,
    STATE_JUMP,
    STATE_FALL,
    STATE_ATTACK,
    STATE_HITSTUN,
    STATE_TURN,
    STATE_CROUCH,
    STATE_CROUCH_TO_IDLE,
    STATE_RUN,
    STATE_GUARD_DASH,
    STATE_BREAK,
    STATE_BACK,
    STATE_GUARD_STAND,
    STATE_GUARD_CROUCH,
    STATE_SHINESPARK,
    STATE_HITSTUN_LIGHT,
    STATE_HITSTUN_HEAVY,
    STATE_DEATH,
} EntityState;

// Rect struct
typedef struct {
    float x, y;  // Top-left.
    float width, height;
} Rect;

typedef enum {
    JUMPSTYLE_NONE,
    JUMPSTYLE_GROUND,
    JUMPSTYLE_DOUBLE
} JumpStyle;

typedef struct {
    float x, y;
    float timer;
    bool facing_right;
    ShaiaAnimation* anim;
    int frame;
} Afterimage;

typedef enum {
    EMO_BADASS,     // 💗 00_face_badass
    EMO_NORMAL,     // 💗 01_face_normal
    EMO_JOY,        // 💗 02_face_Joy
    EMO_RAGE,       // 💗 05_face_rage
    EMO_FUNSU,      // 💗 08_face_funsu
    EMO_DOYA,       // 💗 09_face_doya
    EMO_PAIN,       // 💗 14_face_painful
    EMO_GURUGURU,   // 💗 98_face_guruguru
    EMO_RIP,        // 🪦 99_face_RIP
    EMO_SKELETON,   // 🧌 XX_face_skeleton face for Enemies
    EMO_COUNT
} ShaiaEmotion;

struct ShaiaAttackData;   // forward declare the struct tag

typedef enum {
    ENTITY_PLAYER, // Shaia
    ENTITY_CLONE,  // Shaia-Clone
    ENTITY_SKELETON,
    // later: ENTITY_ZOMBIE, ENTITY_GOBLIN, etc.
} EntityType;

typedef struct Entity {
    // Gameplay / movement fields
    Rect position;

    EntityType type;
    const char* name;

    Rect hitbox_rel;
    Rect hurtbox_upper_rel;
    Rect hurtbox_lower_rel;

    Rect base_hurtbox_upper_rel;    // default hurtbox
    Rect base_hurtbox_lower_rel;

    float base_collision_width;
    float base_collision_height;

    ShaiaAnimations* anims;

    ShaiaAnimation* damage_anim;

    float vx, vy;
    EntityState state;

    bool death_fall_started;
    float death_freeze_timer;

    bool facing_right;
    float state_timer;

    ShaiaAnimation* current_anim;
    float anim_timer;
    int anim_frame;

    ShaiaAnimation* debug_sequence[8];
    int debug_sequence_count;
    int debug_sequence_index;
    bool debug_sequence_active;

    bool anim_finished; // set by update_animation() for this frame
    float hitstun_light_timer;

    bool is_player;
    void (*ai_update)(struct Entity* self);
    bool grounded;
    float coyote_timer;
    bool was_grounded;  // for coyote_timer

    float hitstop_timer;

    bool ignore_entity_collision;   // running fast or invuln
    float invuln_timer;
    bool invulnerable;

    EntityState state_before_turn;  // ⭐ needed for crouch‑turn logic
    float break_slide_vx;           // used during break slide

    // Jump system
    JumpStyle jump_style;
    bool can_double_jump;
    int jumps_used;      // 0 = none, 1 = first jump, 2 = double jump
    bool just_jumped;
    float launch_timer;
    float jump_buffer;
    float jump_buffer_timer;
    float jump_begin_timer;
    float landing_timer;

    // Wall jump
    bool wall_touch_left;
    bool wall_touch_right;
    float wall_jump_timer;   // counts down from ~0.08f
    bool did_wall_jump;

    int idle_variant;    // 0 = idle_A / turn_A, 1 = idle_B / turn_B after break
    float run_time;     // how long Shaia has been running

    float guard_hit_timer;  // time remaining in guard-hit animation

    float footstep_timer;

    float fall_timer;
    float death_timer;

    // Shinespark / Speedbooster
    bool shine_charged;     // has stored charge?
    bool shine_active;      // currently in STATE_SHINESPARK
    float shine_timer;      // how long the spark lasts
    float shine_speed;      // constant dash speed
    float shine_dir_x;      // normalized direction
    float shine_dir_y;
    float shine_afterimage_timer;
    bool speed_booster_active;  // fast running (and in-air carry)
    float shine_charge_timer;   // time window to keep charge
    bool shine_ready;           // crouched to arm shinespark
    bool speed_booster_charging;
    float speed_booster_timer;
    float shine_recently_crashed;   // seconds; for Door logic+Shinespark

    float speedbooster_sound_timer;
    float shinespark_sound_timer;
    bool shine_charged_triggered;    // prevents multiple trigger of shine_charged

    bool facing_changed;
    float shine_grace_timer;    // counts down after booster is broken

    Afterimage afterimages[32];
    int afterimage_count;
    float shine_anim_phase; // increases over time
    float history_x[AFTERIMAGE_HISTORY];
    float history_y[AFTERIMAGE_HISTORY];
    int history_index;

    // Attack system
    const struct ShaiaAttackData* current_attack;
    uint8_t attack_frame;   // current frame inside the attack
    float attack_frame_timer;   // accumulates dt until next frame

    // For multi-target, single-hit-per-victim logic
    int   attack_instance_id;      // increments each time this entity starts an attack
    int   attack_hit_count;        // how many victims this attack has hit so far
    Entity* last_hit_attacker;     // who last hit this entity
    int     last_hit_attack_id;    // which attack instance from that attacker

    // Combat system fields
    uint8_t strength;
    uint8_t speed;
    uint8_t weaponSkill;
    uint8_t constitution;
    uint8_t baseDefense;

    ShaiaCondition zoneCondition[Z_COUNT];
    ShaiaEffect zoneEffect[Z_COUNT];
    bool active;

    Uint32 regenerationTimer;
    bool unconscious;
    bool dead;
    bool face_stun_triggered;
    float hitstun_timer;

    RNG rng;
    struct Entity* lastAttacker;

    uint8_t plasmaResistance;

    ShaiaDamageType damageType;
    ShaiaWeapon selectedWeapon;

    ShaiaArmorElement armor[MAX_ARMORS];
    const ShaiaArmorElement* armor_ptr[MAX_ARMORS];
    bool owns_armor[MAX_ARMORS];
    uint8_t armorCount;

    const ShaiaWeapon* currentWeaponPtr;
    bool owns_weapon;

    //INPUT
    bool input_left;
    bool input_right;
    bool input_up;
    bool input_down;
    bool input_jump;
    bool input_run;
    bool input_attack;
    bool input_guard;
    bool input_cast;
    bool input_menu;

    // HUD visibility timer (seconds)
    float enemy_hud_timer;
    bool show_enemy_hud;   // Whether this entity should show its HUD// Portrait emotion system
    // Face next to HUD
    ShaiaEmotion portrait_emotion;
    float        portrait_timer;

    // HP/Wounds
    int wounds;
    int max_wounds;

    // AI
    float ai_attack_cooldown;
    bool movement_applied[16];   // movement triggers only once per attack-frame; assumes no attack data uses frame ≥ 16

    // Guard Dash Ability
    float dash_last_tap_time_left;
    float dash_last_tap_time_right;
    float dash_timer;

} Entity;

// Camera
typedef struct {
    float x, y;
    float target_x, target_y;
} Camera;

// GameState
typedef struct ShaiaGame {

    int current_stage;     // 0–255
    // Door
    float door_cooldown;   // in seconds
    bool door_lock_active; // leave door area first; then re-trigger door warp
    // Portcullis
    float portcullis_timer;
    GLTexture portcullis_frames[PORTCULLIS_FRAME_COUNT];
    float portcullis_progress;   // 0.0 = closed, 1.0 = fully open
    bool  portcullis_active;     // player is inside trigger area
    float portcullis_sound_timer;
    float portcullis_warp_cooldown;

    bool running;
    ShaiaTileMap tilemap;
    Entity entities[MAX_ENTITIES];
    int entity_count;
    Entity* players[MAX_PLAYERS];
    int player_count;
    Camera camera;
    const Uint8* keyboard_state;

    GLTexture bg_left;
    GLTexture bg_center;
    GLTexture bg_right;

    bool jump_was_down;   // ⭐ track previous frame jump key

} ShaiaGame;

typedef struct {
    bool left, right, up, down;
    bool run;
    bool attack; // ⚔️
    bool guard;
    bool cast;
    bool jump;
    bool menu;

    bool moving;
} PlayerInput;

// Prototypes
const char* get_entity_name(const Entity* e);

void shaia_init_combat_stats(Entity* e,
                             uint8_t strength,
                             uint8_t speed,
                             uint8_t weaponSkill,
                             uint8_t constitution,
                             ShaiaDamageType dmgType,
                             int weapon_index);

void init_game(ShaiaGame* game);
Rect get_world_rect(Rect pos, Rect rel);
ShaiaTile* get_tile_shaia(ShaiaTileMap* map, int tx, int ty);
void start_heavy_hitstun(Entity* e, int dir_x);
void update_input(ShaiaGame* game, float dt);
void update_states(ShaiaGame* game, float dt);
void update_physics(ShaiaGame* game, float dt);
void handle_collisions(ShaiaGame* game); // entity-entity combat only
void update_doors(ShaiaGame* game);
void update_camera(ShaiaGame* game, float dt);

// 👯 COLLISION ENTITY
void ensure_not_inside_entities(ShaiaGame* game, Entity* p);
void handle_entity_physical_collisions(ShaiaGame* game);
void shaia_update_hurtboxes_for_state_all_entities(ShaiaGame* game);




//TODO Convert OOP‑style “God Entity mess” struct to a Data‑Oriented Design!



/*
//  shaia_game.h

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Forward declarations for external types
typedef struct ShaiaAnimation ShaiaAnimation;
typedef struct ShaiaTileMap ShaiaTileMap;
typedef struct ShaiaTile ShaiaTile;
typedef struct GLTexture GLTexture;
typedef struct RNG RNG;
typedef struct ShaiaArmorElement ShaiaArmorElement;
typedef struct ShaiaWeapon ShaiaWeapon;
typedef struct ShaiaAttackData ShaiaAttackData;

typedef enum {
    STATE_IDLE_SHAIA,
    STATE_WALK,
    STATE_JUMP,
    STATE_FALL,
    STATE_ATTACK,
    STATE_HITSTUN,
    STATE_TURN,
    STATE_CROUCH,
    STATE_CROUCH_TO_IDLE,
    STATE_RUN,
    STATE_BREAK,
    STATE_BACK,
    STATE_GUARD_STAND,
    STATE_GUARD_CROUCH,
    STATE_SHINESPARK,
    STATE_HITSTUN_LIGHT,
    STATE_HITSTUN_HEAVY,
    STATE_DEATH,
} EntityState;

typedef struct {
    float x, y;  // Top-left.
    float width, height;
} Rect;

typedef enum {
    JUMPSTYLE_NONE,
    JUMPSTYLE_GROUND,
    JUMPSTYLE_DOUBLE
} JumpStyle;

typedef struct {
    float x, y;
    float timer;
    bool facing_right;
    ShaiaAnimation* anim;
    int frame;
} Afterimage;

typedef enum {
    EMO_BADASS,
    EMO_NORMAL,
    EMO_JOY,
    EMO_RAGE,
    EMO_FUNSU,
    EMO_DOYA,
    EMO_PAIN,
    EMO_GURUGURU,
    EMO_RIP,
    EMO_SKELETON,
    EMO_COUNT
} ShaiaEmotion;

typedef enum {
    ENTITY_PLAYER,
    ENTITY_CLONE,
    ENTITY_SKELETON,
} EntityType;

// External constants (defined elsewhere)
enum {
    MAX_ENTITIES       = 256,
    MAX_PLAYERS        = 4,
    MAX_ARMORS         = 8,
    AFTERIMAGE_HISTORY = 64,
    PORTCULLIS_FRAME_COUNT = 8,
    Z_COUNT            = 8,
};

typedef enum {
    SHAIA_COND_NONE = 0,
} ShaiaCondition;

typedef enum {
    SHAIA_EFFECT_NONE = 0,
} ShaiaEffect;

typedef enum {
    SHAIA_DMG_SLASH = 0,
} ShaiaDamageType;

// -------------------------
// Hot data (SoA, per-entity)
// -------------------------
typedef struct {
    // Transform
    float pos_x[MAX_ENTITIES];
    float pos_y[MAX_ENTITIES];
    float vel_x[MAX_ENTITIES];
    float vel_y[MAX_ENTITIES];

    // Type / basic flags
    EntityType type[MAX_ENTITIES];

    // State machine
    uint8_t state[MAX_ENTITIES];
    float state_timer[MAX_ENTITIES];
    uint8_t state_before_turn[MAX_ENTITIES];

    // Facing / movement
    bool facing_right[MAX_ENTITIES];
    bool grounded[MAX_ENTITIES];
    bool was_grounded[MAX_ENTITIES];
    float coyote_timer[MAX_ENTITIES];

    // Animation
    ShaiaAnimation* anim_ptr[MAX_ENTITIES];
    float anim_timer[MAX_ENTITIES];
    int anim_frame[MAX_ENTITIES];
    bool anim_finished[MAX_ENTITIES];

    // Hitboxes (relative)
    float hitbox_x[MAX_ENTITIES];
    float hitbox_y[MAX_ENTITIES];
    float hitbox_w[MAX_ENTITIES];
    float hitbox_h[MAX_ENTITIES];

    float hurtbox_upper_x[MAX_ENTITIES];
    float hurtbox_upper_y[MAX_ENTITIES];
    float hurtbox_upper_w[MAX_ENTITIES];
    float hurtbox_upper_h[MAX_ENTITIES];

    float hurtbox_lower_x[MAX_ENTITIES];
    float hurtbox_lower_y[MAX_ENTITIES];
    float hurtbox_lower_w[MAX_ENTITIES];
    float hurtbox_lower_h[MAX_ENTITIES];

    float base_collision_width[MAX_ENTITIES];
    float base_collision_height[MAX_ENTITIES];

    // Input
    bool input_left[MAX_ENTITIES];
    bool input_right[MAX_ENTITIES];
    bool input_up[MAX_ENTITIES];
    bool input_down[MAX_ENTITIES];
    bool input_jump[MAX_ENTITIES];
    bool input_run[MAX_ENTITIES];
    bool input_attack[MAX_ENTITIES];
    bool input_guard[MAX_ENTITIES];
    bool input_cast[MAX_ENTITIES];
    bool input_menu[MAX_ENTITIES];

    // Combat hot data
    float hitstun_timer[MAX_ENTITIES];
    float hitstun_light_timer[MAX_ENTITIES];
    bool invulnerable[MAX_ENTITIES];
    float invuln_timer[MAX_ENTITIES];
    float hitstop_timer[MAX_ENTITIES];

    // Life / death
    bool death_fall_started[MAX_ENTITIES];
    float death_freeze_timer[MAX_ENTITIES];
    float fall_timer[MAX_ENTITIES];
    float death_timer[MAX_ENTITIES];

    // Jump system
    uint8_t jump_style[MAX_ENTITIES]; // JumpStyle
    bool can_double_jump[MAX_ENTITIES];
    int jumps_used[MAX_ENTITIES];
    bool just_jumped[MAX_ENTITIES];
    float launch_timer[MAX_ENTITIES];
    float jump_buffer[MAX_ENTITIES];
    float jump_buffer_timer[MAX_ENTITIES];
    float jump_begin_timer[MAX_ENTITIES];
    float landing_timer[MAX_ENTITIES];

    // Wall jump
    bool wall_touch_left[MAX_ENTITIES];
    bool wall_touch_right[MAX_ENTITIES];
    float wall_jump_timer[MAX_ENTITIES];
    bool did_wall_jump[MAX_ENTITIES];

    // Movement variants
    int idle_variant[MAX_ENTITIES];
    float run_time[MAX_ENTITIES];
    float break_slide_vx[MAX_ENTITIES];

    // Guard / hits
    float guard_hit_timer[MAX_ENTITIES];

    // Shinespark / Speedbooster
    bool shine_charged[MAX_ENTITIES];
    bool shine_active[MAX_ENTITIES];
    float shine_timer[MAX_ENTITIES];
    float shine_speed[MAX_ENTITIES];
    float shine_dir_x[MAX_ENTITIES];
    float shine_dir_y[MAX_ENTITIES];
    float shine_afterimage_timer[MAX_ENTITIES];
    bool speed_booster_active[MAX_ENTITIES];
    float shine_charge_timer[MAX_ENTITIES];
    bool shine_ready[MAX_ENTITIES];
    bool speed_booster_charging[MAX_ENTITIES];
    float speed_booster_timer[MAX_ENTITIES];
    float shine_recently_crashed[MAX_ENTITIES];
    float speedbooster_sound_timer[MAX_ENTITIES];
    float shinespark_sound_timer[MAX_ENTITIES];
    bool shine_charged_triggered[MAX_ENTITIES];
    bool facing_changed[MAX_ENTITIES];
    float shine_grace_timer[MAX_ENTITIES];
    float shine_anim_phase[MAX_ENTITIES];

    // Attack system
    const ShaiaAttackData* current_attack[MAX_ENTITIES];
    uint8_t attack_frame[MAX_ENTITIES];
    float attack_frame_timer[MAX_ENTITIES];
    int attack_instance_id[MAX_ENTITIES];
    int attack_hit_count[MAX_ENTITIES];
    int last_hit_attacker_id[MAX_ENTITIES];
    int last_hit_attack_id[MAX_ENTITIES];

    // HUD
    float enemy_hud_timer[MAX_ENTITIES];
    bool show_enemy_hud[MAX_ENTITIES];

} HotData;

// -------------------------
// Cold data (per-entity)
// -------------------------
typedef struct {
    const char* name;

    // Stats
    uint8_t strength;
    uint8_t speed;
    uint8_t weaponSkill;
    uint8_t constitution;
    uint8_t baseDefense;

    // Conditions / effects
    ShaiaCondition zoneCondition[Z_COUNT];
    ShaiaEffect zoneEffect[Z_COUNT];

    // HP / wounds
    int wounds;
    int max_wounds;

    // Timers / flags
    uint32_t regenerationTimer;
    bool unconscious;
    bool dead;
    bool face_stun_triggered;

    // RNG
    RNG rng;
    int lastAttackerId;

    // Resistances / damage
    uint8_t plasmaResistance;
    ShaiaDamageType damageType;

    // Equipment
    ShaiaWeapon selectedWeapon;
    ShaiaArmorElement armor[MAX_ARMORS];
    const ShaiaArmorElement* armor_ptr[MAX_ARMORS];
    bool owns_armor[MAX_ARMORS];
    uint8_t armorCount;
    const ShaiaWeapon* currentWeaponPtr;
    bool owns_weapon;

    // AI
    void (*ai_update)(int id);
    float ai_attack_cooldown;

    // Identity / flags
    bool is_player;
    bool active;

    // HUD / portrait
    ShaiaEmotion portrait_emotion;
    float portrait_timer;

} ColdData;

// Camera
typedef struct {
    float x, y;
    float target_x, target_y;
} Camera;

// Player input (per-player, high-level)
typedef struct {
    bool left, right, up, down;
    bool run;
    bool attack;
    bool guard;
    bool cast;
    bool jump;
    bool menu;
    bool moving;
} PlayerInput;

// GameState
typedef struct ShaiaGame {

    int current_stage;

    // Door
    float door_cooldown;
    bool door_lock_active;

    // Portcullis
    float portcullis_timer;
    GLTexture portcullis_frames[PORTCULLIS_FRAME_COUNT];
    float portcullis_progress;
    bool  portcullis_active;
    float portcullis_sound_timer;
    float portcullis_warp_cooldown;

    bool running;
    ShaiaTileMap tilemap;

    HotData hot;
    ColdData cold[MAX_ENTITIES];

    int entity_count;

    int players[MAX_PLAYERS];
    int player_count;

    Camera camera;
    const uint8_t* keyboard_state;

    GLTexture bg_left;
    GLTexture bg_center;
    GLTexture bg_right;

    bool jump_was_down;

} ShaiaGame;

// -------------------------
// Function prototypes (DOD)
// -------------------------

const char* get_entity_name(const ShaiaGame* game, int id);

void shaia_init_combat_stats(ShaiaGame* game,
                             int id,
                             uint8_t strength,
                             uint8_t speed,
                             uint8_t weaponSkill,
                             uint8_t constitution,
                             ShaiaDamageType dmgType,
                             int weapon_index);

void init_game(ShaiaGame* game);

Rect get_world_rect(Rect pos, Rect rel);

ShaiaTile* get_tile_shaia(ShaiaTileMap* map, int tx, int ty);

void start_heavy_hitstun(ShaiaGame* game, int id, int dir_x);

void update_input(ShaiaGame* game, float dt);
void update_states(ShaiaGame* game, float dt);
void update_physics(ShaiaGame* game, float dt);
void handle_collisions(ShaiaGame* game); // entity-entity combat only
void update_doors(ShaiaGame* game);
void update_camera(ShaiaGame* game, float dt);

// Collision / positioning
void ensure_not_inside_entities(ShaiaGame* game, int id);
void handle_entity_physical_collisions(ShaiaGame* game);
void shaia_update_hurtboxes_for_state_all_entities(ShaiaGame* game);

e.g.:
void update_movement_simd(HotData* h, float dt, float gravity, int count) {
    __m128 gy4 = _mm_set1_ps(gravity * dt);
    __m128 dt4 = _mm_set1_ps(dt);

    int i = 0;
    for (; i + 4 <= count; i += 4) {
        __m128 vy4 = _mm_loadu_ps(&h->vel_y[i]);
        vy4 = _mm_add_ps(vy4, gy4);
        _mm_storeu_ps(&h->vel_y[i], vy4);

        __m128 py4 = _mm_loadu_ps(&h->pos_y[i]);
        __m128 dy4 = _mm_mul_ps(vy4, dt4);
        py4 = _mm_add_ps(py4, dy4);
        _mm_storeu_ps(&h->pos_y[i], py4);
    }

    // Tail loop
    for (; i < count; i++) {
        h->vel_y[i] += gravity * dt;
        h->pos_y[i] += h->vel_y[i] * dt;
    }
}

void update_animation(HotData* h, float dt, int count) {
    for (int i = 0; i < count; i++) {
        ShaiaAnimation* anim = h->anim_ptr[i];
        if (!anim) continue;

        h->anim_timer[i] += dt;

        if (h->anim_timer[i] >= anim->frame_duration) {
            h->anim_timer[i] = 0;
            h->anim_frame[i]++;

            if (h->anim_frame[i] >= anim->frame_count)
                h->anim_frame[i] = 0;

            h->anim_finished[i] = true;
        } else {
            h->anim_finished[i] = false;
        }
    }
}

void update_input(ShaiaGame* game, float dt) {
    const uint8_t* keys = game->keyboard_state;

    for (int id = 0; id < game->entity_count; id++) {
        game->hot.input_left[id]  = keys[SDL_SCANCODE_LEFT];
        game->hot.input_right[id] = keys[SDL_SCANCODE_RIGHT];
        game->hot.input_jump[id]  = keys[SDL_SCANCODE_Z];
        game->hot.input_attack[id]= keys[SDL_SCANCODE_X];
        game->hot.input_run[id]   = keys[SDL_SCANCODE_LSHIFT];
    }
}

void update_ai(ShaiaGame* game, int id) {
if (game->cold[id].ai_update)
    game->cold[id].ai_update(id);
}

void render_entity(const ShaiaGame* game, int id) {
const HotData* h = &game->hot;
const ColdData* c = &game->cold[id];

float x = h->pos_x[id];
float y = h->pos_y[id];
int frame = h->anim_frame[id];

draw_sprite(
    c->currentWeaponPtr->sprite,
x, y,
frame,
h->facing_right[id]
);
}

*/







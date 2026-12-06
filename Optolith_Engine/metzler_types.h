
// metzler_types.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "metzler_animations.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float x, y;
} Vec2;

typedef struct {
    float x, y, z;
} Vec3;

// NOTE: Mat4 is inside metzler_mat4.c
typedef struct {
    float m[16]; // column-major: m[row + col*4]
} Mat4;

Mat4 mat4_identity(void);
Mat4 mat4_mul(Mat4 a, Mat4 b);
Mat4 mat4_perspective(float fov_deg, float aspect, float near, float far);
Mat4 mat4_look_yaw(Vec3 pos, float yaw);
Mat4 mat4_look_yaw_roll(Vec3 pos, float yaw, float roll);
Mat4 mat4_look_yaw_pitch_roll(Vec3 pos, float yaw, float pitch, float roll);

typedef struct Sector {
    float floor_z;
    float ceil_z;

    int light_level;        // 0–255
    int tag;                // for triggers, doors, lifts, etc.

    bool is_door;
    float door_progress;    // 0.0 = closed, 1.0 = open
} Sector;

typedef struct Sidedef {
    Sector* sector;

    int tex_id_upper;
    int tex_id_mid;
    int tex_id_lower;

    float x_offset;
    float y_offset;
} Sidedef;

typedef struct Linedef {
    Vec2 v1, v2;

    Sidedef* front;
    Sidedef* back;

    uint32_t flags;
    int special;
    int tag;

    bool blocks_shots; // does this linedef block hitscan/projectiles?
} Linedef;

typedef struct Seg {
    Vec2 v1, v2;

    Sidedef* sidedef;
    Linedef* linedef;

    // sector context
    Sector* front_sector;
    Sector* back_sector;

    // classification
    bool is_two_sided;  // true if linedef has both front+back
    bool is_solid;      // true if one-sided (no portal)

    float length;
} Seg;

typedef struct {
    float px, py, pz;
    float u, v;
    uint8_t light;
    uint8_t pad[3];
} Vertex;

typedef struct {
    unsigned int vao;
    unsigned int vbo;
    int count;
} GPUBuffer;

typedef struct {
    int tex_id;        // texture for this batch
    Vertex* verts;     // CPU vertices
    int count;         // number of vertices
    int capacity;      // allocated capacity
    GPUBuffer gpu;     // VAO/VBO
} WallBatch;

typedef struct {
    // CPU geometry
    Vertex* floor;
    int floor_count;

    Vertex* ceil;
    int ceil_count;

    // WALL BATCHES
    WallBatch* wall_batches;
    int wall_batch_count;

    // GPU buffers
    GPUBuffer floor_gpu;
    GPUBuffer ceil_gpu;

} SubsectorGeometry;

typedef struct Subsector {
    Sector* sector;  // still useful as “dominant” sector
    Seg* segs;
    int num_segs;

    SubsectorGeometry geom;
} Subsector;

typedef struct BSPNode {
    Vec2 point;
    Vec2 normal;

    int front;
    int back;

    int is_leaf;
    int subsector_id;
} BSPNode;

typedef enum {
    ENEMY_IDLE,
    ENEMY_WALK,
    ENEMY_ATTACK,
    ENEMY_PAIN,
    ENEMY_DEATH,
    ENEMY_GIB
} EnemyState;

typedef enum {
    ENEMY_MODE_WANDER,
    ENEMY_MODE_CHASE
} EnemyMode;

typedef enum {
    ACTOR_PLAYER,
    ACTOR_ENEMY,
    ACTOR_PROJECTILE
} ActorType;

typedef enum {
    ENEMY_IMP,
    ENEMY_DEMON,
    ENEMY_CACODEMON,
    ENEMY_MAX_TYPES
} EnemyKind;

typedef struct EnemyDef {
    const char* name;

    float radius;
    float height;
    int   health;
    float speed;

    float eye_height;      // for ceiling checks
    float max_step;        // absolute, or factor of height

    MetzlerEnemySprites* sprites;
} EnemyDef;

typedef struct Actor {
    Vec3 pos;
    float angle;

    Vec3 vel;

    int sprite_tex;
    float radius;
    float height;

    bool blocking;
    ActorType type;

    int   health;
    float speed;

    float think_timer;     // AI (wander) timer

    int subsector_id;

    // Enemy definition (NULL for player/projectiles)
    EnemyDef* def;
    EnemyKind kind;

    // Animation system:
    MetzlerEnemySprites* sprites;
    MetzlerAnimation*    anim;
    int                  anim_frame;
    float                anim_time;

    // Animation state machine:
    EnemyState state;

    // AI modes (wander / chase)
    EnemyMode mode;
    float     mode_timer;

    // Wander direction
    float wander_dx;
    float wander_dz;

    // Melee attack cooldown
    float attack_timer;

    unsigned char light;   // 0–255 light level

} Actor;

typedef struct {
    Vec3  pos;
    float angle;   // yaw
    float pitch;   // (maybe later)
    float roll;    // NEW: side roll / bank
    float fov;

    float bob_timer;
    float bob_amount;   // current bob offset
    float wobble_amount;

    float melee_shake;

} Camera;

extern Camera g_cam;

typedef struct PlayerDef {
    float radius;
    float height;
    float eye_height;
    float max_step;
} PlayerDef;

typedef struct Player {
    Vec3 pos;
    Vec3 vel;

    float angle;
    float pitch;

    float height;
    int health;
    int armor;

    int subsector_id;

    PlayerDef def;

    bool invulnerable; // for Roll "i-frames"
    bool sprinting;
    float footstep_timer;
    // 🪓
    float melee_cooldown;
    bool  melee_active;
    float melee_timer;
    bool melee_camera_active; //"melee camera override" flag

} Player;

